#include "PodBriefing.h"
#include "PodMonitor.h"
#include "UObject/UObjectIterator.h"
#include "Misc/Paths.h"
#include "AkAudioEvent.h"
#include "AkGameplayStatics.h"
#include "AkComponent.h"
#include "Wwise/API/WwiseSoundEngineAPI.h"
#include <AK/SoundEngine/Common/IAkPlugin.h>
#include "FGCharacterPlayer.h"
#include "FGStartingPod.h"
#include "FGGameUserSettings.h"
#include "FGLocalSettings.h"
#include "FGOptionInterface.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/AudioComponent.h"
#include "Containers/Ticker.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Interfaces/IPluginManager.h"
#include "Kismet/GameplayStatics.h"
#include "MediaPlayer.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Patching/NativeHookManager.h"
#include "Sound/SoundWaveProcedural.h"
#include "Styling/CoreStyle.h"
#include "UObject/UnrealType.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"
#include <atomic>

DEFINE_LOG_CATEGORY_STATIC(LogHWPodAV, Log, All);

namespace HighwaterPodBriefing
{
    static constexpr uint32 EventID = 325845264;
    static constexpr int32 BytesPerFrame = 4, Rate = 48000, Frames = 3164800;
    static constexpr TCHAR PlayPath[] = TEXT("/Game/WwiseAudio/Events/Cinematics/DropPod/Play_Cinematic_DropPod.Play_Cinematic_DropPod");
    static constexpr TCHAR StopPath[] = TEXT("/Game/WwiseAudio/Events/Cinematics/DropPod/Stop_Cinematic_DropPod.Stop_Cinematic_DropPod");
    static constexpr TCHAR MessagePath[] = TEXT("/Game/FactoryGame/Narrative/IntroSequence/MSG_IntroSequence.MSG_IntroSequence");
    static constexpr TCHAR WidgetPath[] = TEXT("/Game/FactoryGame/Interface/UI/Message/BPW_CutsceneSubtitles.BPW_CutsceneSubtitles_C");
    struct FCue { int32 Start, End; const TCHAR* Text; };
    static constexpr FCue Cues[] = {
        #include "Pod03Captions.inl"
    };
    static_assert(UE_ARRAY_COUNT(Cues)==17);

    // The callback is scoped to one post. No UObject access, allocation, locks,
    // logging, or Wwise API calls on the mixer thread. A zero ID always passes.
    static std::atomic<uint32> ActiveID{0}, SeenID{0}, EndedID{0}, SeenBus{0}, LastMixer{0};
    static std::atomic<float> MasterScale{1.f};
    static_assert(std::atomic<float>::is_always_lock_free);
    static void AKSOUNDENGINE_CALL OnMatrix(AkCallbackType Type, AkEventCallbackInfo* Info, void* Payload, void*)
    {
        if (!Info || Info->eventID!=EventID || Info->playingID!=ActiveID.load() || !Info->playingID) return;
        if (Type==AK_EndOfEvent) { EndedID.store(Info->playingID); return; }
        if (Type!=AK_SpeakerVolumeMatrix || !Payload) return;
        auto* M=static_cast<AkSpeakerVolumeMatrixCallbackInfo*>(Payload);
        if (!M->pfBaseVolume || !M->pMixerContext || !M->pContext || !M->pContext->GetVoiceInfo()) return;
        // Only the non-motion route of this event, from the CL 588266 Init bank.
        // Wwise can collapse non-mixing buses into their parent.
        const uint32 Bus=M->pMixerContext->GetAudioNodeID();
        LastMixer.store(Bus);
        if (Bus!=258210387u && Bus!=1838596016u && Bus!=1578494731u && Bus!=3803692087u) return;
        SeenBus.store(Bus);
        SeenID.store(Info->playingID);
        *M->pfBaseVolume *= MasterScale.load();
    }

    // MSG_IntroSequence on CL 588266 has a 6 s trigger delay. Its first
    // caption starts at +0, the slogan at +59, blank at +63, descent at +65.5.
    // These offsets belong to the 162 s cinematic, not the 65.933 s file.
    static constexpr double RestoreStart=69.10, RestoreEnd=69.35;
    static constexpr double EndOfStems=65.40;
    static float StockGain(double Position)
    {
        if (Position<6.)
            return float(FMath::Clamp((5.00-Position)/.25,0.,1.));
        return float(FMath::Clamp((Position-RestoreStart)/(RestoreEnd-RestoreStart),0.,1.));
    }
    struct FStockClock
    {
        double AnchorWorld=0., AnchorSound=0., NextRead=0.;
        int32 LastMs=0;
        double Sample(double WorldSeconds,int32 ReportedMs)
        {
            // When a virtual source temporarily returns zero, extrapolate from
            // the most recent real position with the pause-aware world clock.
            if (ReportedMs>0 && ReportedMs!=LastMs)
            {
                AnchorWorld=WorldSeconds;
                LastMs=ReportedMs;
                AnchorSound=ReportedMs*.001;
            }
            return AnchorSound+FMath::Max(0.,WorldSeconds-AnchorWorld);
        }
    };
    struct FSession
    {
        TWeakObjectPtr<AFGStartingPod> Pod;
        TWeakObjectPtr<UMediaPlayer> Screen;
        TWeakObjectPtr<UAudioComponent> Speech, Effects;
        TWeakObjectPtr<UUserWidget> Original;
        TWeakObjectPtr<UGameViewportClient> Viewport;
        TSharedPtr<SBox> Container;
        TSharedPtr<STextBlock> Caption;
        TArray<uint8> SpeechPCM, EffectsPCM;
        float OldOpacity=1.f, PlaybackGain=1.f;
        FStockClock Clock;
        bool bStemsDone=false, bMuted=false;
        double NextWidgetLookup=0, LastTime=0, StartTime=0, LastSync=0;
        int32 Current=-2;
        bool bStarted=false, bRunning=false, bReported=false;
    };
    static FSession Session;
    static FDelegateHandle PostHandle;
    static FTSTicker::FDelegateHandle TickHandle;

    static void StopAudio()
    {
        if (auto* Sound=Session.Speech.Get()) Sound->Stop();
        if (auto* Sound=Session.Effects.Get()) Sound->Stop();
        Session.Speech.Reset();
        Session.Effects.Reset();
        Session.bRunning=false;
    }
    static void Restore()
    {
        MasterScale.store(1.f);
        StopAudio();
        if (auto* Widget=Session.Original.Get())
        {
            if (Widget->GetRenderOpacity()==0.f) Widget->SetRenderOpacity(Session.OldOpacity);
        }
        if (Session.Viewport.IsValid() && Session.Container.IsValid())
            Session.Viewport->RemoveViewportWidgetContent(Session.Container.ToSharedRef());
        Session.Container.Reset();
        Session.Caption.Reset();
        Session.Original.Reset();
        Session.Viewport.Reset();
        Session.Current=-2;
    }
    static void Reset()
    {
        ActiveID.store(0);
        Restore();
        Session=FSession();
    }
    static void Cancel()
    {
        if (TickHandle.IsValid()) FTSTicker::GetCoreTicker().RemoveTicker(TickHandle);
        TickHandle.Reset();
        Reset();
    }
    static bool Finish()
    {
        TickHandle.Reset();
        Reset();
        return false;
    }

    static void UpdateCaptions(UWorld* W, int32 Ms)
    {
        if (!Session.Original.IsValid() && !Session.Container && Ms>=Session.NextWidgetLookup)
        {
            Session.NextWidgetLookup=Ms+250;
            auto* Class=FindObject<UClass>(nullptr,WidgetPath);
            auto* VP=W->GetGameViewport();
            if (!Class || !VP) return;
            auto* Message=FindFProperty<FObjectPropertyBase>(Class,TEXT("mMessage"));
            if (!Message) return;
            TArray<UUserWidget*> Found;
            UWidgetBlueprintLibrary::GetAllWidgetsOfClass(W,Found,Class,false);
            for (auto* Widget:Found)
            {
                if (!IsValid(Widget) || Widget->GetWorld()!=W) continue;
                auto* Obj=Message->GetObjectPropertyValue_InContainer(Widget);
                if (!IsValid(Obj) || Obj->GetPathName()!=MessagePath) continue;
                auto* PC=Widget->GetOwningPlayer();
                if (PC && PC->GetPawn()!=Session.Pod->GetOwnerPlayer()) continue;
                Session.Original=Widget;
                Session.Viewport=VP;
                Session.OldOpacity=Widget->GetRenderOpacity();
                Widget->SetRenderOpacity(0.f);
                SAssignNew(Session.Container,SBox)
                    .Visibility(EVisibility::HitTestInvisible)
                    .HAlign(HAlign_Center).VAlign(VAlign_Bottom)
                    .Padding(FMargin(16.f,0.f,16.f,115.f))
                    [SAssignNew(Session.Caption,STextBlock)
                        .Justification(ETextJustify::Center)
                        .Font(FCoreStyle::GetDefaultFontStyle("Bold",21))
                        .ColorAndOpacity(FLinearColor::White)
                        .ShadowColorAndOpacity(FLinearColor::Black)
                        .ShadowOffset(FVector2D(2.f,2.f))];
                VP->AddViewportWidgetContent(Session.Container.ToSharedRef(),30);
                UE_LOG(LogHWPodAV,Display,TEXT("Bound local intro captions at %d ms"),Ms);
                break;
            }
        }
        if (!Session.Caption) return;
        int32 Next=INDEX_NONE;
        if (Session.Original.IsValid())
        {
            for (int32 i=0;i<int32(UE_ARRAY_COUNT(Cues));++i)
                if (Ms>=Cues[i].Start && Ms<Cues[i].End) { Next=i;break; }
        }
        if (Next!=Session.Current)
        {
            Session.Caption->SetText(Next==INDEX_NONE ? FText::GetEmpty() : FText::FromString(Cues[Next].Text));
            Session.Current=Next;
        }
    }

    static UAudioComponent* Prepare(UWorld* W, const TArray<uint8>& Bytes, int32 First)
    {
        if (First<0 || First>=Frames || Bytes.Num()!=Frames*BytesPerFrame) return nullptr;
        auto* Wave=NewObject<USoundWaveProcedural>(GetTransientPackage(),NAME_None,RF_Transient);
        Wave->SetSampleRate(Rate);
        Wave->NumChannels=2;
        Wave->Duration=float(Frames-First)/Rate;
        Wave->QueueAudio(Bytes.GetData()+First*BytesPerFrame,(Frames-First)*BytesPerFrame);
        auto* Sound=UGameplayStatics::CreateSound2D(W,Wave);
        if (Sound)
        {
            Sound->bIsUISound=false;
            Sound->bAutoDestroy=true;
        }
        return Sound;
    }
    static void Levels()
    {
        auto Options=UFGGameUserSettings::GetOptionInterface();
        auto Get=[Options](const TCHAR* Key) {
            return Options ? FMath::Clamp(Options->GetOptionValueTyped<float>(Key,0.f),0.f,1.f) : 0.f;
        };
        const float Master=Session.PlaybackGain*Get(TEXT("RTPC.Menu_Volume_Master"));
        // At 1.15 on both stems the measured true peak is -1.6 dBTP.
        // Keep each slider independent and leave the reference mix unchanged.
        auto Level=[Master](float Slider) {
            const float Gain=Master*Slider;
            const float Excess=Gain-.90f;
            return Excess>0.f ? .90f+.25f*Excess/(.25f+Excess) : Gain;
        };
        if (auto* Sound=Session.Speech.Get()) Sound->SetVolumeMultiplier(Level(Get(TEXT("RTPC.Menu_Volume_Dialogue"))));
        if (auto* Sound=Session.Effects.Get()) Sound->SetVolumeMultiplier(Level(Get(TEXT("RTPC.Menu_Volume_SoundEffects"))));
    }

    static bool Tick(float DeltaSeconds)
    {
        auto* Pod=Session.Pod.Get();
        auto* Screen=Session.Screen.Get();
        auto* W=Pod ? Pod->GetWorld() : nullptr;
        const uint32 ID=ActiveID.load();
        if (!W || W->bIsTearingDown || Pod->IsActorBeingDestroyed() ||
            !IsValid(Pod->GetOwnerPlayer()) || !Pod->GetOwnerPlayer()->IsLocallyControlled() ||
            (ID && EndedID.load()==ID)) return Finish();
        if (Session.bStarted && !Pod->IsIntroSequencePlaying()) return Finish();
        if (UGameplayStatics::IsGamePaused(W))
        {
            if (Session.bRunning) StopAudio();
            return true;
        }

        // The event starts before the media player, and continues after EOF.
        // Only the matching playing ID can reach the audible matrix callback.
        const double Now=W->GetTimeSeconds();
        const bool Confirmed=ID && SeenID.load()==ID;
        int32 PositionMs=0;
        if (Confirmed && Now>=Session.Clock.NextRead)
        {
            PositionMs=UAkGameplayStatics::GetSourcePlayPositionMS(int32(ID),false);
            Session.Clock.NextRead=Now+.025;
        }
        const double Stock=Session.Clock.Sample(Now,PositionMs);
        const double T=Screen ? Screen->GetTime().GetTotalSeconds() : 0.;
        if (!Session.bStarted)
        {
            if (!Screen) return Finish();
            if (!Screen->IsPlaying() || !Pod->IsIntroSequencePlaying())
            {
                if (Now-Session.StartTime>20.)
                {
                    UE_LOG(LogHWPodAV,Warning,TEXT("AV5 movie did not start; returning to original audio"));
                    return Finish();
                }
                if (Confirmed && Screen->GetUrl().Contains(TEXT("OT_Pod03_Display.mp4")))
                    MasterScale.store(StockGain(Stock));
                return true;
            }
            UE_LOG(LogHWPodAV,Display,TEXT("AV5 active screen movie=%s t=%.3f"),*FPaths::GetCleanFilename(Screen->GetUrl()),T);
            if (!Screen->GetUrl().Contains(TEXT("OT_Pod03_Display.mp4"))) return Finish();
            Session.bStarted=true;
        }
        if (!Confirmed)
        {
            if (T<18.85) return true;
            UE_LOG(LogHWPodAV,Warning,TEXT("Keeping stock audio and captions: no confirmed cinematic mixer connection. post=%u mixer=%u"),ID,LastMixer.load());
            return Finish();
        }
        // A slow media open must not cut short the final replacement line.
        if (Stock>=RestoreEnd && (Session.bStemsDone || T>=EndOfStems || Stock>=71.25))
        {
            UE_LOG(LogHWPodAV,Display,TEXT("AV5 original audio and captions restored at %.3f s; last Wwise position %d ms"),
                Stock,Session.Clock.LastMs);
            return Finish();
        }
        const float Gain=StockGain(Stock);
        MasterScale.store(Gain);
        if (!Session.bMuted && Gain<=0.f)
        {
            Session.bMuted=true;
            UE_LOG(LogHWPodAV,Display,TEXT("AV5 original briefing muted at %.3f s; last Wwise position %d ms"),
                Stock,Session.Clock.LastMs);
        }

        // Closing the display must not restore stock dialogue. A final frame
        // can be followed by a zero position, a closed player or a paused one.
        if (!Session.bStemsDone && (T>=EndOfStems || ((Session.LastTime>=64.96 || Stock>=63.) &&
            (!Screen || !Screen->IsPlaying() || T<1.))))
        {
            StopAudio();
            Session.bStemsDone=true;
            UE_LOG(LogHWPodAV,Display,TEXT("AV5 monitor finished at stock %.3f s; retaining mute through slogan"),Stock);
        }
        if (Session.bStemsDone)
        {
            UpdateCaptions(W,66000);
            return true;
        }
        if (!Screen || !Screen->IsReady()) return Finish();
        if (!Screen->IsPlaying())
        {
            if (Session.bRunning) StopAudio();
            return true;
        }
        UpdateCaptions(W,FMath::RoundToInt(T*1000.));
        if (T<18.85)
        {
            if (Session.bRunning) StopAudio();
            Session.LastTime=T;
            return true;
        }
        if (!Session.bReported)
        {
            UE_LOG(LogHWPodAV,Display,TEXT("Pod 03 switch on playing ID %u bus %u at %.3f"),ID,SeenBus.load(),T);
            Session.bReported=true;
        }
        if (Session.bRunning && (T<Session.LastTime-.15 || T-Session.LastTime>FMath::Max(.40,DeltaSeconds+.25))) StopAudio();
        Session.LastTime=T;
        if (!Session.bRunning)
        {
            const int32 First=FMath::RoundToInt(T*Rate);
            Session.Speech=Prepare(W,Session.SpeechPCM,First);
            Session.Effects=Prepare(W,Session.EffectsPCM,First);
            if (!Session.Speech.IsValid() || !Session.Effects.IsValid()) return Finish();
            Levels();
            Session.Speech->Play();
            Session.Effects->Play();
            Session.bRunning=true;
        }
        if (!Session.Speech.IsValid() || !Session.Effects.IsValid()) return Finish();
        if (T-Session.LastSync>.20)
        {
            Levels();
            Session.LastSync=T;
        }
        return true;
    }

    static AActor* ResolveOwner(AkGameObjectID Object)
    {
        // Check the actual live component. Some Wwise IDs are not object addresses.
        for (TObjectIterator<UAkComponent> It;It;++It)
            if (IsValid(*It) && It->GetAkGameObjectID()==Object) return It->GetOwner();
        return nullptr;
    }
    using FScope=TCallScope<AkPlayingID(*)(UAkAudioEvent*,AkGameObjectID,const FOnAkPostEventCallback*,AkCallbackFunc,void*,AkCallbackType,FWaitEndOfEventAction*,EAkAudioContext)>;
    static void BeforePost(FScope& Scope, UAkAudioEvent* Event, AkGameObjectID Object, const FOnAkPostEventCallback* Delegate,
        AkCallbackFunc Callback, void* Cookie, AkCallbackType Mask, FWaitEndOfEventAction* Latent, EAkAudioContext Context)
    {
        if (!IsInGameThread() || !IsValid(Event)) return;
        static const FName PlayName(TEXT("Play_Cinematic_DropPod")), StopName(TEXT("Stop_Cinematic_DropPod"));
        if (Event->GetFName()!=PlayName && Event->GetFName()!=StopName) return;
        const FString Path=Event->GetPathName();
        if (Path!=PlayPath && Path!=StopPath) return;
        auto* Owner=ResolveOwner(Object);
        UE_LOG(LogHWPodAV,Display,TEXT("AV5 %s component owner=%s"), *Event->GetName(),*GetNameSafe(Owner));
        if (!IsValid(Owner)) return;
        if (Path==PlayPath && !Session.Pod.IsValid()) HighwaterPodMonitor::OnCinematicPost(Owner);
        if (!Session.Pod.IsValid()) return;
        if (Owner!=Session.Pod.Get() && Owner!=Session.Pod->GetOwnerPlayer()) return;
        if (Path==StopPath) { Cancel();return; }
        if (ActiveID.load()) return;
        if (Callback || Cookie || Latent || (Delegate && Delegate->IsBound()) || Mask!=0)
        {
            UE_LOG(LogHWPodAV,Warning,TEXT("Preserving an existing cinematic event callback"));
            return;
        }
        const AkPlayingID ID=Scope(Event,Object,nullptr,&OnMatrix,nullptr,
            static_cast<AkCallbackType>(AK_SpeakerVolumeMatrix | AK_EndOfEvent),nullptr,Context);
        ActiveID.store(ID);
        UE_LOG(LogHWPodAV,Display,TEXT("Observing local pod playing ID %u"),ID);
    }

    void Arm(AFGStartingPod* Pod, UMediaPlayer* Player)
    {
        if (!PostHandle.IsValid()) return;
        Cancel();
        const auto Plugin=IPluginManager::Get().FindPlugin(TEXT("Highwater"));
        if (!Plugin.IsValid()) return;
        const auto Folder=Plugin->GetBaseDir()/TEXT("Resources/Pod03");
        if (!FFileHelper::LoadFileToArray(Session.SpeechPCM,*(Folder/TEXT("ADA.pcm"))) ||
            !FFileHelper::LoadFileToArray(Session.EffectsPCM,*(Folder/TEXT("DisplayFX.pcm"))) ||
            Session.SpeechPCM.Num()!=Frames*BytesPerFrame || Session.EffectsPCM.Num()!=Frames*BytesPerFrame)
        {
            UE_LOG(LogHWPodAV,Warning,TEXT("Missing or incomplete Pod 03 stems. Keeping stock audio and captions."));
            Reset();return;
        }
        SeenID.store(0);EndedID.store(0);LastMixer.store(0);
        // Apply a common gain to the two decoded streams only. Never scale the stock event.
        float GainDb=7.f;
        FString OverrideText;
        const FString GainFile=Folder/TEXT("PlaybackGainDb.txt");
        if (FPaths::FileExists(GainFile) && FFileHelper::LoadFileToString(OverrideText,*GainFile))
        {
            OverrideText.TrimStartAndEndInline();
            float Requested=0.f;
            if (OverrideText.IsNumeric() && LexTryParseString(Requested,*OverrideText) && FMath::IsFinite(Requested))
                GainDb=FMath::Clamp(Requested,-12.f,12.f);
        }
        Session.PlaybackGain=FMath::Pow(10.f,GainDb/20.f);
        UE_LOG(LogHWPodAV,Display,TEXT("AV5 replacement playback gain %.2f dB (x%.5f)"),GainDb,Session.PlaybackGain);
        Session.Pod=Pod;Session.Screen=Player;
        Session.Clock.AnchorWorld=Pod->GetWorld()->GetTimeSeconds();
        Session.StartTime=Session.Clock.AnchorWorld;
        TickHandle=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&Tick));
    }
    void Install()
    {
        if (!PostHandle.IsValid() && !FParse::Param(FCommandLine::Get(),TEXT("HWStockPodAudio")))
            PostHandle=SUBSCRIBE_UOBJECT_METHOD(UAkAudioEvent,PostOnGameObjectID,&BeforePost);
    }
    void Uninstall()
    {
        Cancel();
        if (PostHandle.IsValid())
        {
            UNSUBSCRIBE_UOBJECT_METHOD(UAkAudioEvent,PostOnGameObjectID,PostHandle);
            PostHandle.Reset();
        }
    }
}

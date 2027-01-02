#include "PodMonitor.h"
#include "FGStartingPod.h"
#include "FGCharacterPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "FileMediaSource.h"
#include "HAL/FileManager.h"
#include "IMediaEventSink.h"
#include "Interfaces/IPluginManager.h"
#include "MediaPlayer.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Patching/NativeHookManager.h"
#include "UObject/StrongObjectPtr.h"
#include "PodBriefing.h"

DEFINE_LOG_CATEGORY_STATIC(LogHWPod03, Log, All);

namespace Cryo { void Begin(AFGStartingPod*); void Install(); void Uninstall(); }
namespace HighwaterPodMonitor
{
    // CL 588266. Use the BlueprintNativeEvent dispatch around the actual pod
    // setup, independent of how the optimizer emits execOpenSource.
    static constexpr TCHAR PlayerPath[] = TEXT("/Game/Cinematics/Cutscenes/Intro_01/CutScenePlayer.CutScenePlayer");
    static constexpr TCHAR SourcePath[] = TEXT("/Game/Movies/Satisfactory_Intro_01.Satisfactory_Intro_01");
    static constexpr TCHAR PodPath[] = TEXT("/Game/FactoryGame/Buildable/Factory/TradingPost/BP_StartingPod.BP_StartingPod_C");
    static constexpr int64 MovieBytes = 31123777;

    struct FPodDispatch : AFGStartingPod
    {
        static constexpr auto SetupEvent=&FPodDispatch::Local_SetupIntroSequence;
    };
    using FSetupHook=HookInvoker<void(AFGStartingPod::*)(),FPodDispatch::SetupEvent>;
    static constexpr TCHAR SetupLabel[]=TEXT("AFGStartingPod::Local_SetupIntroSequence");
    static FDelegateHandle SetupHook;
    static FDelegateHandle Observer;
    static TWeakObjectPtr<UMediaPlayer> ObservedPlayer;
    static TWeakObjectPtr<AFGStartingPod> SettingUp;

    static bool IsLocalPod(AFGStartingPod* Pod)
    {
        if (!IsInGameThread() || !IsValid(Pod) || Pod->IsActorBeingDestroyed() ||
            Pod->GetClass()->GetPathName() != PodPath) return false;
        auto* World = Pod->GetWorld();
        if (!World || World->bIsTearingDown || !World->IsGameWorld() || World->GetNetMode() == NM_DedicatedServer) return false;
        auto* Owner = Pod->GetOwnerPlayer();
        return IsValid(Owner) && Owner->IsLocallyControlled();
    }

    static void OnEvent(EMediaEvent Event)
    {
        // Observational only. Do not schedule a replay or touch a world on a
        // backend callback, especially when a skip races the asynchronous open.
        const TCHAR* Label = nullptr;
        switch (Event)
        {
            case EMediaEvent::MediaOpened: Label = TEXT("opened"); break;
            case EMediaEvent::MediaOpenFailed: Label = TEXT("open failed"); break;
            case EMediaEvent::PlaybackResumed: Label = TEXT("playing"); break;
            case EMediaEvent::PlaybackEndReached: Label = TEXT("end"); break;
            case EMediaEvent::MediaClosed: Label = TEXT("closed"); break;
            default: return;
        }
        UE_LOG(LogHWPod03, Display, TEXT("CutScenePlayer %s t=%.3f"), Label, FPlatformTime::Seconds());
    }

    static void StopObserving()
    {
        if (auto* Player = ObservedPlayer.Get()) Player->OnMediaEvent().Remove(Observer);
        Observer.Reset();
        ObservedPlayer.Reset();
    }

    struct FPodMedia
    {
        UMediaPlayer* Player=nullptr;
        UFileMediaSource* File=nullptr;
        FString Movie;

        bool Resolve()
        {
            const auto Plugin=IPluginManager::Get().FindPlugin(TEXT("Highwater"));
            if (!Plugin.IsValid()) return false;
            Movie=FPaths::ConvertRelativePathToFull(
                FPaths::Combine(Plugin->GetContentDir(),TEXT("Movies/OT_Pod03_Display.mp4")));
            if (IFileManager::Get().FileSize(*Movie)!=MovieBytes)
            {
                UE_LOG(LogHWPod03,Warning,TEXT("AV5 missing or incomplete loose movie"));
                return false;
            }
            Player=FindObject<UMediaPlayer>(nullptr,PlayerPath);
            File=FindObject<UFileMediaSource>(nullptr,SourcePath);
            if (!Player) Player=LoadObject<UMediaPlayer>(nullptr,PlayerPath);
            if (!File) File=LoadObject<UFileMediaSource>(nullptr,SourcePath);
            if (!IsValid(Player) || !IsValid(File))
            {
                UE_LOG(LogHWPod03,Warning,TEXT("AV5 unavailable assets: player=%d source=%d"),int32(IsValid(Player)),int32(IsValid(File)));
                return false;
            }
            if (!File->GetFilePath().EndsWith(TEXT("Satisfactory_Intro_v2_NoAudio_BotLoad.mp4")))
            {
                UE_LOG(LogHWPod03,Warning,TEXT("AV5 different source already selected, leaving it alone"));
                return false;
            }
            if (ObservedPlayer.Get()!=Player)
            {
                StopObserving();
                ObservedPlayer=Player;
                Observer=Player->OnMediaEvent().AddStatic(&OnEvent);
            }
            return true;
        }

        bool OpenDirectly() const
        {
            TStrongObjectPtr<UFileMediaSource> Copy(NewObject<UFileMediaSource>(
                GetTransientPackage(),UFileMediaSource::StaticClass(),NAME_None,RF_Transient,File));
            Copy->SetFilePath(Movie);
            const bool Accepted=Copy->Validate() && Player->OpenSource(Copy.Get());
            UE_LOG(LogHWPod03,Display,TEXT("AV5 direct request accepted=%d"),int32(Accepted));
            return Accepted;
        }
    };

    // No change to disk or to the sequence. The Blueprint reads this file's URL
    // synchronously in OpenSourceInternal. Restore the original even if it fails.
    struct FScopedMoviePath
    {
        UFileMediaSource* Source;
        FString Saved;
        FScopedMoviePath(UFileMediaSource* In,const FString& Movie)
            :Source(In),Saved(In->GetFilePath()) { Source->SetFilePath(Movie); }
        ~FScopedMoviePath() { Source->SetFilePath(Saved); }
    };

    using FSetupScope=TCallScope<void(*)(AFGStartingPod*)>;
    static void Setup(FSetupScope& Scope, AFGStartingPod* Pod)
    {
        if (!IsLocalPod(Pod) || SettingUp.IsValid()) return;
        UE_LOG(LogHWPod03,Display,TEXT("AV5 local setup entered for %s"),*Pod->GetName());
        FPodMedia Media;
        if (!Media.Resolve()) return;
        {
            FScopedMoviePath Redirect(Media.File,Media.Movie);
            if (!Media.File->Validate())
            {
                UE_LOG(LogHWPod03,Warning,TEXT("AV5 movie validation failed, keeping original"));
                return;
            }
            SettingUp=Pod;
            HighwaterPodBriefing::Arm(Pod,Media.Player);
            Scope(Pod);
            Cryo::Begin(Pod);
            SettingUp.Reset();
        }
        if (!IsLocalPod(Pod) || !IsValid(Media.Player)) return;
        const FString Current=Media.Player->GetUrl();
        UE_LOG(LogHWPod03,Display,TEXT("AV5 setup returned: movie=%s preparing=%d"),
            *FPaths::GetCleanFilename(Current),int32(Media.Player->IsPreparing()));
        if (Current.Contains(TEXT("Satisfactory_Intro_"))) Media.OpenDirectly();
    }

    // Backup entry point if a platform bypasses the native setup wrapper.
    // The event must be the real local drop-pod post, with the matching pawn.
    void OnCinematicPost(AActor* Owner)
    {
        if (!IsInGameThread() || SettingUp.IsValid() || !IsValid(Owner)) return;
        UWorld* World=Owner->GetWorld();
        if (!World || !World->IsGameWorld() || World->bIsTearingDown) return;
        for (TActorIterator<AFGStartingPod> It(World);It;++It)
        {
            auto* Pod=*It;
            if (!IsLocalPod(Pod) || (Owner!=Pod && Owner!=Pod->GetOwnerPlayer())) continue;
            FPodMedia Media;
            if (!Media.Resolve()) return;
            UE_LOG(LogHWPod03,Display,TEXT("AV5 local setup via cinematic post"));
            if (Media.Player->GetUrl().Contains(TEXT("OT_Pod03_Display.mp4")) || Media.OpenDirectly())
            {
                HighwaterPodBriefing::Arm(Pod,Media.Player);
                Cryo::Begin(Pod);
            }
            return;
        }
    }

    void Install()
    {
        if (SetupHook.IsValid() || IsRunningCommandlet() || IsRunningDedicatedServer() || GIsEditor ||
            FParse::Param(FCommandLine::Get(),TEXT("HWStockPodMovie"))) return;
        // A standalone prototype already owns the same movie and sequence hooks.
        const auto Prototype=IPluginManager::Get().FindPlugin(TEXT("CryoPod"));
        if (Prototype.IsValid() && Prototype->IsEnabled())
        {
            UE_LOG(LogHWPod03,Warning,TEXT("Standalone CryoPod enabled. Deferring intro to that plugin."));
            return;
        }
        Cryo::Install();
        FSetupHook::InstallHook(SetupLabel);
        SetupHook=FSetupHook::AddHandlerBefore(&Setup);
        HighwaterPodBriefing::Install();
        UE_LOG(LogHWPod03,Display,TEXT("AV5 setup hook registered=%d. Playback not yet tested."),int32(SetupHook.IsValid()));
    }

    void Uninstall()
    {
        Cryo::Uninstall();
        HighwaterPodBriefing::Uninstall();
        if (SetupHook.IsValid())
        {
            FSetupHook::RemoveHandler(SetupLabel,SetupHook);
            SetupHook.Reset();
        }
        StopObserving();
    }
}




#include "CryoTransfer.inl"

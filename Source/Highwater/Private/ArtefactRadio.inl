#include "ArtefactRules.inl"

// The pickup chooses the time and event. Wait for Blueprint to assign the
// posted component to its voice field before touching that playing ID.
void UHighwaterWorld::TrackProximityPost(UAkComponent* Component,FName Event,uint32 PlayingId)
{
 VoicePosts.Add(Component,FVoicePost{Event,PlayingId,GetWorld()->GetTimeSeconds()+.35});
 UE_LOG(LogHighwater,Verbose,TEXT("Artefact post %s %u on %s"),*Event.ToString(),PlayingId,*GetNameSafe(Component));
}

void UHighwaterWorld::StopLure()
{
 auto* Sound=LureSound.Get();
 LureSound=nullptr;ActiveLure=0;LureCaption.Reset();LureSource.Reset();LureLoop.Reset();
 if(IsValid(Sound))Sound->Stop();
}

bool UHighwaterWorld::LureBlocked() const
{
 const auto* W=GetWorld();
 if(!W||W->bIsTearingDown||W->GetNetMode()==NM_DedicatedServer||
    !Inbox.IsEmpty()||!Notice.IsEmpty()||NativeRadioMessage||UFGLocalSettings::Get()->mNoNarrativeMessages||
    FParse::Param(FCommandLine::Get(),TEXT("nosound"))||FParse::Param(FCommandLine::Get(),TEXT("HighwaterCheck"))||
    HWSpeech::Volume()<=0.f)return true;
 auto* PC=Cast<AFGPlayerController>(W->GetFirstPlayerController());
 if(!IsValid(PC)||!PC->IsLocalController()||!PC->GetPawn()||PC->IsPlayingIntroSequence())return true;
 auto* UI=PC->GetGameUI();
 return !IsValid(UI)||UI->GetActiveAudioMessage()||UI->mPendingInterruptMessage||!UI->mMessageQueue.IsEmpty();
}

void UHighwaterWorld::PlayLure(AActor* Pickup,UAkComponent* Loop,const FVoicePost& Post)
{
 const bool Combined=Post.Event==TEXT("Play_MercerSphere_VO");
 if(Combined!=(Pickup->GetClass()->GetFName()==TEXT("BP_WAT1_C")))return;
 if(ActiveLure||LureBlocked()){
  UAkGameplayStatics::StopPlayingId(int32(Post.Id));
  UE_LOG(LogHighwater,Display,TEXT("Artefact %s %s id=%u suppressed"),*GetNameSafe(Pickup),*Post.Event.ToString(),Post.Id);
  return;
 }
 const bool Rare=Combined?FMath::RandRange(0,4)==0:Post.Event==TEXT("Play_AlienProximityMessage_Split_Rare");
 auto& Bag=Rare?RareLures:CommonLures;
 if(Bag.IsEmpty())HWArtefact::Refill(Bag,Rare);
 const int32 Index=HWArtefact::Select(Bag,LastLure,FMath::RandRange(0,Bag.Num()-1));
 const int32 Cue=Bag[Index];
 const auto& Line=HWSpeech::Lures[Cue-1];
 auto* Wave=HWSpeech::Read(Line);
 auto* Sound=Wave?UGameplayStatics::CreateSound2D(GetWorld(),Wave,HWSpeech::Volume()):nullptr;
 if(!IsValid(Sound)){
  UE_LOG(LogHighwater,Warning,TEXT("Artefact %s %s id=%u %s unavailable, retaining native post"),*GetNameSafe(Pickup),*Post.Event.ToString(),Post.Id,Line.Name);
  return;
 }
 UAkGameplayStatics::StopPlayingId(int32(Post.Id));
 // Native split posts can occur without an ambient component. Track it
 // only if it was playing when this particular voice began.
 LureSound=Sound;LureSource=Pickup;
 LureLoop=IsValid(Loop)&&Loop->HasActiveEvents()?Loop:nullptr;
 ActiveLure=LastLure=Cue;Bag.RemoveAtSwap(Index);
 LureEnd=GetWorld()->GetTimeSeconds()+Wave->Duration;
 Sound->bIsUISound=false;
 Sound->Play();
 UE_LOG(LogHighwater,Display,TEXT("Artefact %s %s id=%u replaced by %s"),*GetNameSafe(Pickup),*Post.Event.ToString(),Post.Id,Line.Name);
}

void UHighwaterWorld::PollProximity()
{
 auto* W=GetWorld();
 const double Now=W->GetTimeSeconds();
 if(ActiveLure){
  auto* Source=Cast<AFGItemPickup>(LureSource.Get());
  auto* Loop=LureLoop.Get();
  auto* Listener=UGameplayStatics::GetPlayerPawn(W,0);
  // This check can only end the current line. Never start a proximity
  // event from a distance check, including on re-entry or after a load.
  if(!Source||Source->GetWorld()!=W||Source->IsPickedUp()||!Source->HasActorBegunPlay()||
     !IsValid(Listener)||!IsValid(LureSound)||!LureSound->IsPlaying()||Now>=LureEnd||LureBlocked()||
     (!LureLoop.IsExplicitlyNull()&&(!Loop||!Loop->IsRegistered()||!Loop->HasActiveEvents()))||
     HWArtefact::LeftRange(Source->GetDistanceTo(Listener),Source->mSignificanceRange))StopLure();
  else{
   LureSound->SetVolumeMultiplier(HWSpeech::Volume());
   const auto& Line=HWSpeech::Lures[ActiveLure-1];
   const double Time=Line.Duration-(LureEnd-Now);
   if(HWArtefact::Caption(Time,Line.Start,Line.End))LureCaption=Line.Caption;
   else LureCaption.Reset();
  }
 }
 for(auto It=VoicePosts.CreateIterator();It;++It)
  if(!It.Key().IsValid()||It.Value().Expires<Now)It.RemoveCurrent();
 for(auto It=ProximitySpeakers.CreateIterator();It;++It){
  auto* Pickup=Cast<AFGItemPickup>((*It).Get());
  if(!Pickup||Pickup->GetWorld()!=W){It.RemoveCurrent();continue;}
  if(VoicePosts.IsEmpty()||!Pickup->HasActorBegunPlay()||Pickup->IsPickedUp())continue;
  auto Component=[Pickup](const TCHAR* Name){
   const auto* Field=FindFProperty<FObjectPropertyBase>(Pickup->GetClass(),Name);
   return Field?Cast<UAkComponent>(Field->GetObjectPropertyValue_InContainer(Pickup)):nullptr;
  };
  auto* Voice=Component(TEXT("m_MercerSphereVO"));
  auto* Loop=Component(TEXT("m_WeirdAlienLoop"));
  if(!HWArtefact::VoiceReady(Voice,Loop,W))continue;
  FVoicePost Post;
  if(VoicePosts.RemoveAndCopyValue(Voice,Post))PlayLure(Pickup,Loop,Post);
 }
}

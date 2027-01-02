// CryoPod 0.3.0. Highwater owns the module allocator, hook and lifetime.
#include "Containers/Ticker.h"
#include "Engine/GameViewportClient.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "Modules/ModuleManager.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/Texture2D.h"
#include "Engine/StaticMesh.h"
#include "Rendering/DrawElements.h"
#include "Widgets/SLeafWidget.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
DEFINE_LOG_CATEGORY_STATIC(LogCryoPod,Log,All);
namespace Cryo {
constexpr double Reveal=4.+423./30.;
static float Ease(double T,double A,double B){
 const float V=FMath::Clamp(float((T-A)/(B-A)),0.f,1.f);return V*V*(3-2*V);
}
#include "CryoFabrication.inl"
struct Cargo {
 TWeakObjectPtr<UMeshComponent> Source,Display;
 EVisibilityBasedAnimTickOption OldTick=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
 bool ChangedTick=false;
};
struct State{
 TWeakObjectPtr<AFGStartingPod> Pod;
 EVisibilityBasedAnimTickOption OriginalTick=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
 TWeakObjectPtr<USkeletalMeshComponent> Cabin;
 TWeakObjectPtr<UGameViewportClient> VP;
 TWeakObjectPtr<UWorld> World;
 TArray<int32> Hidden;
 TWeakObjectPtr<UPoseableMeshComponent> Liner;
 TArray<Cargo> Cases;
 TArray<TWeakObjectPtr<UProceduralMeshComponent>> Parts;
 TArray<TWeakObjectPtr<UPointLightComponent>> Lights;
 TSharedPtr<SThaw> Ice;
 Feed Lines[2];
 double Last=-1;float Wait=0;int Stage=-1;
 bool Started=false,Original=false,TickChanged=false,Capture=false,Down=false;
 int32 Shot=0; int32 Maxed=0;
};
static State S;
static FTSTicker::FDelegateHandle TickId,RetryId;
static FDelegateHandle CleanId;
static TWeakObjectPtr<AFGStartingPod> Pending;
static void DropRetry(){if(RetryId.IsValid()){FTSTicker::GetCoreTicker().RemoveTicker(RetryId);RetryId.Reset();}Pending.Reset();}
static void Restore(){
 if(S.Original)return;
 if(auto* Cab=S.Cabin.Get()){
  for(int32 I:S.Hidden)Cab->ShowMaterialSection(I,I,true,0);
  if(S.TickChanged)Cab->VisibilityBasedAnimTickOption=S.OriginalTick;
 }
 if(auto* L=S.Liner.Get())L->SetVisibility(false);
 for(auto& X:S.Cases){
  if(auto* C=X.Source.Get()){
   C->SetHiddenInGame(false,false);
   if(X.ChangedTick)if(auto* Skin=Cast<USkeletalMeshComponent>(C))Skin->VisibilityBasedAnimTickOption=X.OldTick;
  }
  if(auto* C=X.Display.Get())C->SetVisibility(false);
 }
 S.Original=true;
 UE_LOG(LogCryoPod,Display,TEXT("native restored seq=%.4f sections=%d cargo=%d; chair continuous; native screen aligned"),S.Last,S.Hidden.Num(),S.Cases.Num());
}
static void Clear(const TCHAR* Why){
 if(!S.Ice&&S.Parts.IsEmpty()&&!S.Pod.IsValid()&&!S.Liner.IsValid()){S=State();return;}
 Restore();
 if(S.Ice.IsValid()&&S.VP.IsValid())S.VP->RemoveViewportWidgetContent(S.Ice.ToSharedRef());
 for(auto& X:S.Parts)if(auto* C=X.Get())C->DestroyComponent();
 for(auto& X:S.Lights)if(auto* C=X.Get())C->DestroyComponent();
 for(auto& X:S.Cases)if(auto* C=X.Display.Get())C->DestroyComponent();
 for(auto& X:S.Lines)if(auto* C=X.Part.Get())C->DestroyComponent();
 if(auto* L=S.Liner.Get())L->DestroyComponent();
 UE_LOG(LogCryoPod,Display,TEXT("cleanup=%s seq=%.4f assemblies=%d lights=%d cargo=%d lateFrames=%d"),Why,S.Last,S.Parts.Num(),S.Lights.Num(),S.Cases.Num(),S.Maxed);
 S=State();
}
static void Stop(const TCHAR* Why){
 if(TickId.IsValid()){FTSTicker::GetCoreTicker().RemoveTicker(TickId);TickId.Reset();}
 Clear(Why);
}
static void WorldEnd(UWorld* W,bool,bool){if(!Pending.IsValid()||Pending->GetWorld()==W)DropRetry();if(S.World.Get()==W)Stop(TEXT("world cleanup"));}
// +X is left when the seated pilot faces +Y. All offsets are in cabin cm.
static FVector Ship(double T){
 return FVector(-1080.*(1.-Ease(T,1.12,5.42)),-1190.*Ease(T,10.85,14.85),-460.*(1.-Ease(T,5.60,8.25)));
}
static FVector Bay(double T){return Ship(T)+FVector(0,1190,0);}
static FTransform Leaf(double T,double Side){
 // Rotate opposing quarter cylinders along the upper and lower curved tracks,
 // then drop the pair behind the seat. The empty carriage stays at the lift.
 double Angle=HALF_PI*Ease(T,8.42,10.16),Fall=Ease(T,9.96,10.71);
 return FTransform(FQuat(FVector::UpVector,-Side*Angle),FVector(0,30.-44.*Fall+Ship(T).Y,-58.*Fall));
}
static void DockLog(const TCHAR* Label,double T){
 auto* P=S.Pod.Get();auto* C=S.Cabin.Get();
 if(!P||!C||!IsValid(P->GetOwnerPlayer()))return;
 auto* Owner=P->GetOwnerPlayer();auto* Mesh=Owner->GetMesh();
 FTransform Eye=FTransform::Identity;
 if(auto* PC=Cast<APlayerController>(Owner->GetController()))if(auto* CM=PC->PlayerCameraManager.Get())
  Eye=FTransform(CM->GetCameraRotation(),CM->GetCameraLocation()).GetRelativeTransform(C->GetComponentTransform());
 UE_LOG(LogCryoPod,Display,TEXT("route=%s at=%.4f ship=%s bay=%s leaves=%.2fdeg drop=%.2f cargo=%d"),Label,T,*Ship(T).ToString(),*Bay(T).ToString(),90.*Ease(T,8.42,10.16),58.*Ease(T,9.96,10.71),S.Cases.Num());
 auto Point=[&](const TCHAR* Bone){return C->GetSocketTransform(Bone,RTS_Component).GetLocation().ToString();};
 auto Wrist=[&](const TCHAR* Bone){return Mesh?C->GetComponentTransform().InverseTransformPosition(Mesh->GetSocketLocation(Bone)).ToString():FString(TEXT("none"));};
 UE_LOG(LogCryoPod,Display,TEXT("stage=%s seq=%.4f clipFrame=%.2f native=%d eye=%s player=%s monitor=%s chest=%s door=%s handL=%s handR=%s"),Label,T,(T-4)*30,int(S.Original),*Eye.ToString(),*Owner->GetActorTransform().GetRelativeTransform(P->GetActorTransform()).ToString(),*Point(TEXT("screen_rotation")),*Point(TEXT("chesthandle")),*Point(TEXT("door_04")),*Wrist(TEXT("hand_l")),*Wrist(TEXT("hand_r")));
}
static void Evidence(double T){
 if(!S.Capture||FScreenshotRequest::IsScreenshotRequested())return;
 auto* W=S.World.Get();if(!W||!S.Started)return;
 auto* PC=W->GetFirstPlayerController();
 bool Low=PC&&PC->PlayerCameraManager&&FRotator::NormalizeAxis(PC->PlayerCameraManager->GetCameraRotation().Pitch)<-17;
 const double Keys[]={1.82,3.55,5.30,6.94,8.34,9.17,9.85,10.78,12.78,14.76,15.8,17.9,18.27,18.96};
 if(T<6.5&&Low&&!S.Down)S.Down=true;
 else if(S.Shot<UE_ARRAY_COUNT(Keys)&&T>=Keys[S.Shot])++S.Shot;
 else return;
 FString Name=FString::Printf(TEXT("Cryo03_%s_%05dms_"),Low?TEXT("down"):TEXT("view"),FMath::RoundToInt(T*1000));
 FScreenshotRequest::RequestScreenshot(Name,true,true,false);
 DockLog(*Name,T);
}
static void Physical(UPrimitiveComponent*,USkeletalMeshComponent*);
// BP_StartingPod creates the six cases and the gun after the setup hook.
// Use only that actor's native geometry. A mesh name is not an attachment ID.
// Preserve original socket parents, relative transforms and animation ownership.
static bool CollectFixtures(USkeletalMeshComponent* Cab){
 auto* P=S.Pod.Get();if(!P)return false;
 TInlineComponentArray<UMeshComponent*> Items(P);
 for(auto* C:Items){
  if(!IsValid(C)||C==Cab||C==S.Liner.Get()||C->GetOwner()!=P||C->ComponentHasTag(TEXT("CryoFixture"))||C->bHiddenInGame||!C->IsVisible()||!C->IsRegistered())continue;
  if(S.Cases.ContainsByPredicate([C](const Cargo& X){return X.Source.Get()==C;}))continue;
  Cargo X;X.Source=C; UMeshComponent* Copy=nullptr;
  if(auto* Object=Cast<UStaticMeshComponent>(C)){
   if(!Object->GetStaticMesh())continue;
   auto* Model=NewObject<UStaticMeshComponent>(P,NAME_None,RF_Transient);
   Physical(Model,Cab);Model->SetStaticMesh(Object->GetStaticMesh());Copy=Model;
  }else if(auto* Body=Cast<USkeletalMeshComponent>(C)){
   if(!Body->GetSkinnedAsset())continue;
   auto* Model=NewObject<UPoseableMeshComponent>(P,NAME_None,RF_Transient);
   Physical(Model,Cab);Model->SetSkinnedAssetAndUpdate(Body->GetSkinnedAsset());Copy=Model;
   X.OldTick=Body->VisibilityBasedAnimTickOption;X.ChangedTick=true;
   Body->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
  }else continue;
  Copy->ComponentTags.Add(TEXT("CryoFixture"));Copy->SetVisibility(false);
  for(int32 J=0;J<C->GetNumMaterials();++J)Copy->SetMaterial(J,C->GetMaterial(J));
  X.Display=Copy;Copy->RegisterComponent();S.Cases.Add(X);C->SetHiddenInGame(true,false);
  if(!Copy->IsRegistered())return false;
  UE_LOG(LogCryoPod,Display,TEXT("fixture=%s socket=%s animated=%d bayCount=%d"),*C->GetName(),*C->GetAttachSocketName().ToString(),int(X.ChangedTick),S.Cases.Num());
 }
 return true;
}
// The seat stays on its animation component. The chest restraint uses the same
// live pose on the liner. Every other branch is anchored in the destination.
static bool Transfer(double T){
 auto* C=S.Cabin.Get();auto* L=S.Liner.Get();
 if(!C||!L||C->GetSkinnedAsset()!=L->GetSkinnedAsset())return false;
 const FVector Delta=Bay(T);
 if(!CollectFixtures(C))return false;
 L->CopyPoseFromSkeletalComponent(C);
 if(!Delta.IsNearlyZero()){
  for(auto Bone:{TEXT("droppodmoveable"),TEXT("handle"),TEXT("screen_01")}){
   FTransform Part=C->GetSocketTransform(Bone,RTS_Component);
   Part.AddToTranslation(Delta);
   if(FCString::Strcmp(Bone,TEXT("screen_01"))==0){
    const FVector Hub=C->GetSocketTransform(TEXT("screen_rotation"),RTS_Component).GetLocation();
    Part.AddToTranslation((FVector(0,84,218)-Hub)*(1.-Ease(T,7.48,9.74)));
   }
   L->SetBoneTransformByName(Bone,Part,EBoneSpaces::ComponentSpace);
  }
 }
 if(L->GetMaterial(7)!=C->GetMaterial(7))L->SetMaterial(7,C->GetMaterial(7));
 L->RefreshBoneTransforms();
 for(auto& X:S.Cases){
  auto* Origin=X.Source.Get();auto* Rep=X.Display.Get();if(!Rep)continue;
  if(!Origin){Rep->SetVisibility(false);continue;}
  if(!Origin->bHiddenInGame)Origin->SetHiddenInGame(true,false);
  if(auto* Body=Cast<USkeletalMeshComponent>(Origin)){
   auto* Skin=Cast<UPoseableMeshComponent>(Rep);
   if(!Skin||!Body->GetSkinnedAsset()||Skin->GetSkinnedAsset()!=Body->GetSkinnedAsset()){Rep->SetVisibility(false);continue;}
   Skin->CopyPoseFromSkeletalComponent(Body);Skin->RefreshBoneTransforms();
  }
  auto Tr=Origin->GetComponentTransform().GetRelativeTransform(C->GetComponentTransform());
  Tr.AddToTranslation(Delta);Rep->SetRelativeTransform(Tr);Rep->SetVisibility(Origin->GetVisibleFlag());
 }
 if(T>=15.25){
  if(S.Cases.Num()<7)UE_LOG(LogCryoPod,Warning,TEXT("Only %d destination fixtures found. Inspect box and equipment bindings."),S.Cases.Num());
  double Err=0;
  for(auto Bone:{TEXT("door_04"),TEXT("chesthandle"),TEXT("BuildGun_Socket"),TEXT("L_Box01_Socket"),TEXT("R_Box03_Socket"),TEXT("screen_rotation"),TEXT("doorhandle_l"),TEXT("doothandle_r")}){
   const auto A=C->GetSocketTransform(Bone,RTS_Component),B=L->GetSocketTransform(Bone,RTS_Component);
   Err=FMath::Max(Err,FVector::Distance(A.GetLocation(),B.GetLocation()));
  }
  UE_LOG(LogCryoPod,Display,TEXT("docked seq=%.4f pivot max error=%.6f cm"),T,Err);
  Restore();
 }
 return true;
}
static bool Pose(double T){
 auto* Cab=S.Cabin.Get();
 auto* Mesh=S.Pod->GetOwnerPlayer()->GetMesh();
 const FTransform Base=Cab->GetComponentTransform();
 const FVector WorldOffset=Ship(T);
 double Seal=Ease(T,14.65,16.35);
 if(!S.Original&&!Transfer(T))return false;
 for(int32 I=0;I<S.Parts.Num();++I){
  auto* C=S.Parts[I].Get();if(!C)return false;
  if(I==6){
   // UE +Y on the monitor bone points down. Zero offset until the release.
   const double Lift=Ease(T,7.20,9.40);
   const auto Mount=Cab->GetSocketTransform(TEXT("screen_rotation"),RTS_Component);
   const FVector Stay=Mount.InverseTransformVector(FVector(0,WorldOffset.Y,0));
   C->SetRelativeTransform(FTransform(FQuat(FVector::ForwardVector,HALF_PI),Stay+FVector(0,-69*Lift,-12*Ease(T,7.17,7.85))));
   continue;
  }
  if(I==2||I==3||I==7||I==8){
   C->SetRelativeTransform(Leaf(T,I==2||I==7?-1.:1.));continue;
  }
  const FVector P=I==0?WorldOffset:I==1?Bay(T):I==9?FVector(0,WorldOffset.Y,0):
   Bay(T)+FVector((I==5?107.:-107.)*(1-Seal),0,0);
  C->SetRelativeTransform(FTransform(P));
 }
 for(int32 I=0;I<S.Lights.Num();++I){
  auto* Lamp=S.Lights[I].Get();if(!Lamp)continue;
  FVector Fixture=I<4?FVector(75.+I*324.,177.,688.):I==4?FVector(-55.,170.,420.):FVector(I%2?42.:-42.,160.+(I-5)*285.,226.);
  Lamp->SetRelativeTransform(FTransform(Fixture+WorldOffset));
  Lamp->SetIntensity((I%2?1550.f:1820.f)*(1-Ease(T,12.38,15.22)));
 }
 for(int32 I=0;I<2;++I){
  auto& X=S.Lines[I];auto* M=X.Part.Get();if(!M)continue;
  float R=Ease(T,3.42+I*.17,5.21+I*.17);
  auto Arm=I?TEXT("lowerarm_l"):TEXT("lowerarm_r");auto Hand=I?TEXT("hand_l"):TEXT("hand_r");
  if(!IsValid(Mesh)||Mesh->GetBoneIndex(Arm)<0||Mesh->GetBoneIndex(Hand)<0||R>=.9999f){M->SetVisibility(false);continue;}
  if(!M->IsVisible())M->SetVisibility(true);
  double Side=I?1:-1;
  FVector Start=Base.InverseTransformPosition(FMath::Lerp(Mesh->GetSocketLocation(Arm),Mesh->GetSocketLocation(Hand),.46));
  X.Shape(Start+FVector(2.8*Side,0,-1.8),FVector(82*Side,61,112),R);
 }
 if(T>=16.55){
  // Outside the sealed compartment. Keep objects alive until after screen descent.
  for(auto& X:S.Parts)if(auto* C=X.Get())C->SetVisibility(false);
 }
 return true;
}
static bool Tick(float Dt){
 auto Done=[](const TCHAR* R){TickId.Reset();Clear(R);return false;};
 auto* P=S.Pod.Get();auto* W=S.World.Get();
 if(!P||!W||W->bIsTearingDown||P->IsActorBeingDestroyed()||!S.Cabin.IsValid()||!S.VP.IsValid()||!IsValid(P->GetOwnerPlayer())||!P->GetOwnerPlayer()->IsLocallyControlled())return Done(TEXT("lost owner/world"));
 if(S.Started&&!P->IsIntroSequencePlaying())return Done(TEXT("skipped or ended"));
 if(UGameplayStatics::IsGamePaused(W))return true;
 auto* A=P->Internal_GetLevelSequenceActor();
 auto* Player=IsValid(A)?A->GetSequencePlayer():nullptr;
 if(!IsValid(Player)||!Player->IsPlaying()||!P->IsIntroSequencePlaying()){
  if(S.Started)return Done(TEXT("playback stopped"));
  S.Wait+=Dt;if(S.Wait>4)return Done(TEXT("no sequence within 4s"));
  return true;
 }
 S.Started=true;
 const double T=Player->GetCurrentTime().AsSeconds();
 if(!FMath::IsFinite(T)||T<0||T+.25<S.Last)return Done(TEXT("clock reset"));
 if(T>21.5)return Done(TEXT("late/skip"));
 if(S.Last>0&&T-S.Last>.08){++S.Maxed;UE_LOG(LogCryoPod,Display,TEXT("long frame seq=%.4f delta=%.4f"),T,T-S.Last);}
 const double Prev=S.Last;
 S.Last=T;
 if(Prev<16.55&&!Pose(T))return Done(TEXT("lost hardware"));
 if(T<6.7||Prev<6.7){S.Ice->Seconds=T;S.Ice->Invalidate(EInvalidateWidgetReason::Paint);}
 const int NewStage=T<1.12?0:T<3.42?1:T<5.60?2:T<8.42?3:T<9.96?4:T<10.85?5:T<14.85?6:T<16.55?7:T<Reveal?8:9;
 if(NewStage!=S.Stage){
  S.Stage=NewStage;
  const TCHAR* Names[]={TEXT("wake"),TEXT("sideways"),TEXT("disconnect"),TEXT("lower"),TEXT("open"),TEXT("stow"),TEXT("forward"),TEXT("seal"),TEXT("native hold"),TEXT("handoff")};
  DockLog(Names[NewStage],T);
 }
 Evidence(T);
 if(T>=20.75)return Done(TEXT("native cabin"));
 return true;
}
static void Physical(UPrimitiveComponent* C,USkeletalMeshComponent* Parent){
 C->SetMobility(EComponentMobility::Movable);
 C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetGenerateOverlapEvents(false);
 C->SetCanEverAffectNavigation(false);C->SetCastShadow(false);C->SetupAttachment(Parent);
}
static bool Fit(AFGStartingPod* P,USkeletalMeshComponent* Cab){
 if(!Cab->GetSkinnedAsset()||Cab->GetNumBones()!=38||Cab->GetNumLODs()!=1||Cab->GetNumMaterials()<14)return false;
 for(auto Name:{TEXT("door_04"),TEXT("handle"),TEXT("screen_01"),TEXT("chesthandle"),TEXT("droppodmoveable"),TEXT("screen_rotation"),TEXT("doorhandle_l"),TEXT("doothandle_r")}){
  if(Cab->GetBoneIndex(Name)<0)return false;
 }
 for(int32 I=0;I<14;++I)if(!Cab->GetMaterial(I)||!Cab->IsMaterialSectionShown(I,0))return false;
 if(!Warm())return false;
 auto* Finish=UMaterialInstanceDynamic::Create(Cab->GetMaterial(3),P);
 if(!Finish)return false;
 Finish->SetTextureParameterValue(TEXT("Albedo"),Skins[0].Get());
 Finish->SetTextureParameterValue(TEXT("AO/Roughness/Metal"),Skins[1].Get());
 Finish->SetTextureParameterValue(TEXT("Normal"),Skins[2].Get());
 S.OriginalTick=Cab->VisibilityBasedAnimTickOption;
 Cab->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;S.TickChanged=true;
 auto* L=NewObject<UPoseableMeshComponent>(P,NAME_None,RF_Transient);
 S.Liner=L;
 Physical(L,Cab);L->SetSkinnedAssetAndUpdate(Cab->GetSkinnedAsset());
 L->SetVisibility(false);
 // Fixed bounds for the motion envelope prevent a disappearing approach on tight FOV.
 L->SetBoundsScale(7.f);
 for(int32 I=0;I<14;++I)L->SetMaterial(I,Cab->GetMaterial(I));
 L->RegisterComponent();
 if(!L->IsRegistered()||L->GetNumBones()!=38||L->GetBoneSpaceTransforms().Num()!=38)return false;
 for(int32 I:{4,5,8})L->ShowMaterialSection(I,I,false,0);
 for(int32 I=0;I<AssemblyCount+2;++I){
  auto* C=NewObject<UProceduralMeshComponent>(P,NAME_None,RF_Transient);
  Physical(C,Cab);
  if(I==7||I==8)C->SetMaterial(0,Cab->GetMaterial(1));else C->SetMaterial(0,Finish);
  if(I==6)C->SetupAttachment(Cab,TEXT("screen_rotation"));
  if(I<AssemblyCount){S.Parts.Add(C);Lock[I].Spawn(C);}else S.Lines[I-AssemblyCount].Part=C;
  C->RegisterComponent();if(!C->IsRegistered())return false;
 }
 for(int32 I=0;I<9;++I){
  auto* C=NewObject<UPointLightComponent>(P,NAME_None,RF_Transient);
  C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(Cab);
  C->SetRelativeTransform(FTransform(FVector(0.,160.+332*I,226.)));
  C->SetCastShadows(false);C->SetAttenuationRadius(440);C->SetIntensity(0);
  C->SetLightColor(I%2?FLinearColor(1,.72f,.49f):FLinearColor(.70f,.88f,1));
  C->RegisterComponent();S.Lights.Add(C);
 }
 if(!Pose(0))return false;
 for(int32 I=0;I<14;++I){
  if(I==5)continue;
  Cab->ShowMaterialSection(I,I,false,0);S.Hidden.Add(I);
 }
 L->SetVisibility(true);
 S.Ice=SNew(SThaw);S.VP->AddViewportWidgetContent(S.Ice.ToSharedRef(),12);
 UE_LOG(LogCryoPod,Display,TEXT("canopy glass=%s leaves=2"),*Cab->GetMaterial(1)->GetName());
 UE_LOG(LogCryoPod,Display,TEXT("native liner=%s seat=5 parked monitor=6,7 restraint=11 finish=%s cases=%d"),*L->GetName(),*Cab->GetMaterial(3)->GetName(),S.Cases.Num());
 return true;
}
void Begin(AFGStartingPod* P){
 if(!Loaded||S.Pod.Get()==P||!HighwaterPodMonitor::IsLocalPod(P))return;
 DropRetry();Stop(TEXT("new session"));
 auto* W=P->GetWorld();auto* VP=W->GetGameViewport();
 USkeletalMeshComponent* Cab=nullptr;
 TInlineComponentArray<USkeletalMeshComponent*> Meshes(P);
 for(auto* X:Meshes)if(X->GetBoneIndex(TEXT("door_04"))>=0&&X->GetBoneIndex(TEXT("screen_rotation"))>=0){Cab=X;break;}
 if(!Cab&&!P->IsIntroSequencePlaying()){
  Pending=P;
  RetryId=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Wait=0.f](float Dt) mutable {
   Wait+=Dt;auto* Owner=Pending.Get();
   if(!Owner||Wait>4){RetryId.Reset();Pending.Reset();UE_LOG(LogCryoPod,Warning,TEXT("no pod skeleton before timeout"));return false;}
   if(!Owner->IsIntroSequencePlaying())return true;
   RetryId.Reset();Pending.Reset();Begin(Owner);return false;
  }));return;
 }
 if(!Cab||!VP||!Loaded){UE_LOG(LogCryoPod,Error,TEXT("missing dependency mesh=%d viewport=%d art=%d; native playback only"),!!Cab,!!VP,int(Loaded));return;}
 double Start=FPlatformTime::Seconds();
 S.Pod=P;S.Cabin=Cab;S.World=W;S.VP=VP;
 S.Capture=FParse::Param(FCommandLine::Get(),TEXT("CryoCapture"));
 if(!Fit(P,Cab)){
  UE_LOG(LogCryoPod,Error,TEXT("assembly mismatch bones=%d mats=%d lods=%d; leaving native cabin intact"),Cab->GetNumBones(),Cab->GetNumMaterials(),Cab->GetNumLODs());
  Clear(TEXT("fit error"));return;
 }
 TickId=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&Tick));
 UE_LOG(LogCryoPod,Display,TEXT("armed CL588266 assembly=%.3fms capture=%d"),(FPlatformTime::Seconds()-Start)*1000.,int(S.Capture));
}
}

namespace Cryo {
void Install(){
 Loaded=Prepare();
 if(Loaded){
  WarmId=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&Preflight),1.f);
  CleanId=FWorldDelegates::OnWorldCleanup.AddStatic(&WorldEnd);
 }else{
  UE_LOG(LogCryoPod,Error,TEXT("Missing transfer packs. Keeping the native cabin."));
 }
 UE_LOG(LogCryoPod,Display,TEXT("Classic RC8 CryoPod 0.3.0 transfer packs=%d"),int(Loaded));
}
void Uninstall(){
 if(WarmId.IsValid()){FTSTicker::GetCoreTicker().RemoveTicker(WarmId);WarmId.Reset();}
 FWorldDelegates::OnWorldCleanup.Remove(CleanId);
 CleanId.Reset();
 DropRetry();Stop(TEXT("module shutdown"));
 Skins.Reset();Loaded=false;
}
}

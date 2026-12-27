#include "Unlocks/FGUnlockInfoOnly.h"
#include "Unlocks/FGUnlockRecipe.h"
#include "Engine/Texture2D.h"
#include "UObject/StrongObjectPtr.h"
#include "SiteUtilities.h"
#include "MineHead.h"
extern TMap<UClass*,UClass*> HWUtilityReplacements();
extern bool HWRetiredPlan(FName Key);

namespace Expedition {
 struct FCard {
  UClass* Schema;
  TArray<TStrongObjectPtr<UFGUnlock>> Original;
 };
 static TArray<FCard> Cards;
 using FRewards=TArray<TObjectPtr<UFGUnlock>>;
 static FRewards& Rewards(UClass* Schema){
  return *FindFProperty<FArrayProperty>(Schema,TEXT("mUnlocks"))->ContainerPtrToValuePtr<FRewards>(Schema->GetDefaultObject());
 }
}
bool HWContract(const TCHAR* Path,const TCHAR* Title,const TCHAR* Description,const TCHAR* Art)
{
 auto* Schema=LoadClass<UFGSchematic>(nullptr,Path);
 auto* Image=LoadObject<UTexture2D>(nullptr,Art);
 if(!Schema)return false;
 if(!Image)Image=LoadObject<UTexture2D>(nullptr,TEXT("/Highwater/Works/I_P_V3_Sheet.I_P_V3_Sheet"));
 auto* CDO=Schema->GetDefaultObject();
 auto& Card=Expedition::Cards.AddDefaulted_GetRef();
 Card.Schema=Schema;
 for(auto& Reward:Expedition::Rewards(Schema))Card.Original.Emplace(Reward.Get());
 FindFProperty<FTextProperty>(Schema,TEXT("mDisplayName"))->SetPropertyValue_InContainer(CDO,FText::FromString(Title));
 FindFProperty<FTextProperty>(Schema,TEXT("mDescription"))->SetPropertyValue_InContainer(CDO,FText::FromString(Description));
 FindFProperty<FObjectPropertyBase>(Schema,TEXT("mSmallSchematicIcon"))->SetObjectPropertyValue_InContainer(CDO,Image);
 auto* Brush=FindFProperty<FStructProperty>(Schema,TEXT("mSchematicIcon"))->ContainerPtrToValuePtr<FSlateBrush>(CDO);
 Brush->SetResourceObject(Image);Brush->ImageSize=FVector2D(128,128);
 return true;
}
void HWRestoreCards()
{
 for(auto& Card:Expedition::Cards){
  auto& List=Expedition::Rewards(Card.Schema);
  List.Reset();
  for(auto& Original:Card.Original)List.Add(Original.Get());
 }
 Expedition::Cards.Reset();
}

UClass* HWLesson(int Index)
{
 static const TCHAR* Names[]={TEXT("1"),TEXT("1_5"),TEXT("2"),TEXT("3"),TEXT("4"),TEXT("5")};
 static TWeakObjectPtr<UClass> Cache[7];
 if(!Cache[Index].IsValid()){
  if(!Index)Cache[0]=Expedition::OrderClass(0);
  else Cache[Index]=LoadClass<UFGSchematic>(nullptr,*FString::Printf(TEXT("/Game/FactoryGame/Schematics/Tutorial/Schematic_Tutorial%s.Schematic_Tutorial%s_C"),Names[Index-1],Names[Index-1]));
 }
 return Cache[Index].Get();
}
int HWTraining(UWorld* W)
{
 auto* M=AFGSchematicManager::Get(W);
 if(!M)return 0;
 for(int I=1;I<=6;++I)if(!M->IsSchematicPurchased(HWLesson(I)))return I-1;
 return 6;
}

static void HWRebuildRewards()
{
 using namespace Expedition;
 const auto Utilities=HWUtilityReplacements();
 auto* Class=LoadClass<UFGUnlockRecipe>(nullptr,TEXT("/Game/FactoryGame/Unlocks/BP_UnlockRecipe.BP_UnlockRecipe_C"));
 auto* Field=FindFProperty<FArrayProperty>(UFGUnlockRecipe::StaticClass(),TEXT("mRecipes"));
 TMap<FName,int> Training;
 auto Group=[&](int Slot,std::initializer_list<const TCHAR*> Names){
  for(auto Name:Names)Training.Add(FName(*FString::Printf(TEXT("Recipe_%s_C"),Name)),Slot);
 };

 Group(4,{TEXT("Workshop"),TEXT("PowerLine"),TEXT("XenoZapper")});
 Group(5,{TEXT("PowerPoleMk1"),TEXT("Screw"),TEXT("IronPlateReinforced"),TEXT("ConveyorPole"),TEXT("ConveyorBeltMk1"),TEXT("StorageContainerMk1")});
 FPlans Lessons[7];
 Lessons[4].Add(UHWPlaceGridDrill::StaticClass());
 auto Append=[&](UClass* Schema,const FPlans& Plans){
  if(Plans.IsEmpty())return;
  auto* Grant=NewObject<UFGUnlockRecipe>(Schema->GetDefaultObject(),Class);
  *Field->ContainerPtrToValuePtr<FPlans>(Grant)=Plans;
  Rewards(Schema).Add(Grant);
 };
 int Retired=0,Swapped=0;
 for(auto& Card:Cards){
  UClass* Schema=Card.Schema;
  const bool Starter=Schema==HWLesson(0)||Schema->GetName().StartsWith(TEXT("Schematic_Tutorial"));
  FPlans Plans;
  auto& List=Rewards(Schema);
  for(auto& Old:Card.Original){
   auto* Grant=Cast<UFGUnlockRecipe>(Old.Get());
   if(!Grant||Grant->GetOuter()->IsA<UHWStep>())continue;
   List.RemoveSingle(Grant);
   for(auto Plan:Grant->GetRecipesToUnlock()){
    if(!Plan)continue;
    const FName Key=Plan->GetFName();
    if(HWRetiredPlan(Key)){++Retired;continue;}
    if(auto* Match=Utilities.Find(Plan.Get())){Plan=*Match;++Swapped;}
    if(Starter){
     int* Gate=Training.Find(Key);
     Lessons[Gate?*Gate:6].AddUnique(Plan);
    }else Plans.AddUnique(Plan);
   }
  }
  Append(Schema,Plans);
 }
 for(int I=1;I<=6;++I)Append(HWLesson(I),Lessons[I]);
 UE_LOG(LogHighwater,Display,TEXT("Outpost curriculum %d cards, %d retired, %d utility replacements"),Cards.Num(),Retired,Swapped);
}

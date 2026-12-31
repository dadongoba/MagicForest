#include "ForestAlchemy.h"
#include "ForestDisplayText.h"
#include "ForestEndingArchive.h"
#include "ForestFrontEnd.h"
#include "DialogueSessionStorage.h"
#include "ForestTutorial.h"
#include "ForestDayCycle.h"
#include "ForestOpeningPolicy.h"
#include "ForestNarrativePrompt.h"
#include "ForestDawnProse.h"
#include "ForestLanguage.h"
#include "DialogueOutputLanguage.h"
#include "ForestTerminationNotice.h"
#include "ForestWorldZones.h"
#include "ForestElementCodex.h"
#include "ForestAlchemyGuide.h"
#include "ForestHarvestMagic.h"
#include "ForestNPCDialogueSubsystem.h"
#include "DialogueAIServiceSubsystem.h"
#include "ForestNPCInteraction.h"
#include "ForestIsometricPlayer.h"
#include "ForestMajorDrawWidget.h"
#include "AlchemyGameplaySubsystem.h"
#include "DailyMushroomSubsystem.h"
#include "AlchemyCampaignPolicy.h"
#include "Kismet/KismetSystemLibrary.h"
#include "PotionMimicWorldSubsystem.h"
#include "Components/InputComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Engine/Level.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/UnrealType.h"
#include "Internationalization/Regex.h"
#include "InputCoreTypes.h"

namespace ForestAlchemy
{
 const FName Collected(TEXT("Forest.ArcanaCollected"));
 bool IsBottle(const UStaticMeshComponent* Mesh){if(!Mesh || !Mesh->GetStaticMesh())return false;const FString N=Mesh->GetStaticMesh()->GetName();return N.StartsWith(TEXT("SM_Potions_MDL_Potion")) || N.StartsWith(TEXT("SM_EmptyPotions_MDL_EmptyPotion"));}
 bool IsCauldron(const UStaticMeshComponent* Mesh){return Mesh && Mesh->GetStaticMesh() && Mesh->GetStaticMesh()->GetName().Contains(TEXT("Cauldron_lo")) && !Mesh->GetStaticMesh()->GetName().Contains(TEXT("Handle")) && !Mesh->GetStaticMesh()->GetName().Contains(TEXT("Chains"));}
 FString StableId(const AActor* Actor)
 {
  FString S=Actor->GetPathName();FRegexPattern P(TEXT("UEDPIE_[0-9]+_"));FRegexMatcher M(P,S);TArray<TPair<int32,int32>> Ranges;while(M.FindNext())Ranges.Emplace(M.GetMatchBeginning(),M.GetMatchEnding());for(int32 I=Ranges.Num()-1;I>=0;--I)S.RemoveAt(Ranges[I].Key,Ranges[I].Value-Ranges[I].Key);return S;
 }
 FAlchemyCardSequenceItem AsSequence(const FAlchemyCardDefinition& Card){FAlchemyCardSequenceItem R;R.CardId=Card.Id;R.Type=Card.Type;R.Cost=Card.Cost;R.BracketLength=Card.BracketLength;R.Element=Card.Element;R.PipValue=Card.PipValue;return R;}
}
int32 UForestAlchemy::GetDay() const{auto* GI=GetWorld()?GetWorld()->GetGameInstance():nullptr;auto* D=GI?GI->GetSubsystem<UDailyMushroomSubsystem>():nullptr;return D?D->GetCurrentDay():1;}
bool UForestAlchemy::IsCampaignCompleted() const
{
 auto* GI=GetWorld()?GetWorld()->GetGameInstance():nullptr;auto* D=GI?GI->GetSubsystem<UDailyMushroomSubsystem>():nullptr;return D && D->IsCampaignCompleted();
}
void UForestAlchemy::ExitJourney(){if(IsCampaignCompleted() && !PendingResult())UKismetSystemLibrary::QuitGame(this,Player.Get(),EQuitPreference::Quit,false);}
bool UForestAlchemy::Persist(){return Save && UDialogueSessionStorage::Save(this,Save,TEXT("ForestDailyArcana"),0);}
TArray<FForestDailyMajor> UForestAlchemy::GetTodayMajors() const{return Save && !IsCampaignCompleted() && Save->Day==GetDay()?Save->Majors:TArray<FForestDailyMajor>();}
bool UForestAlchemy::HasDiscoveredMajor(FName Id) const
{
 if(!Save)return false;
 if(Save->DiscoveredMajorIds.Contains(Id) || Save->Majors.ContainsByPredicate([Id](const auto& C){return C.CardId==Id;}))return true;
 return Save->Brews.ContainsByPredicate([Id](const auto& B){return B.Sequence.ContainsByPredicate([Id](const auto& C){return C.CardId==Id && C.Type!=EAlchemyCardType::Pip;});});
}
int32 UForestAlchemy::GetTodayDrawCount() const{return Save && !IsCampaignCompleted() && Save->Day==GetDay()?Save->ClaimedBottles.Num():0;}
int32 UForestAlchemy::GetMaxDailyDraws() const{return FMath::Max(0,GetDefault<UForestAlchemyRules>()->MaxDailyDraws);}
TArray<FForestBrewRecord> UForestAlchemy::GetBrewRecords() const{return Save?Save->Brews:TArray<FForestBrewRecord>();}
bool UForestAlchemy::GetMajorDefinition(FName Id,FAlchemyCardDefinition& Out) const
{
 auto* A=GetWorld()->GetGameInstance()->GetSubsystem<UAlchemyGameplaySubsystem>();if(!A)return false;for(const auto& Card:A->GetMajorCards())if(Card.Id==Id){Out=Card;return true;}return false;
}
void UForestAlchemy::Setup()
{
 auto* PC=UGameplayStatics::GetPlayerController(this,0);if(!PC || !PC->GetPawn())return;Player=PC;
 if(!Save){Save=Cast<UForestAlchemySave>(UDialogueSessionStorage::Load(this,TEXT("ForestDailyArcana"),0));if(!Save)Save=Cast<UForestAlchemySave>(UGameplayStatics::CreateSaveGameObject(UForestAlchemySave::StaticClass()));}
 if(!Save){Status=TEXT("大牌记录无法创建。");return;}
 if(auto* Daily=GetWorld()->GetGameInstance()->GetSubsystem<UDailyMushroomSubsystem>())Daily->DayCompletionGate.BindWeakLambda(this,[this](int32 Day){return Save && Save->PendingAdvanceFromDay==Day && IsDayResolved(Day);});
 // Legacy unbounded calendars may have a pending day-four receipt. Keep it in
 // history, but do not let its transition reopen or block the completed campaign.
 if(IsCampaignCompleted() && (Save->PendingAdvanceFromDay>3 || (PendingResult() && PendingResult()->Day>3)))
 {
  const int32 OldPendingDay=Save->PendingAdvanceFromDay;const FString OldPendingId=Save->PendingResultId;
  Save->PendingAdvanceFromDay=0;Save->PendingResultId.Reset();
  if(!Persist()){Save->PendingAdvanceFromDay=OldPendingDay;Save->PendingResultId=OldPendingId;return;}
 }
 // Old single-receipt pending transitions must not skip unfinished daily commissions.
 if(Save->PendingAdvanceFromDay>0 && !IsDayResolved(Save->PendingAdvanceFromDay))
 {const int32 Old=Save->PendingAdvanceFromDay;Save->PendingAdvanceFromDay=0;if(!Persist()){Save->PendingAdvanceFromDay=Old;return;}}
 // A saved receipt precedes the day transition. Recovery never charges the material bag twice.
 if(Save->PendingAdvanceFromDay>0)
 {
  auto* D=GetWorld()->GetGameInstance()->GetSubsystem<UDailyMushroomSubsystem>();
  if(!D || !CompleteDay(Save->PendingAdvanceFromDay))return;
  const int32 OldPendingDay=Save->PendingAdvanceFromDay;const FString OldPendingId=Save->PendingResultId;
  Save->PendingAdvanceFromDay=0;Save->PendingResultId.Reset();
  if(!Persist()){Save->PendingAdvanceFromDay=OldPendingDay;Save->PendingResultId=OldPendingId;return;}
 }
 if(!PrepareWorldForDay(GetDay())){Status=TEXT("次日区块状态保存失败，正在重试。");return;}
 SyncDay();Input=NewObject<UInputComponent>(PC);Input->RegisterComponent();Input->Priority=200;
 Input->BindKey(EKeys::E,IE_Pressed,this,&UForestAlchemy::Interact).bConsumeInput=false;PC->PushInputComponent(Input);
 Notice=CreateWidget<UForestArcanaNotice>(PC);if(Notice){Notice->AddToViewport(40);Notice->SetVisibility(ESlateVisibility::Collapsed);}
 bReady=true;Discover();if(PendingResult() || IsCampaignCompleted())OpenWorkbench();
 if(PendingResult() && PendingResult()->NarrativeFor(ForestLanguage::IsEnglish()).IsEmpty())GenerateConsequence();
}
bool UForestAlchemy::SyncDay()
{
 if(IsCampaignCompleted())return true;
 if(!Save || Save->Day==GetDay())return true;
 CloseMajorDrawReveal();
 const int32 OldDay=Save->Day,OldSeed=Save->Seed;const auto OldCards=Save->Majors;const auto OldClaims=Save->ClaimedBottles;
 Save->Day=GetDay();Save->Seed=static_cast<int32>(FCrc::StrCrc32(*FGuid::NewGuid().ToString()));Save->Majors.Reset();Save->ClaimedBottles.Reset();
 if(!Persist()){Save->Day=OldDay;Save->Seed=OldSeed;Save->Majors=OldCards;Save->ClaimedBottles=OldClaims;Tell(TEXT("今日大牌记录保存失败，暂不能抽取。"));return false;}
 for(auto& B:Bottles)ApplyBottleState(B,false);
 if(IsWorkbenchOpen())CloseWorkbench();CommissionId=0;bNeedsCabinSpawn=true;
 bCabinSpawnReady=false;
 CabinPresence.Reset(-1);
 ClearSequence();return true;
}
void UForestAlchemy::Discover()
{
 auto* Mimic=GetWorld()->GetSubsystem<UPotionMimicWorldSubsystem>();
 if(!Mimic)return;
 for(TActorIterator<AActor> It(GetWorld());It;++It)
 {
  AActor* Actor=*It;auto* Mesh=Actor->FindComponentByClass<UStaticMeshComponent>();
  if(ForestAlchemy::IsCauldron(Mesh)){Cauldrons.AddUnique(Actor);continue;}
  if(!ForestAlchemy::IsBottle(Mesh) || Bottles.ContainsByPredicate([Actor](const FBottle& B){return B.Actor.Get()==Actor;}))continue;
  FTransform Home;if(!Mimic->GetWorkbenchPotionHomeTransform(Actor,Home))continue;
  FBottle B;B.Actor=Actor;B.Mesh=Mesh;B.Key=ForestAlchemy::StableId(Actor);B.Home=Home;B.bHidden=Actor->IsHidden();B.bCollision=Actor->GetActorEnableCollision();Bottles.Add(B);
  if(Save && !IsCampaignCompleted() && Save->Day==GetDay() && Save->ClaimedBottles.Contains(B.Key))ApplyBottleState(Bottles.Last(),true);
 }
}
void UForestAlchemy::ApplyBottleState(FBottle& Bottle,bool bClaimed)
{
 auto* Actor=Bottle.Actor.Get();if(!Actor)return;
 auto* Mimic=GetWorld()->GetSubsystem<UPotionMimicWorldSubsystem>();
 Actor->Tags.Remove(ForestAlchemy::Collected);
 if(bClaimed)
 {
  // The mimic subsystem needs the actor visible and untagged to bring it home
  // and show its existing dark, still-liquid inactive appearance.
  if(Mimic && Mimic->SetWorkbenchPotionActorInactive(Actor,true))
  {Actor->SetActorHiddenInGame(Bottle.bHidden);Actor->SetActorEnableCollision(Bottle.bCollision);return;}
  // A broken binding must not leave an apparently active, already spent bottle.
  Actor->Tags.AddUnique(ForestAlchemy::Collected);Actor->SetActorHiddenInGame(true);Actor->SetActorEnableCollision(false);return;
 }
 if(Mimic)Mimic->SetWorkbenchPotionActorInactive(Actor,false);
 Actor->SetActorHiddenInGame(Bottle.bHidden);Actor->SetActorEnableCollision(Bottle.bCollision);Actor->SetActorTransform(Bottle.Home);
}
void UForestAlchemy::StartInCabin()
{
 auto* World=GetWorld();
 if(!World || World->IsPaused() || !UForestFrontEnd::Playing(this) || (!bNeedsCabinSpawn && bCabinSpawnReady))return;
 auto* PC=Player.Get();APawn* Pawn=PC?PC->GetPawn():nullptr;if(!Pawn)return;APlayerStart* Start=nullptr;
 const bool MainMap=World->GetMapName().Contains(TEXT("DemoMap"));
 // The persistent PlayerStart exists before the streamed cabin. Neither it
 // nor a successful teleport into empty space proves the house has loaded.
 if(MainMap && (!Pawn->FindComponentByClass<UForestIsometricPlayer>() ||
    !Bottles.ContainsByPredicate([](const FBottle& B){return B.Actor.IsValid() && B.Mesh.IsValid() && B.Mesh->IsRegistered();})))return;
 for(TActorIterator<APlayerStart> It(GetWorld());It;++It)
 {
  if(It->ActorHasTag(TEXT("Forest.CabinSpawn"))){Start=*It;break;}
  if(It->GetLevel()->GetOutermost()->GetName().Contains(TEXT("Witch_House")))Start=*It;
 }
 // Level instances may have generated package names. Only accept a start in the same indoor level as a cauldron.
 if(!Start)for(TActorIterator<APlayerStart> It(GetWorld());It;++It)for(auto& Weak:Cauldrons)if(auto* C=Weak.Get())if(It->GetLevel()==C->GetLevel() && FVector::DistSquared(It->GetActorLocation(),C->GetActorLocation())<FMath::Square(1200.f))Start=*It;
 if(!Start)return;
 // The tagged MainMap start is on the carpet side of the lattice counter.
 // Prefer the cabin's own authored aisle marker when the bound bottle homes
 // confirm a short walk-up. Rest positions are stable even during bottle flight.
 APlayerStart* Aisle=nullptr;
 if(Start->ActorHasTag(TEXT("Forest.CabinSpawn")) && Pawn->FindComponentByClass<UForestIsometricPlayer>())
 {
  const float Reach=FMath::Clamp(GetDefault<UForestAlchemyRules>()->InteractionDistance,50.f,500.f);
  const auto NearestHome=[this](const APlayerStart* Marker)
  {
   double Best=TNumericLimits<double>::Max();
   for(const auto& B:Bottles)
    if(B.Actor.IsValid())Best=FMath::Min(Best,FVector::Dist2D(Marker->GetActorLocation(),B.Home.GetLocation()));
   return Best;
  };
  const double TaggedGap=NearestHome(Start);
  if(TaggedGap>Reach+100.f && TaggedGap<750.f)
  {
   for(TActorIterator<APlayerStart> It(GetWorld());It;++It)
   {
    if(*It==Start || It->ActorHasTag(TEXT("Forest.CabinSpawn")))continue;
    const FVector Delta=It->GetActorLocation()-Start->GetActorLocation();
    if(Delta.Size2D()>750.f || FMath::Abs(Delta.Z)>120.f)continue;
    const double Gap=NearestHome(*It);
    if(Gap<Reach+30.f || Gap>Reach+100.f)continue;
    // Generated level names vary. Match the actual workbench's level, not a PIE start.
    if(!Bottles.ContainsByPredicate([&](const FBottle& B){return B.Actor.IsValid() && B.Actor->GetLevel()==It->GetLevel();}))continue;
    Aisle=*It;break;
   }
   if(MainMap && !Aisle)return; // retry once the indoor marker is available
  }
 }
 if(Aisle)Start=Aisle;
 const FVector Destination=Start->GetActorLocation();
 auto* Character=Cast<ACharacter>(Pawn);
 auto* Movement=Character?Character->GetCharacterMovement():nullptr;
 if(MainMap)
 {
  // Test the support at the destination, not the pawn's current floor.
  // The landscape below the cottage is several metres too low to count.
  FHitResult Floor;
  FCollisionQueryParams Query(SCENE_QUERY_STAT(ForestCabinLanding),false,Pawn);
  if(!Movement || !World->LineTraceSingleByChannel(Floor,Destination,Destination-FVector(0,0,180),ECC_Pawn,Query) ||
     !Movement->IsWalkable(Floor))return;
 }
 const FRotator Facing(0,Start->GetActorRotation().Yaw,0);
 if(Pawn->TeleportTo(Destination,Facing,false,false))
 {
  if(Movement)Movement->StopMovementImmediately();
  PC->StopMovement();PC->SetControlRotation(Facing);bNeedsCabinSpawn=false;bCabinSpawnReady=true;CabinPresence.Reset(1);CabinProbeAfter=GetWorld()->GetTimeSeconds()+.5;
  SpawnTime=0.f;
  UE_LOG(LogTemp,Log,TEXT("Forest cabin landed day=%d marker=%s target=%s pawn=%s bottles=%d"),GetDay(),*Start->GetName(),*Destination.ToString(),*Pawn->GetActorLocation().ToString(),Bottles.Num());
  CabinFloors.Reset();
  for(TActorIterator<AActor> It(GetWorld());It;++It){TArray<UStaticMeshComponent*> Components;It->GetComponents(Components);for(auto* M:Components)if(M->GetStaticMesh())
  {const FString Path=M->GetStaticMesh()->GetPathName();if(Path.Contains(TEXT("Witch_House")) && (Path.Contains(TEXT("Floor"),ESearchCase::IgnoreCase)||Path.Contains(TEXT("Platform"),ESearchCase::IgnoreCase)))CabinFloors.Add(M);}}

 }
}
bool UForestAlchemy::OtherMenuOpen() const
{
 if(UForestTutorial::Blocking(this))return true;
 if(DrawReveal && DrawReveal->IsInViewport())return true;
 if(auto* Book=GetWorld()->GetSubsystem<UForestElementCodex>();Book && (Book->IsOpen() || Book->IsTaskJournalOpen()))return true;
 if(auto* H=GetWorld()->GetSubsystem<UForestHarvestMagic>();H && H->IsInventoryOpen())return true;
 if(auto* M=Cast<AForestNPCInteraction>(UGameplayStatics::GetActorOfClass(GetWorld(),AForestNPCInteraction::StaticClass()));M && (M->IsDialogueOpen() || M->IsFinderActive()))return true;
 return false;
}
bool UForestAlchemy::CanStartBrewing() const
{
 const auto* Cycle=GetWorld()->GetSubsystem<UForestDayCycle>();
 if(!Save || !Cycle || IsCampaignCompleted() || PendingResult())return false;
 const bool Night=Cycle->IsBrewingTime(GetDay());
 return ForestOpening::CanUsePot(Night,Night && RequiredCommissions(GetDay()).ContainsByPredicate(
  [this](int32 Id){return IsCommissionAccepted(Id) && !IsCommissionResolved(Id);}));

}
bool UForestAlchemy::HasBottleFocus() const
{
 return Focus.IsValid() && ForestAlchemy::IsBottle(Focus->FindComponentByClass<UStaticMeshComponent>());
}
bool UForestAlchemy::TutorialBottle(FVector& Location,bool& InReach) const
{
 const APawn* Pawn=Player.IsValid()?Player->GetPawn():nullptr;
 if(!Pawn || !Save || GetDay()!=1 || !ForestOpening::CanDraw(GetTodayDrawCount(),GetMaxDailyDraws()))return false;
 double Best=TNumericLimits<double>::Max();
 InReach=false;
 for(const auto& Bottle:Bottles)
 {
  const auto* Actor=Bottle.Actor.Get();
  const auto* Mesh=Bottle.Mesh.Get();
  if(!Actor || !Mesh || Actor->IsHidden() || Save->ClaimedBottles.Contains(Bottle.Key))continue;
  const auto& Rules=*GetDefault<UForestAlchemyRules>();
  if(Rules.RequiredBottleTags.ContainsByPredicate([Actor](FName Tag){return !Actor->ActorHasTag(Tag);}))continue;
  const bool Selected=Focus.Get()==Actor;
  const double Distance=FVector::DistSquared(Mesh->Bounds.Origin,Pawn->GetActorLocation());
  if(!Selected && Distance>=Best)continue;
  Best=Distance;Location=Mesh->Bounds.Origin+FVector(0,0,Mesh->Bounds.BoxExtent.Z+8);
  if(Selected){InReach=true;return true;}
 }
 return Best<TNumericLimits<double>::Max();
}
bool UForestAlchemy::CabinHints(FString& Task,FString& Action) const
{
 if(!Save || (GetCabinPresence()!=1 && !Focus.IsValid()) || PendingResult() || IsCampaignCompleted())return false;
 Task.Reset();Action.Reset();
 if(OtherMenuOpen() || IsWorkbenchOpen())return true;
 const auto L=[](const TCHAR* Z,const TCHAR* E){return ForestLanguage::Pick(Z,E);};
 const int32 Drawn=GetTodayDrawCount(),Limit=GetMaxDailyDraws();
 const auto* Cycle=GetWorld()->GetSubsystem<UForestDayCycle>();
 const bool Night=Cycle && Cycle->IsBrewingTime(GetDay());
 const bool Bottle=HasBottleFocus();
 // The opening owns both the mission text and the shortcuts. Don't repeat
 // its instructions when the player comes home after meeting the messenger.
 if(GetDay()==1 && !Night && !(Cycle && Cycle->IsDusk(GetDay())))
 {
  if(HasOpeningProgress(TEXT("leave_full")))
   Action=L(TEXT("B  背包 · J  魔法书 · K  委托手札"),TEXT("B  Inventory · J  Spellbook · K  Commissions"));
  return true;
 }
 if(Night && CanStartBrewing() && !Bottle)
 {
  Task=L(TEXT("夜已深。回到锅边，选一份委托调药，封瓶后就交付了。"),TEXT("It’s night. Choose a commission at the cauldron. Seal the brew to deliver it."));
  Action=Focus.IsValid()?L(TEXT("E  打开合成台"),TEXT("E  Open workbench")):L(TEXT("靠近炼药锅"),TEXT("Approach the cauldron"));
 }
 else if(!Bottle && Cycle && Cycle->IsDusk(GetDay()) && RequiredCommissions(GetDay()).ContainsByPredicate(
  [this](int32 Id){return IsCommissionAccepted(Id) && !IsCommissionResolved(Id);}))
 {
  Task=L(TEXT("等小地图旁亮起月亮，就能在锅边调药了。"),TEXT("When the moon appears beside the map, you can brew at the cauldron."));
  Action=L(TEXT("K  委托手札"),TEXT("K  Commissions"));
  return true;
 }
 else if(Bottle || (!Night && (Limit<=0 || Drawn<Limit)))
 {
  const FString Progress=Limit>0?FString::Printf(TEXT("  %d / %d"),Drawn,Limit):FString();
  Task=L(TEXT("晨间占卜"),TEXT("Morning fortunes"))+Progress+TEXT("\n")+
   (Drawn?L(TEXT("换一只还亮着的药瓶。每只瓶子一天只能抽一次。"),TEXT("Try another glowing bottle. Each holds one card per day.")):
    L(TEXT("走到工作台旁，找一只发光的药瓶。"),TEXT("Find a glowing bottle on the table.")));
  Action=Bottle?L(TEXT("E  抽取日运"),TEXT("E  Draw a fortune")):L(TEXT("WASD  走近药瓶"),TEXT("WASD  Walk to a bottle"));
  if(Drawn>0)Action+=L(TEXT("\nJ  魔法书 · B  背包"),TEXT("\nJ  Spellbook · B  Inventory"));
  return true;
 }
 else
 {
  bool HasTask=false;
  for(int32 Id:RequiredCommissions(GetDay()))if(IsCommissionAccepted(Id) && !IsCommissionResolved(Id)){HasTask=true;break;}
  if(HasTask)Task=L(TEXT("白天采集，天黑前回家。月亮升起后就能调药了。"),TEXT("Gather by day and be home before dark. Brew when the moon rises."));
  else if(GetDay()!=1)Task=L(TEXT("走出小屋，问问林中人有什么需要帮忙的。"),TEXT("Step outside and ask the people in the woods what they need."));
  Action=L(TEXT("WASD  移动"),TEXT("WASD  Move"));
 }
 Action+=L(TEXT("\nB  背包 · J  魔法书 · K  委托手札"),TEXT("\nB  Inventory · J  Spellbook · K  Commissions"));
 return true;
}
AActor* UForestAlchemy::FindFocus() const
{
 auto* PC=Player.Get();APawn* Pawn=PC?PC->GetPawn():nullptr;if(!Pawn || OtherMenuOpen() || IsWorkbenchOpen())return nullptr;
 const bool bIsometric=Pawn->FindComponentByClass<UForestIsometricPlayer>()!=nullptr;
 FVector Eye;FRotator Rotation;Pawn->GetActorEyesViewPoint(Eye,Rotation);if(bIsometric)Eye=Pawn->GetActorLocation()+FVector(0,0,25);
 const float Reach=FMath::Clamp(GetDefault<UForestAlchemyRules>()->InteractionDistance,50.f,500.f);const FVector End=Eye+Rotation.Vector()*Reach;
 AActor* Best=nullptr;float BestDistance=MAX_flt;
 auto Consider=[&](AActor* Actor,UStaticMeshComponent* Mesh)
 {
  if(!Actor || !Mesh || Actor->IsHidden())return;
  const FBox Box=Mesh->Bounds.GetBox().ExpandBy(5);if(!bIsometric && !FMath::LineBoxIntersection(Box,Eye,End,End-Eye))return;
  if(bIsometric && FVector::DistSquared(Box.GetClosestPointTo(Eye),Eye)>FMath::Square(Reach))return;
  const FVector Point=Box.GetClosestPointTo(Eye);const float Distance=FVector::DistSquared(Point,Eye);if(Distance>=BestDistance)return;
  FCollisionQueryParams Params(SCENE_QUERY_STAT(ArcanaBottleSight),false);Params.AddIgnoredActor(Pawn);Params.AddIgnoredActor(Actor);FHitResult Hit;
  if(GetWorld()->LineTraceSingleByChannel(Hit,Eye,Mesh->Bounds.Origin,ECC_Visibility,Params))return;
  Best=Actor;BestDistance=Distance;
 };
 // Exclude unavailable actions before comparing distance. A pot cannot win a morning draw.
 if(ForestOpening::CanDraw(GetTodayDrawCount(),GetMaxDailyDraws()))
  for(const auto& B:Bottles)if(Save && B.Actor.IsValid() && !Save->ClaimedBottles.Contains(B.Key) &&
    !GetDefault<UForestAlchemyRules>()->RequiredBottleTags.ContainsByPredicate([&B](FName Tag){return !B.Actor->ActorHasTag(Tag);}))
    Consider(B.Actor.Get(),B.Mesh.Get());
 if(CanStartBrewing())for(const auto& C:Cauldrons)if(C.IsValid())Consider(C.Get(),C->FindComponentByClass<UStaticMeshComponent>());
 return Best;
}
void UForestAlchemy::Interact(){AActor* Actor=FindFocus();if(!Actor)return;if(ForestAlchemy::IsBottle(Actor->FindComponentByClass<UStaticMeshComponent>())){if(ForestOpening::CanDraw(GetTodayDrawCount(),GetMaxDailyDraws()))TakeBottle(Actor);}else OpenWorkbench();}
bool UForestAlchemy::TakeBottle(AActor* Actor)
{
 if(IsCampaignCompleted() || !Save || PendingResult() || !SyncDay() || FindFocus()!=Actor)return false;auto* B=Bottles.FindByPredicate([Actor](const FBottle& Row){return Row.Actor.Get()==Actor;});if(!B || Save->ClaimedBottles.Contains(B->Key))return false;
 const auto* Rules=GetDefault<UForestAlchemyRules>();if(GetMaxDailyDraws()>0 && GetTodayDrawCount()>=GetMaxDailyDraws()){Tell(FString::Printf(TEXT("今天的日运已抽完（%d/%d）。按 B 查看已持有的大牌。"),GetTodayDrawCount(),GetMaxDailyDraws()));return false;}
 for(const FName Tag:Rules->RequiredBottleTags)if(!Actor->ActorHasTag(Tag)){Tell(TEXT("这瓶药剂尚不符合抽牌条件。"));return false;}
 auto* Gameplay=GetWorld()->GetGameInstance()->GetSubsystem<UAlchemyGameplaySubsystem>();if(!Gameplay)return false;
 auto Pool=Gameplay->GetMajorCards();if(!Rules->AllowedMajorIds.IsEmpty())Pool.RemoveAll([Rules](const auto& Card){return !Rules->AllowedMajorIds.Contains(Card.Id);});if(Pool.IsEmpty()){Tell(TEXT("当前没有配置可抽取的大牌。"));return false;}
 // Spent majors leave Majors during brewing; receipt sequences still remember
 // which identities were drawn today, so the remaining pool stays unique.
 Pool.RemoveAll([this](const auto& Card)
 {
  if(Save->Majors.ContainsByPredicate([&Card](const auto& Held){return Held.CardId==Card.Id;}))return true;
  for(const auto& Brew:Save->Brews)if(Brew.Day==GetDay() && Brew.Sequence.ContainsByPredicate([&Card](const auto& Used){return Used.CardId==Card.Id && Used.Type==Card.Type;}))return true;
  return false;
 });
 if(Pool.IsEmpty()){Tell(TEXT("今天可抽取的大牌都已出现。"));return false;}
 FRandomStream RNG(static_cast<int32>(HashCombine(static_cast<uint32>(Save->Seed),FCrc::StrCrc32(*B->Key))));const auto Card=Pool[RNG.RandRange(0,Pool.Num()-1)];
 FForestDailyMajor Entry;Entry.InstanceId=FGuid::NewGuid().ToString();Entry.CardId=Card.Id;Entry.SourceBottle=B->Key;Entry.Day=GetDay();Save->Majors.Add(Entry);Save->ClaimedBottles.Add(B->Key);
 const bool bNewDiscovery=!Save->DiscoveredMajorIds.Contains(Card.Id);if(bNewDiscovery)Save->DiscoveredMajorIds.Add(Card.Id);
 if(!Persist()){Save->Majors.Pop();Save->ClaimedBottles.Pop();if(bNewDiscovery)Save->DiscoveredMajorIds.Remove(Card.Id);Tell(TEXT("保存失败，药瓶没有被取走，请重试。"));return false;}
 ApplyBottleState(*B,true);
 Focus.Reset();
 if(GetDay()==1 && HasOpeningProgress(TEXT("viewed")))SaveOpeningProgress(TEXT("more"));
 ToastUntil=0;
 OpenMajorDrawReveal(Card);
 return true;
}
void UForestAlchemy::OpenMajorDrawReveal(const FAlchemyCardDefinition& Card)
{
 auto* PC=Player.Get();if(!PC)return;
 CloseMajorDrawReveal();
 DrawReveal=CreateWidget<UForestMajorDrawWidget>(PC);if(!DrawReveal)return;
 DrawReveal->Owner=this;
 DrawReveal->Configure(Card.Id,ForestAlchemyGuide::Name(Card.Id,Card.Name),GetTodayDrawCount(),GetMaxDailyDraws(),GetDay()==1 && GetTodayDrawCount()==1);
 bDrawOldCursor=PC->bShowMouseCursor;
 DrawReveal->AddToViewport(120);
 FInputModeUIOnly Mode;Mode.SetWidgetToFocus(DrawReveal->TakeWidget());PC->SetInputMode(Mode);PC->bShowMouseCursor=true;
 if(Notice)Notice->SetVisibility(ESlateVisibility::Collapsed);
}
void UForestAlchemy::CloseMajorDrawReveal()
{
 if(!DrawReveal)return;
 DrawReveal->RemoveFromParent();DrawReveal=nullptr;
 if(auto* PC=Player.Get())
 {
  PC->bShowMouseCursor=bDrawOldCursor;
  if(APawn* Pawn=PC->GetPawn())if(auto* View=Pawn->FindComponentByClass<UForestIsometricPlayer>()){View->RefreshGameplayInput();return;}
  PC->SetInputMode(FInputModeGameOnly());
 }
}
void UForestAlchemy::Tick(float DT)
{
 if(!UForestFrontEnd::Playing(this))return;
 if(!GetWorld() || !GetWorld()->IsGameWorld())return;if(!bReady){Setup();return;}if(!Player.IsValid() || !Player->GetPawn())return;
 if(bNarrativePending && GetWorld()->GetTimeSeconds()-ConsequenceStarted>45)HandleConsequence(ConsequenceRequest,false,TEXT("timeout"));
 if(PendingResult()){if(!IsWorkbenchOpen())OpenWorkbench();return;}
 if(EpilogueRequest)
 {
  if(EpilogueRequest->bEnglishEpilogue!=ForestLanguage::IsEnglish())HandleEpilogue(EpilogueRequest,false,TEXT("language_changed"));
  else if(FPlatformTime::Seconds()-EpilogueStarted>40)HandleEpilogue(EpilogueRequest,false,TEXT("timeout"));
 }
 if(IsCampaignCompleted() && !bEpilogueAttempted && !PendingResult())StartEpilogue();
 if(IsCampaignCompleted()){Focus.Reset();if(Notice)Notice->SetVisibility(ESlateVisibility::Collapsed);if(!IsWorkbenchOpen())OpenWorkbench();return;}
 if(!SyncDay())return;
 ScanTime+=DT;if(ScanTime>=.75f){ScanTime=0;Discover();}
 // Try immediately on entry/day change. Retry only while the same request is
 // pending. Closing a menu or walking away never arms another teleport.
 if(bNeedsCabinSpawn)
 {
  SpawnTime-=DT;
  if(SpawnTime<=0.f){SpawnTime=.2f;StartInCabin();}
 }
 Focus=FindFocus();
 if(Input && Input->KeyBindings.Num())Input->KeyBindings[0].bConsumeInput=Focus.IsValid();
 if(Notice && Notice->Text.IsValid())
 {
  // Once gathering starts let the resource own the player's attention. Do not
  // bring an old acceptance notice back after dismissing the pickup text.
  const auto* Harvest=GetWorld()->GetSubsystem<UForestHarvestMagic>();
  const auto* Actions=Player->GetPawn()->FindComponentByClass<UForestIsometricPlayer>();
  if((Actions && Actions->bGathering) || (Harvest && Harvest->IsNoticeVisible()))ToastUntil=0;
  const FString Message=GetWorld()->GetTimeSeconds()<ToastUntil?Toast:FString();
  const auto Shown=ForestDisplayText::Format(ForestLanguage::Display(Message),ForestDisplayText::ELayout::Rows);
  if(Notice->Text->GetText().ToString()!=Shown)Notice->Text->SetText(FText::FromString(Shown));
  Notice->SetVisibility(Message.IsEmpty() || OtherMenuOpen() || IsWorkbenchOpen()?ESlateVisibility::Collapsed:ESlateVisibility::HitTestInvisible);
 }
}
void UForestAlchemy::Tell(const FString& Message){Toast=Message;ToastUntil=GetWorld()->GetTimeSeconds()+5;Status=Message;}
TMap<FString,int32> UForestAlchemy::ReadBag() const
{
 TMap<FString,int32> Out;APawn* Pawn=Player.IsValid()?Player->GetPawn():nullptr;if(!Pawn)return Out;
 auto* P=FindFProperty<FMapProperty>(Pawn->GetClass(),TEXT("Backpack"));auto* K=P?CastField<FStrProperty>(P->KeyProp):nullptr;auto* V=P?CastField<FIntProperty>(P->ValueProp):nullptr;if(!K || !V)return Out;FScriptMapHelper H(P,P->ContainerPtrToValuePtr<void>(Pawn));for(int I=0;I<H.GetMaxIndex();++I)if(H.IsValidIndex(I))Out.Add(K->GetPropertyValue(H.GetKeyPtr(I)),V->GetPropertyValue(H.GetValuePtr(I)));return Out;
}
bool UForestAlchemy::WriteBag(const TMap<FString,int32>& Bag)
{
 APawn* Pawn=Player.IsValid()?Player->GetPawn():nullptr;if(!Pawn)return false;auto* P=FindFProperty<FMapProperty>(Pawn->GetClass(),TEXT("Backpack"));if(!P || !CastField<FStrProperty>(P->KeyProp) || !CastField<FIntProperty>(P->ValueProp))return false;
 FScriptMapHelper H(P,P->ContainerPtrToValuePtr<void>(Pawn));H.EmptyValues();for(const auto& Pair:Bag)if(Pair.Value>0){FString K=Pair.Key;int32 V=Pair.Value;H.AddPair(&K,&V);}if(auto* F=Pawn->FindFunction(TEXT("RefreshHUD")))Pawn->ProcessEvent(F,nullptr);return true;
}
TArray<FForestBrewChoice> UForestAlchemy::Choices() const
{
 TArray<FForestBrewChoice> Out;auto* H=GetWorld()->GetSubsystem<UForestHarvestMagic>();auto* A=GetWorld()->GetGameInstance()->GetSubsystem<UAlchemyGameplaySubsystem>();if(!H || !A)return Out;
 for(const auto& Pair:ReadBag())if(Pair.Value>0){FForestMagicItem I;if(!H->FindItem(Pair.Key,I))continue;FForestBrewChoice C;C.Key=TEXT("pip:")+Pair.Key;C.Name=I.Name;C.Description=I.Description;C.Card.Type=EAlchemyCardType::Pip;C.Card.CardId=FName(*I.Id);C.Card.Element=I.Element;C.Card.PipValue=I.PipValue;Out.Add(C);}
 Out.Sort([](const auto& L,const auto& R){return L.Key<R.Key;});
 for(const auto& I:GetTodayMajors()){FAlchemyCardDefinition D;if(GetMajorDefinition(I.CardId,D)){FForestBrewChoice C;C.Key=TEXT("major:")+I.InstanceId;C.Name=ForestAlchemyGuide::Name(D.Id,D.Name);FForestMajorGuide Guide;C.Description=ForestAlchemyGuide::Major(A,D.Id,Guide)?Guide.HowToUse:D.Description;C.Card=ForestAlchemy::AsSequence(D);Out.Add(C);}}
 for(const auto& D:A->GetCourtCards()){FForestBrewChoice C;C.Key=TEXT("court:")+D.Id.ToString();C.Name=D.Name;C.Description=D.Description;C.Card=ForestAlchemy::AsSequence(D);Out.Add(C);}return Out;
}
int32 UForestAlchemy::CommissionForNpc(FName Id) const
{
 const int32 Offset=Id==TEXT("natta") || Id==TEXT("blacksmith")?0:Id==TEXT("fawnia") || Id==TEXT("operator")?3:Id==TEXT("forest_witch") || Id==TEXT("novelist")?6:-1;
 return AlchemyCampaign::CommissionId(Offset,GetDay());
}
bool UForestAlchemy::IsCommissionResolved(int32 Id) const
{return Save && Save->Brews.ContainsByPredicate([Id](const auto& R){return Id>=1 && Id<=9 && R.CommissionId==Id && R.Day==(Id-1)%3+1 && R.Result.bValid;});}
bool UForestAlchemy::IsCommissionAccepted(int32 Id) const
{return Save && (Save->AcceptedCommissions.Contains(Id) || IsCommissionResolved(Id));}
bool UForestAlchemy::IsDayResolved(int32 Day) const
{
 if(Day<1||Day>3)return false;const auto Required=RequiredCommissions(Day);if(Required.IsEmpty())return false;for(int32 Id:Required)if(!IsCommissionResolved(Id))return false;return true;
}
bool UForestAlchemy::RecordConversationAcceptance(FName NpcId,int32 ExpectedDay)
{
 const int32 Id=CommissionForNpc(NpcId);auto* Dialogue=GetWorld()->GetGameInstance()->GetSubsystem<UForestNPCDialogueSubsystem>();
 if(!Save || IsNpcDisconnected(NpcId) || IsCampaignCompleted() || PendingResult() || Id<=0 || GetDay()!=ExpectedDay || !Dialogue || !Dialogue->IsWaiting() || Dialogue->GetActiveNpcId()!=NpcId)return false;
 if(IsCommissionAccepted(Id))return true;
 Save->AcceptedCommissions.Add(Id);if(!Persist()){Save->AcceptedCommissions.Remove(Id);Status=TEXT("接取保存失败，尚未登记，请重试。");return false;}
 Tell(ForestLanguage::Pick(TEXT("已记入手札。今晚回小屋调药，封瓶即可交付。"),TEXT("Request recorded. Brew at home tonight and seal the bottle to deliver it.")));return true;
}
FString UForestAlchemy::TaskStatusForNpc(FName NpcId) const
{
 const int32 Id=CommissionForNpc(NpcId);
 if(IsNpcDisconnected(NpcId))return ForestLanguage::Pick(TEXT("已不再委托"),TEXT("No further commissions"));
 if(IsCommissionResolved(Id))return ForestLanguage::Pick(TEXT("今日已封瓶"),TEXT("Sealed for today"));
 return IsCommissionAccepted(Id)?ForestLanguage::Pick(TEXT("已接下委托 · K 手札"),TEXT("Accepted · K Journal")):FString();
}
FString UForestAlchemy::CommissionNote(int32 Id) const
{
 if(!IsCommissionAccepted(Id))return {};
 auto* GI=GetWorld()?GetWorld()->GetGameInstance():nullptr;
 const auto* Dialogue=GI?GI->GetSubsystem<UForestNPCDialogueSubsystem>():nullptr;
 const FString Note=Dialogue?Dialogue->GetCommissionNote(Id):FString();
 if(!Note.IsEmpty())return Note;
 return IsCommissionResolved(Id)?ForestLanguage::Pick(TEXT("未留下详细记录。"),TEXT("No details recorded.")):
  ForestLanguage::Pick(TEXT("已应下这份委托，具体用途还得再问。"),TEXT("Commission accepted. Ask about the intended use."));
}

FString UForestAlchemy::TaskJournal() const
{
 if(!Save)return ForestLanguage::Pick(TEXT("正在翻找记录……"),TEXT("Opening journal…"));
 FString Out;
 auto* G=GetWorld()->GetGameInstance()->GetSubsystem<UAlchemyGameplaySubsystem>();
 if(G)for(int32 Day=GetDay();Day>0;--Day)
 {
  FString Entries;
  for(const auto& C:G->GetCommissions())
  {
   if(C.CustomerOrderIndex!=Day || !IsCommissionAccepted(C.OrderIndex))continue;
   const bool Sealed=IsCommissionResolved(C.OrderIndex);
   const FString State=!Sealed?ForestLanguage::Pick(TEXT("待调配"),TEXT("To brew")):
    Day==GetDay() && !IsDayResolved(Day)?ForestLanguage::Pick(TEXT("已封瓶"),TEXT("Sealed")):ForestLanguage::Pick(TEXT("已完成"),TEXT("Complete"));
   Entries+=ForestDialogue::NpcName(C.CharacterId)+TEXT("  ·  ")+State+TEXT("\n")+CommissionNote(C.OrderIndex)+TEXT("\n\n");
  }
  if(Day==1 && GetDay()==1 && !Entries.IsEmpty() && Save->Brews.IsEmpty())
   Entries+=ForestLanguage::Pick(
    TEXT("再去问问委托人，听到的新线索会记在这里。合上手札，按 J 对照元素图鉴，估一估各需要多少。天黑后回小屋调药，封瓶就能交付。"),
    TEXT("Ask the client for details. New clues appear here. Close the journal and press J to compare them with the element guide. Brew at the cabin after dark and seal the bottle to deliver it."));
  if(!Entries.IsEmpty())Out+=FString::Format(*ForestLanguage::Pick(TEXT("第 {0} 天\n\n"),TEXT("Day {0}\n\n")),{Day})+Entries;
 }
 for(const auto& R:Save->Brews)if(R.WorldOutcome.bDisconnected && R.Day<GetDay())
  Out+=ForestLanguage::Display(R.Customer)+ForestLanguage::Pick(TEXT(" · 已不再委托\n"),TEXT(" · No further commissions\n"));
 return Out.IsEmpty()?ForestLanguage::Pick(TEXT("还没人托你办事。"),TEXT("No commissions yet.")):Out.TrimEnd();
}
TArray<FAlchemyCommissionDefinition> UForestAlchemy::Commissions() const
{
 TArray<FAlchemyCommissionDefinition> Out;if(IsCampaignCompleted())return Out;for(const auto& C:GetWorld()->GetGameInstance()->GetSubsystem<UAlchemyGameplaySubsystem>()->GetCommissions())if(C.CustomerOrderIndex==GetDay() && RequiredCommissions(GetDay()).Contains(C.OrderIndex) && IsCommissionAccepted(C.OrderIndex) && !IsCommissionResolved(C.OrderIndex) && GetDay()>=1 && GetDay()<=AlchemyCampaign::LastDay)Out.Add(C);return Out;
}
bool UForestAlchemy::CurrentCommission(FAlchemyCommissionDefinition& Out) const{return !IsCampaignCompleted() && RequiredCommissions(GetDay()).Contains(CommissionId) && IsCommissionAccepted(CommissionId) && !IsCommissionResolved(CommissionId) && GetWorld()->GetGameInstance()->GetSubsystem<UAlchemyGameplaySubsystem>()->GetCommission(CommissionId,Out) && Out.CustomerOrderIndex==GetDay();}
void UForestAlchemy::ReturnToRequests()
{
 if(!IsWorkbenchOpen() || PendingResult() || IsCampaignCompleted())return;
 CommissionId=0;Status.Reset();ClearSequence();
}
void UForestAlchemy::ChooseCommission(int32 Id){if(!Commissions().ContainsByPredicate([Id](const auto& C){return C.OrderIndex==Id;}))return;CommissionId=Id;Sequence.Reset();SelectedSlot=INDEX_NONE;bConfirming=false;Status=TEXT("点击素材或大牌，按顺序放入调配槽。移除或退出不会扣除物品。");RefreshUI();}
void UForestAlchemy::AddChoice(const FForestBrewChoice& C)
{
 FAlchemyCommissionDefinition Comm;if(!CurrentCommission(Comm)){Status=TEXT("请先选择今晚的委托。");RefreshUI();return;}
 if(!Choices().ContainsByPredicate([&C](const auto& Available){return Available.Key==C.Key;})){Status=TEXT("物品信息已更新，请重新选择。");RefreshUI();return;}
 int32 Used=0;for(const auto& S:Sequence)if(S.Key==C.Key)++Used;
 if(Sequence.Num()>=Comm.SlotCount)Status=TEXT("调配槽已满，请移除或调整顺序。");
 else if(C.Key.StartsWith(TEXT("major:")) && Used>0)Status=TEXT("这一张大牌已经放入槽中。");
 else if(C.Key.StartsWith(TEXT("pip:")) && Used>=ReadBag().FindRef(C.Key.Mid(4)))Status=TEXT("这种元素小物的可用数量不足。");
 else {Sequence.Add(C);SelectedSlot=Sequence.Num()-1;bConfirming=false;Status=TEXT("已放入调配槽；还未扣除物品。");}RefreshUI();
}
void UForestAlchemy::RemoveSlot(){if(Sequence.IsValidIndex(SelectedSlot)){Sequence.RemoveAt(SelectedSlot);SelectedSlot=INDEX_NONE;bConfirming=false;Status.Reset();}RefreshUI();}
void UForestAlchemy::MoveSlot(int32 Direction){int32 Other=SelectedSlot+Direction;if(Sequence.IsValidIndex(SelectedSlot) && Sequence.IsValidIndex(Other)){Sequence.Swap(SelectedSlot,Other);SelectedSlot=Other;bConfirming=false;Status.Reset();}RefreshUI();}
void UForestAlchemy::ClearSequence(){Sequence.Reset();SelectedSlot=INDEX_NONE;bConfirming=false;Status.Reset();RefreshUI();}
bool UForestAlchemy::Evaluate(FAlchemyEvaluationResult& Out) const{FAlchemyCommissionDefinition Comm;if(!CurrentCommission(Comm))return false;TArray<FAlchemyCardSequenceItem> Items;for(const auto& C:Sequence)Items.Add(C.Card);if(!GetWorld()->GetGameInstance()->GetSubsystem<UAlchemyGameplaySubsystem>()->EvaluateAlchemySequence(CommissionId,Items,Out))return false;int32 Grade=0;return ForestOutcome::Rate(Out,Grade);}
bool UForestAlchemy::IsWorkbenchOpen() const{return Workbench && Workbench->IsInViewport();}
bool UForestAlchemy::PreviewDraft(FAlchemyVector& Out,int32& Cost) const
{
 auto* GI=GetWorld()?GetWorld()->GetGameInstance():nullptr;auto* G=GI?GI->GetSubsystem<UAlchemyGameplaySubsystem>():nullptr;if(!G)return false;
 TArray<FAlchemyCardSequenceItem> Items;for(const auto& C:Sequence)Items.Add(C.Card);return G->PreviewAlchemySequence(Items,Out,Cost);
}
void UForestAlchemy::OpenMajorGuide(bool bFortunes)
{
 if(!IsWorkbenchOpen() || PendingResult() || IsCampaignCompleted() || bGuideSuspended)return;
 auto* Book=GetWorld()->GetSubsystem<UForestElementCodex>();if(!Book)return;
 bGuideSuspended=true;Workbench->SetVisibility(ESlateVisibility::Hidden);
 if(bFortunes)Book->OpenTodayMajors();
 else {Book->ShowDailyMajors(false);Book->Open();}
 if(!Book->IsOpen())ResumeWorkbenchGuide();
 else if(!bFortunes)Workbench->OnGuideRead();
}
void UForestAlchemy::ResumeWorkbenchGuide()
{
 bGuideSuspended=false;if(!IsWorkbenchOpen())return;Workbench->SetVisibility(ESlateVisibility::Visible);Workbench->Refresh();
 if(auto* PC=Player.Get()){FInputModeUIOnly Mode;Mode.SetWidgetToFocus(Workbench->TakeWidget());PC->SetInputMode(Mode);PC->bShowMouseCursor=true;}
}
void UForestAlchemy::OpenWorkbench()
{
 if(OtherMenuOpen() || IsWorkbenchOpen() || !Save)return;
 // Reopening a receipt or the epilogue must work even after the clock resets.
 if(!PendingResult() && !IsCampaignCompleted() && !CanStartBrewing())return;
 if(Notice)Notice->SetVisibility(ESlateVisibility::Collapsed);
 if(PendingResult() || IsCampaignCompleted())
 {
  if(!Workbench){Workbench=CreateWidget<UForestBrewWidget>(Player.Get());if(!Workbench)return;Workbench->Owner=this;}
  bOldCursor=Player->bShowMouseCursor;Workbench->AddToViewport(110);FInputModeUIOnly Mode;Mode.SetWidgetToFocus(Workbench->TakeWidget());Player->SetInputMode(Mode);Player->bShowMouseCursor=true;
  GenerateConsequence();RefreshUI();return;
 }
 // Opening the new panel replaces the legacy cauldron UI rather than layering two panels.
 if(APawn* Pawn=Player->GetPawn()){if(auto* P=FindFProperty<FObjectPropertyBase>(Pawn->GetClass(),TEXT("CauldronPanel")))if(auto* W=Cast<UUserWidget>(P->GetObjectPropertyValue_InContainer(Pawn)))W->RemoveFromParent();if(auto* P=FindFProperty<FBoolProperty>(Pawn->GetClass(),TEXT("CauldronOpen")))P->SetPropertyValue_InContainer(Pawn,false);}
 if(APawn* Pawn=Player->GetPawn())
 {
  auto* P=FindFProperty<FMapProperty>(Pawn->GetClass(),TEXT("CauldronContents"));auto* K=P?CastField<FStrProperty>(P->KeyProp):nullptr;auto* V=P?CastField<FIntProperty>(P->ValueProp):nullptr;
  if(K && V){FScriptMapHelper OldPot(P,P->ContainerPtrToValuePtr<void>(Pawn));auto Bag=ReadBag();for(int32 I=0;I<OldPot.GetMaxIndex();++I)if(OldPot.IsValidIndex(I))Bag.FindOrAdd(K->GetPropertyValue(OldPot.GetKeyPtr(I)))+=FMath::Max(0,V->GetPropertyValue(OldPot.GetValuePtr(I)));if(WriteBag(Bag))OldPot.EmptyValues();}
 }
 if(!Workbench){Workbench=CreateWidget<UForestBrewWidget>(Player.Get());if(!Workbench)return;Workbench->Owner=this;}Workbench->BeginWorkbenchVisit();
 CommissionId=0;Status.Reset();Sequence.Reset();SelectedSlot=INDEX_NONE;bConfirming=false;
 bOldCursor=Player->bShowMouseCursor;Workbench->AddToViewport(110);Workbench->Refresh();FInputModeUIOnly Mode;Mode.SetWidgetToFocus(Workbench->TakeWidget());Player->SetInputMode(Mode);Player->bShowMouseCursor=true;
}
void UForestAlchemy::CloseWorkbench(){if(bGuideSuspended){if(auto* Book=GetWorld()->GetSubsystem<UForestElementCodex>();Book && Book->IsOpen())Book->Close();bGuideSuspended=false;}if(IsCampaignCompleted() || PendingResult())return;if(Workbench)Workbench->RemoveFromParent();Sequence.Reset();SelectedSlot=INDEX_NONE;bConfirming=false;if(Player.IsValid()){Player->SetInputMode(FInputModeGameOnly());Player->bShowMouseCursor=bOldCursor;}}
void UForestAlchemy::RefreshUI(){if(auto* Archive=GetWorld()->GetGameInstance()->GetSubsystem<UForestEndingArchive>())Archive->Capture(this);if(IsWorkbenchOpen())Workbench->Refresh();}
void UForestAlchemy::ConfirmBrew()
{
 if(!IsWorkbenchOpen() || !CanStartBrewing())return;
 FAlchemyCommissionDefinition Comm;
 if(!CurrentCommission(Comm)){Status=TEXT("请先选择今晚的委托。");bConfirming=false;RefreshUI();return;}
 if(Sequence.Num()>Comm.SlotCount){Status=TEXT("调配槽已满，请移除或调整顺序。");bConfirming=false;RefreshUI();return;}
 FAlchemyEvaluationResult Result;if(Sequence.IsEmpty() || !Evaluate(Result) || !Result.bValid){Status=TEXT("请先选择委托并放入材料。");RefreshUI();return;}
 if(!bConfirming){bConfirming=true;Status=TEXT("确认将消耗槽内的元素小物及大牌，并在此交付当前委托。今日仍有效的委托全部结算后才会结束当天。再次点击「确认封瓶」继续。");RefreshUI();return;}
 FString RulesError;if(!ForestOutcome::Ready(RulesError)){Status=RulesError;bConfirming=false;RefreshUI();return;}
 const auto BeforeBag=ReadBag();auto AfterBag=BeforeBag;const auto BeforeCards=Save->Majors;
 // Resolve the final, localized identities before any inventory write. Draft
 // labels may be stale if naming finished while the workbench was open.
 const auto* Harvest=GetWorld()->GetSubsystem<UForestHarvestMagic>();
 TArray<FForestMagicItem> Ingredients;
 for(const auto& C:Sequence)
 {
  if(C.Key.StartsWith(TEXT("pip:")))
  {
   const FString K=C.Key.Mid(4);FForestMagicItem I;
   if(AfterBag.FindRef(K)<=0 || !Harvest || !Harvest->FindItem(K,I) || FName(*I.Id)!=C.Card.CardId ||
      I.Element!=C.Card.Element || I.PipValue!=C.Card.PipValue)
   {
    Status=ForestLanguage::Pick(TEXT("背包里的材料有变，请重新选择。"),TEXT("The ingredients changed. Please choose them again."));
    bConfirming=false;RefreshUI();return;
   }
   Ingredients.Add(MoveTemp(I));--AfterBag.FindOrAdd(K);
  }
  if(C.Key.StartsWith(TEXT("major:")) && !Save->Majors.ContainsByPredicate([&C](const auto& M){return M.InstanceId==C.Key.Mid(6);})){Status=TEXT("今日大牌已变化，请重新调配。");bConfirming=false;RefreshUI();return;}
 }
 if(!WriteBag(AfterBag)){Status=TEXT("背包不可写，未完成合成。");bConfirming=false;RefreshUI();return;}
 for(const auto& C:Sequence)if(C.Key.StartsWith(TEXT("major:")))Save->Majors.RemoveAll([&C](const auto& M){return M.InstanceId==C.Key.Mid(6);});
 FForestBrewRecord R;R.ReceiptId=FGuid::NewGuid().ToString();R.Customer=Comm.Customer;R.Day=GetDay();R.CommissionId=CommissionId;R.Result=Result;
 auto* Gameplay=GetWorld()->GetGameInstance()->GetSubsystem<UAlchemyGameplaySubsystem>();
 FDialoguePersonaProfile Profile;
 if(!Gameplay || !Gameplay->GetPersonaProfile(Comm.CharacterId,Profile) || Comm.Wish.IsEmpty() || Comm.SensoryPrompt.IsEmpty() || Profile.SecretPast.IsEmpty())
 {WriteBag(BeforeBag);Save->Majors=BeforeCards;Status=TEXT("委托背景不完整，未完成合成。请检查配置。");bConfirming=false;RefreshUI();return;}
 const FName MemoryId=Comm.CharacterId==TEXT("blacksmith")?FName(TEXT("natta")):Comm.CharacterId==TEXT("operator")?FName(TEXT("fawnia")):FName(TEXT("forest_witch"));
 auto* Memory=GetWorld()->GetGameInstance()->GetSubsystem<UForestNPCDialogueSubsystem>();
 if(!ForestOutcome::Build(CommissionId,Result,PreviousRegionState(Comm.CharacterId,GetDay()),R.WorldOutcome)){WriteBag(BeforeBag);Save->Majors=BeforeCards;Status=TEXT("委托后果配置无效，未封瓶。");return;}
 for(const auto& C:Sequence)R.Sequence.Add(C.Card);
 R.ConsequencePrompt=ForestNarrativePrompt::Build(Gameplay,R,Memory?Memory->GetCompactMemoryJson(MemoryId):TEXT(""),OutcomeMemory(MemoryId),Ingredients);
 Save->Brews.Add(R);Save->PendingResultId=R.ReceiptId;
 if(!Persist())
 {
  WriteBag(BeforeBag);Save->Majors=BeforeCards;Save->Brews.Pop();Save->PendingResultId.Reset();Persist();Status=TEXT("保存失败，已撤回本次扣料，请重试。");bConfirming=false;RefreshUI();return;
 }
 Sequence.Reset();SelectedSlot=INDEX_NONE;bConfirming=false;Status.Reset();GenerateConsequence();RefreshUI();
}
TStatId UForestAlchemy::GetStatId() const{RETURN_QUICK_DECLARE_CYCLE_STAT(UForestAlchemy,STATGROUP_Tickables);}
void UForestAlchemy::Deinitialize(){for(auto& Request:HistoryTranslationRequests)if(Request)Request->Owner.Reset();HistoryTranslationRequests.Reset();HistoryTranslationAttempts.Reset();if(EpilogueRequest)EpilogueRequest->Owner.Reset();EpilogueRequest=nullptr;if(ConsequenceRequest)ConsequenceRequest->Owner.Reset();ConsequenceRequest=nullptr;CloseMajorDrawReveal();if(Workbench)Workbench->RemoveFromParent();if(Player.IsValid() && Input)Player->PopInputComponent(Input);if(Notice)Notice->RemoveFromParent();Super::Deinitialize();}

const FForestBrewRecord* UForestAlchemy::PendingResult() const
{
 if(!Save || Save->PendingResultId.IsEmpty())return nullptr;
 return Save->Brews.FindByPredicate([this](const auto& R){return R.ReceiptId==Save->PendingResultId;});
}
void UForestConsequenceRequest::Completed(bool bSuccess,const FString& Text)
{if(Owner.IsValid()){if(bHistoryTranslation)Owner->HandleHistoryTranslation(this,bSuccess,Text);else if(bEpilogue)Owner->HandleEpilogue(this,bSuccess,Text);else Owner->HandleConsequence(this,bSuccess,Text);}}
void UForestAlchemy::GenerateConsequence()
{
 const auto* R=PendingResult();if(!R || bNarrativePending || (!R->NarrativeFor(ForestLanguage::IsEnglish()).IsEmpty() && (!R->WorldOutcome.bDisconnected || !R->NoticeFor(ForestLanguage::IsEnglish()).IsEmpty())))return;
 auto* Context=NewObject<UForestConsequenceRequest>(this);Context->Owner=this;Context->ReceiptId=R->ReceiptId;Context->bEnglishConsequence=ForestLanguage::IsEnglish();ConsequenceRequest=Context;bNarrativePending=true;ConsequenceStarted=GetWorld()->GetTimeSeconds();
 if(!R->NarrativeFor(ForestLanguage::IsEnglish()).IsEmpty()){StartPlayerNotice(Context);return;}
 auto* AI=GetWorld()->GetGameInstance()->GetSubsystem<UDialogueAIServiceSubsystem>();
 if(!AI || !AI->HasApiKey() || R->ConsequencePrompt.IsEmpty()){HandleConsequence(Context,false,TEXT("unavailable"));return;}
 // The entire prompt was frozen before dispatch. Neither active UI nor day state is read by the callback.
 FDialogueMessage Message;Message.Role=TEXT("user");Message.Content=R->ConsequencePrompt;
 Message.Content+=Context->bEnglishConsequence?ForestNarrativePrompt::EnglishInstruction():TEXT("\n只输出中文故事，全文200至300个汉字，不计标点。");
 FDialogueAICompletion Done;Done.BindDynamic(Context,&UForestConsequenceRequest::Completed);
 AI->RequestChatCompletion({Message},0.7f,800,Done);
}
void UForestAlchemy::HandleConsequence(UForestConsequenceRequest* Context,bool bSuccess,const FString& Text)
{
 if(Context && Context==ConsequenceRequest && Context->bEnglishConsequence!=ForestLanguage::IsEnglish()){bNarrativePending=false;Context->Owner.Reset();ConsequenceRequest=nullptr;RefreshUI();return;}
 const auto* Pending=PendingResult();if(!Context || Context!=ConsequenceRequest || !Pending || Pending->ReceiptId!=Context->ReceiptId)return;
 auto* R=Save->Brews.FindByPredicate([Context](const auto& Item){return Item.ReceiptId==Context->ReceiptId;});if(!R)return;
 if(Context->bNoticePending)
 {
  const FString Candidate=Text.TrimStartAndEnd();auto* AI=GetWorld()->GetGameInstance()->GetSubsystem<UDialogueAIServiceSubsystem>();
  if(!Context->bNoticeReview && bSuccess && Candidate.Len()>=30 && ForestTerminationNotice::HasCommissioner(*R,Candidate) && (!Context->bEnglishConsequence || DialogueOutputLanguage::IsEnglishProse(Candidate)) && Candidate.Len()<=(Context->bEnglishConsequence?900:240) && !Candidate.Contains(TEXT("```")) && AI && GetWorld()->GetTimeSeconds()-ConsequenceStarted<35)
  {
   Context->CandidateNotice=Candidate;Context->bNoticeReview=true;
   FDialogueMessage Message;Message.Role=TEXT("user");Message.Content=ForestTerminationNotice::ReviewPrompt(*R,Context->bEnglishConsequence,Candidate);
   FDialogueAICompletion Done;Done.BindDynamic(Context,&UForestConsequenceRequest::Completed);AI->RequestChatCompletion({Message},0.f,220,Done);return;
  }
  const bool Approved=Context->bNoticeReview && bSuccess && ForestTerminationNotice::AcceptReview(Text);
  R->NoticeFor(ForestLanguage::IsEnglish())=Approved?Context->CandidateNotice:ForestTerminationNotice::Fallback(*R,Context->bEnglishConsequence);R->bPlayerNoticeFallback=!Approved;
  bNarrativePending=false;Context->Owner.Reset();ConsequenceRequest=nullptr;Status=Persist()?TEXT(""):TEXT("结果保存失败，请继续重试。");RefreshUI();return;
 }
 FString Story=Text.TrimStartAndEnd();bool Good=bSuccess && Story.Len()>=80 && Story.Len()<=(Context->bEnglishConsequence?2400:1800) && (!Context->bEnglishConsequence || DialogueOutputLanguage::IsEnglishProse(Story)) && !Story.Contains(TEXT("```"));
 const bool English=Context->bEnglishConsequence;
 int32 Size=0;
 if(English)Size=DialogueOutputLanguage::Words(Story);
 else for(TCHAR Character:Story)if(Character>=0x4e00 && Character<=0x9fff)++Size;
 if(!English && Size==0)Good=false;
 if(!Context->DawnFirstDraft.IsEmpty())
 {
  // Even a timed-out rewrite must not erase a usable result or consume the recipe again.
  if(!Good || !ForestDawnProse::InRange(English,Size))
   Story=Context->DawnFirstDraft;
  Good=true;
  Context->DawnFirstDraft.Reset();
 }
 else if(Good && ForestDawnProse::CanPolish(English,Size,!Context->DawnFirstDraft.IsEmpty(),R->WorldOutcome.bDisconnected,GetWorld()->GetTimeSeconds()-ConsequenceStarted))
 {
  auto* AI=GetWorld()->GetGameInstance()->GetSubsystem<UDialogueAIServiceSubsystem>();
  if(AI && AI->HasApiKey())
  {
   Context->DawnFirstDraft=Story;
   FString Instruction=ForestDawnProse::Instruction(English,Size);
   Instruction.ReplaceInline(TEXT("%d"),*FString::FromInt(Size));
   if(!English)Instruction.ReplaceInline(TEXT("{delta}"),*FString::FromInt(FMath::Abs(250-Size)));
   FDialogueMessage Message;Message.Role=TEXT("user");
   Message.Content=R->ConsequencePrompt+(English?ForestNarrativePrompt::EnglishInstruction():FString())+Instruction+Story;
   FDialogueAICompletion Done;Done.BindDynamic(Context,&UForestConsequenceRequest::Completed);
   AI->RequestChatCompletion({Message},0.35f,800,Done);return;
  }
 }
 R->bNarrativeFallback=!Good;
 if(Good)R->NarrativeFor(ForestLanguage::IsEnglish())=Story;
 else R->NarrativeFor(Context->bEnglishConsequence)=ForestNarrativePrompt::PublicResult(*R,Context->bEnglishConsequence);
 if(R->WorldOutcome.bDisconnected && R->NoticeFor(ForestLanguage::IsEnglish()).IsEmpty()){Persist();StartPlayerNotice(Context);return;}
 bNarrativePending=false;Context->Owner.Reset();ConsequenceRequest=nullptr;
 Status=Persist()?TEXT(""):TEXT("结果保存失败，请点击继续重试；不会再次扣料。");RefreshUI();
}
void UForestAlchemy::FinishResult()
{
 const auto* R=PendingResult();if(!R)return;
 if(bNarrativePending){Status=TEXT("正在推演，请稍候。超时会自动显示本地结算。");RefreshUI();return;}
 const int32 ReceiptDay=R->Day;
 if(!IsDayResolved(ReceiptDay))
 {
  const FString OldId=Save->PendingResultId;Save->PendingResultId.Reset();
  if(!Persist()){Save->PendingResultId=OldId;Status=TEXT("结算归档失败，请重试。不会重复扣料。");RefreshUI();return;}
  CommissionId=0;Status.Reset();
  if(CanStartBrewing() && IsWorkbenchOpen())RefreshUI();
  else CloseWorkbench();
  return;
 }
 Save->PendingAdvanceFromDay=ReceiptDay;
 if(!Persist()){Status=TEXT("结算保存失败，请重试。不会重复扣料。");RefreshUI();return;}
 auto* Daily=GetWorld()->GetGameInstance()->GetSubsystem<UDailyMushroomSubsystem>();
 if(!Daily || !CompleteDay(ReceiptDay)){Status=TEXT("换天保存失败，请重试。不会重复扣料。");RefreshUI();return;}
 const FString PendingId=Save->PendingResultId;Save->PendingResultId.Reset();Save->PendingAdvanceFromDay=0;
 if(!Persist()){Save->PendingResultId=PendingId;Save->PendingAdvanceFromDay=ReceiptDay;Status=TEXT("换天已记录，结算归档失败，请重试。");RefreshUI();return;}
 if(IsCampaignCompleted()){Status.Reset();Sequence.Reset();RefreshUI();return;}
 CloseWorkbench();SyncDay();Tell(ForestLanguage::Pick(TEXT("天亮了。去工作台旁抽取今天的日运吧。"),TEXT("Morning has come. Draw today’s fortunes from the bottles on the worktable.")));
}

void UForestAlchemy::RefreshHarvestItem(const FForestMagicItem& Item)
{
 // Draft choices may update their prose; committed receipts remain snapshots.
 for(auto& Choice:Sequence)if(Choice.Key==TEXT("pip:")+Item.InventoryKey)
 {Choice.Name=Item.Name;Choice.Description=Item.Description;}
 RefreshUI();
}

TArray<int32> UForestAlchemy::RequiredCommissions(int32 Day) const
{
 TArray<int32> Out;if(Day<1||Day>3)return Out;
 for(int32 Offset:{0,3,6})if(!IsNpcDisconnected(ForestOutcome::PersonaForCommission(Day+Offset),Day))Out.Add(Day+Offset);return Out;
}
bool UForestAlchemy::IsNpcDisconnected(FName Id,int32 Day) const
{
 if(!Save)return false;if(Day==0)Day=GetDay();Id=ForestOutcome::Canonical(Id);
 return Save->Brews.ContainsByPredicate([&](const auto& R){return R.WorldOutcome.Revision && R.WorldOutcome.Persona==Id && ForestOutcomePolicy::LineUnavailable(R.WorldOutcome.bDisconnected,R.Day,Day);});
}
bool UForestAlchemy::AllLinesDisconnectedAfter(int32 Day) const
{return RequiredCommissions(Day+1).IsEmpty();}
int32 UForestAlchemy::PreviousRegionState(FName Persona,int32 Day) const
{
 int32 State=0,Latest=0;Persona=ForestOutcome::Canonical(Persona);
 if(Save)for(const auto& R:Save->Brews)if(R.WorldOutcome.Revision && R.WorldOutcome.Persona==Persona && R.Day<Day && R.Day>=Latest){Latest=R.Day;State=R.WorldOutcome.NextState;}
 return State;
}
int32 UForestAlchemy::NpcWorkState(FName Id) const
{
 if(IsNpcDisconnected(Id))return 3;
 int32 Grade=0,Latest=0;Id=ForestOutcome::Canonical(Id);
 if(Save)for(const auto& R:Save->Brews)if(R.WorldOutcome.Revision && R.WorldOutcome.Persona==Id && R.Day<GetDay() && R.Day>=Latest){Latest=R.Day;Grade=R.WorldOutcome.Grade;}
 return Grade<2?0:Grade==2?1:2;
}
FString UForestAlchemy::OutcomeCatalog(FName Id,TArray<FName>& FactIds) const
{
 FString Out;Id=ForestOutcome::Canonical(Id);
 if(Save)for(const auto& R:Save->Brews)if(R.WorldOutcome.Revision && R.WorldOutcome.Persona==Id && R.Day<GetDay())
 {const FName Fact(*FString::Printf(TEXT("outcome.day%d"),R.Day));FactIds.AddUnique(Fact);Out+=Fact.ToString()+TEXT("：")+R.WorldOutcome.TaskFact+TEXT("\n态度：")+R.WorldOutcome.NpcFact;
  if(R.Day==GetDay()-1 || R.WorldOutcome.bDisconnected)Out+=TEXT("\n承接：")+R.WorldOutcome.Continuity;Out+=TEXT("\n");}
 return Out;
}
FString UForestAlchemy::OutcomeMemory(FName Id) const
{
 TArray<FName> Facts;const FString Out=OutcomeCatalog(Id,Facts);if(Out.IsEmpty())return TEXT("");
 return TEXT("【本人已发生的任务事实，必须承接，不能复述内部规则】\n")+Out+
 (IsNpcDisconnected(Id)?TEXT("【当前约束】委托线已终止。没有今日新委托，不得索取材料、提供新用途、答应再试一次或宣称接取。仍能谈话和看物品，面对玩家须承认实际损失与不再托付。保持原有性格和熟悉度，不泄露过去身份。\n"):
 TEXT("【当前约束】上一次无论好坏都记得，后续每日新委托照常。可以抱怨，但不可拒绝全部后续委托。历史工序问题可自行做必要补救，不虚构旧事成功。只谈已发生的任务；这些历史结果不透露今日配方数字，不自动解锁秘密。\n"));
}
FString UForestAlchemy::OutcomeFallback(FName Id) const
{
 const FForestBrewRecord* Last=nullptr;Id=ForestOutcome::Canonical(Id);
 if(Save)for(const auto& R:Save->Brews)if(R.WorldOutcome.Revision && R.WorldOutcome.Persona==Id && R.Day<GetDay() && (!Last||Last->Day<R.Day))Last=&R;
 return Last?Last->WorldOutcome.Fallback:FString();
}
bool UForestAlchemy::PrepareWorldForDay(int32 Day)
{
 if(!Save||Day<=1||Day>3)return true;
 auto* Zones=GetWorld()->GetSubsystem<UForestWorldZones>();if(!Zones)return false;
 for(const FName Persona:{FName(TEXT("blacksmith")),FName(TEXT("operator")),FName(TEXT("novelist"))})
 {
  const FForestBrewRecord* Last=nullptr;
  for(const auto& R:Save->Brews)if(R.WorldOutcome.Revision && R.WorldOutcome.Persona==Persona && R.Day<Day && (!Last||Last->Day<R.Day))Last=&R;
  if(!Last)continue;const auto& O=Last->WorldOutcome;
  for(int32 I=0;I<2;++I)
  {
   FForestZoneState State;State.ResourceAvailabilityScale=I?O.AvailabilityB:O.AvailabilityA;State.bHideUnavailableResources=false;State.bHarvestEnabled=true;
   const int32 Severity=ForestOutcomePolicy::SectorSeverity(O.NextState,I==1);
   State.StateId=Severity==0?FName(TEXT("normal")):O.Visual;
   State.MapStateId=Severity==0?State.StateId:FName(*FString::Printf(TEXT("%s_s%d"),*O.Visual.ToString(),Severity));
   State.NpcStateId=O.bDisconnected?TEXT("disconnected"):O.Grade<2?TEXT("normal"):O.Grade==2?TEXT("busy"):TEXT("handling_failure");State.SourceReceiptId=Last->ReceiptId;
   if(!Zones->SetZoneState(FName(*(O.Region.ToString()+(I?TEXT("_gather_b"):TEXT("_gather_a")))),State,Day))return false;
  }
 }
 return true;
}
bool UForestAlchemy::CompleteDay(int32 Day)
{
 auto* Daily=GetWorld()->GetGameInstance()->GetSubsystem<UDailyMushroomSubsystem>();if(!Daily)return false;
 if(!IsDayResolved(Day))return false;
 const bool Ending=Day==3||AllLinesDisconnectedAfter(Day);
 // Future zone writes are idempotent and must all succeed before the calendar advances.
 if(!Ending && Daily->GetCurrentDay()<=Day && !PrepareWorldForDay(Day+1))return false;
 return Daily->ConfirmSynthesisForDay(Day,Ending);
}

void UForestAlchemy::StartPlayerNotice(UForestConsequenceRequest* Context)
{
 const auto* R=PendingResult();if(!R || !Context || Context!=ConsequenceRequest)return;
 Context->bNoticePending=true;
 auto* AI=GetWorld()->GetGameInstance()->GetSubsystem<UDialogueAIServiceSubsystem>();
 if(!AI || !AI->HasApiKey() || GetWorld()->GetTimeSeconds()-ConsequenceStarted>=35){HandleConsequence(Context,false,TEXT("notice_unavailable"));return;}
 FDialogueMessage Message;Message.Role=TEXT("user");Message.Content=ForestTerminationNotice::GeneratePrompt(*R,Context->bEnglishConsequence);
 FDialogueAICompletion Done;Done.BindDynamic(Context,&UForestConsequenceRequest::Completed);AI->RequestChatCompletion({Message},.7f,350,Done);
}

bool UForestAlchemy::IsMajorDrawRevealOpen() const{return DrawReveal && DrawReveal->IsInViewport();}
bool UForestAlchemy::HasOpeningProgress(FName Id) const{return Save && Save->OpeningTutorialProgress.Contains(Id);}
bool UForestAlchemy::SaveOpeningProgress(FName Id)
{
 if(!Save || (Id!=TEXT("draw")&&Id!=TEXT("guide")&&Id!=TEXT("viewed")&&Id!=TEXT("leave")&&Id!=TEXT("more")&&Id!=TEXT("leave_full")))return false;
 if(HasOpeningProgress(Id))return true;Save->OpeningTutorialProgress.Add(Id);if(Persist())return true;Save->OpeningTutorialProgress.Remove(Id);return false;
}
int32 UForestAlchemy::GetCabinPresence() const
{
 if(!bCabinSpawnReady || !Player.IsValid() || !Player->GetPawn())return -1;
 const double Now=GetWorld()->GetTimeSeconds();if(Now<CabinProbeAfter)return CabinPresence.Confirmed;CabinProbeAfter=Now+.2;
 APawn* Pawn=Player->GetPawn();const FVector Point=Pawn->GetActorLocation();
 // Geometry footprint also works when an indoor floor does not block Visibility.
 for(const auto& Weak:CabinFloors)if(auto* M=Weak.Get())
 {const FBox Box=M->Bounds.GetBox().ExpandBy(FVector(8,8,0));if(Point.X>=Box.Min.X&&Point.X<=Box.Max.X&&Point.Y>=Box.Min.Y&&Point.Y<=Box.Max.Y&&Point.Z>=Box.Min.Z-30&&Point.Z<=Box.Max.Z+230)return CabinPresence.Observe(1);}
 FCollisionQueryParams Query(SCENE_QUERY_STAT(OpeningCabinFloor),true);Query.AddIgnoredActor(Pawn);FHitResult Hit;
 if(!GetWorld()->LineTraceSingleByChannel(Hit,Point+FVector(0,0,20),Point-FVector(0,0,600),ECC_Visibility,Query))return CabinPresence.Observe(-1); // airborne/unknown trace never proves the player left
 auto* M=Cast<UStaticMeshComponent>(Hit.GetComponent());const bool Indoor=(Hit.GetActor()&&Hit.GetActor()->ActorHasTag(TEXT("Forest.CabinInterior")))||(M&&M->GetStaticMesh()&&M->GetStaticMesh()->GetPathName().Contains(TEXT("Witch_House")));
 return CabinPresence.Observe(Indoor?1:0);
}

TArray<FString> UForestAlchemy::CompletedEpilogues(bool English) const
{
 if(!Save)return {};const auto& P=Save->EpiloguesFor(English);if(P.Num()!=4||P.ContainsByPredicate([](const auto& S){return S.TrimStartAndEnd().IsEmpty();}))return {};return {P[3],P[0],P[1],P[2]};
}

#include "ForestJourneyValidation.h"

#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "ForestAlchemy.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "ForestDayCycle.h"
#include "ForestElementRegions.h"
#include "ForestEnding.h"
#include "ForestFrontEnd.h"
#include "ForestHarvestMagic.h"
#include "ForestLanguage.h"
#include "ForestIsometricPlayer.h"
#include "ForestDawnJournal.h"
#include "Engine/GameViewportClient.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Animation/AnimationAsset.h"
#include "ForestNPCDialogueSubsystem.h"
#include "ForestNPCInteraction.h"
#include "ForestWorldOutcome.h"
#include "ForestGroundPattern.h"
#include "ForestWorldZones.h"
#include "AlchemyGameplaySubsystem.h"
#include "DialogueAIServiceSubsystem.h"
#include "DialogueSessionStorage.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "UnrealClient.h"
#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#endif
#if __has_include("ForestLiveZones.h")
#include "ForestLiveZones.h"
#define FOREST_LIVE_HAS_ZONES 1
#else
#define FOREST_LIVE_HAS_ZONES 0
#endif

namespace ForestLive
{
 enum class EPhase { Boot, Day, Draw, CloseDraw, Scout, Meet, Gesture, Accept, Gather, Reach, Pickup, Bag, Home, Bench,
                     Choose, Confirm, Seal, Settle, End, Exit };

 // A private, freshly created Windows user directory is mandatory. Never clean,
 // overwrite or reuse an old test, project or player directory.
 bool Claim(FString& Out)
 {
#if PLATFORM_WINDOWS
  FString Base;
  if(!FParse::Value(FCommandLine::Get(),TEXT("-UserDir="),Base))return false;
  FPaths::NormalizeDirectoryName(Base);
  if(Base.Len()<4 || Base[1]!=':' || Base[2]!='/' || Base.Contains(TEXT("..")) ||
     Base.Contains(TEXT("//")) || Base.Mid(2).Contains(TEXT(":")))return false;
  const FString Leaf=FPaths::GetCleanFilename(Base),Prefix=TEXT("ForestLiveJourney-");
  FGuid Id;
  if(!Leaf.StartsWith(Prefix) || Leaf.Len()!=Prefix.Len()+32 ||
     !FGuid::ParseExact(Leaf.Mid(Prefix.Len()),EGuidFormats::Digits,Id) || !Id.IsValid())return false;
  const auto Full=[](FString P){P=FPaths::ConvertRelativePathToFull(P);FPaths::NormalizeDirectoryName(P);return P;};
  const FString Saved=Base/TEXT("Saved");
  if(!Full(FPaths::ProjectUserDir()).Equals(Base,ESearchCase::IgnoreCase) ||
     !Full(FPaths::ProjectSavedDir()).Equals(Saved,ESearchCase::IgnoreCase))return false;
  auto& Files=IFileManager::Get();
  if(!Files.DirectoryExists(*Base) || !Files.DirectoryExists(*Saved))return false;
  for(FString Path=Saved;Path.Len()>3;Path=FPaths::GetPath(Path))
  {
   const uint32 Flags=::GetFileAttributesW(*Path);
   if(Flags==INVALID_FILE_ATTRIBUTES || !(Flags&FILE_ATTRIBUTE_DIRECTORY) || (Flags&FILE_ATTRIBUTE_REPARSE_POINT))return false;
  }
  if(::GetFileAttributesW(*(Saved/TEXT("SaveGames")))!=INVALID_FILE_ATTRIBUTES ||
     ::GetLastError()!=ERROR_FILE_NOT_FOUND)return false;
  const FString Folder=Saved/TEXT("LiveJourney");
  if(!::CreateDirectoryW(*Folder,nullptr))return false; // exclusive, including reparse points
  Out=Folder;return true;
#else
  return false;
#endif
 }

 struct FRun
 {
  TWeakObjectPtr<UWorld> World;
  TUniquePtr<TGuardValue<FString>> LocaleScope;
  EPhase Phase=EPhase::Boot;
  double Start=FPlatformTime::Seconds(),Next=0,Limit=Start+90.,ShotLimit=0;
  int32 Day=1,Index=0,Done=0,Actual=0,Supplied=0,Majors=0,Shots=0,Step=0;
  bool NoShots=false,ZonesOK=true,Finished=false,HasMajor=false;
  FString Folder,Queued,ShotFile,Last,Reason;
  TArray<TSharedPtr<FJsonValue>> Events,Zones;
  TArray<int32> Ids;
  TArray<FString> Keys[3];
  TMap<FString,int32> Before;
  FString MajorId;
  TWeakObjectPtr<ACameraActor> Observer;
  TMap<FString,FTransform> Cameras;
  int32 Angle=0;
  int32 Held=0,Turned=0,Land=0,Water=0;
  bool SeenLand=false,SeenWater=false;
  double PlacedAt=0.;
  FVector Morning=FVector::ZeroVector;
  TWeakObjectPtr<AForestElementResource> Target;
  struct FNeed {int32 For;EAlchemyElement Element;int32 Pip;};
  TArray<FNeed> Needs;
  void Log(const FString& Message)
  {
   Last=Message;
   UE_LOG(LogTemp,Display,TEXT("[ForestLiveJourney] day=%d delivered=%d %s"),Day,Done,*Message);
   auto Row=MakeShared<FJsonObject>();Row->SetNumberField(TEXT("day"),Day);
   Row->SetNumberField(TEXT("t"),FPlatformTime::Seconds()-Start);
   Row->SetNumberField(TEXT("delivered"),Done);Row->SetStringField(TEXT("step"),Message);
   Events.Add(MakeShared<FJsonValueObject>(Row));
  }
  bool Report()
  {
   if(Folder.IsEmpty())return false;
   auto R=MakeShared<FJsonObject>();
   R->SetBoolField(TEXT("finished"),Finished);R->SetBoolField(TEXT("passed"),Finished && Reason.IsEmpty() && ZonesOK);
   R->SetStringField(TEXT("reason"),Reason);
   R->SetStringField(TEXT("scope"),TEXT("Standalone development session. Real map, pawn Backpack, actors, viewport, brew and settlement. Offline menu entry, direct positioning, simulated acceptance signal, target pips, native player actions (reported separately from any direct collection), accelerated clock. No keyboard, AI, online epilogue, archive or navigation test."));
   R->SetNumberField(TEXT("day"),Day);R->SetNumberField(TEXT("deliveries"),Done);
   R->SetNumberField(TEXT("real_collections"),Actual);R->SetNumberField(TEXT("supplemental_grants"),Supplied);
   R->SetNumberField(TEXT("land_actions"),Land);
   R->SetNumberField(TEXT("swim_actions"),Water);
   R->SetStringField(TEXT("language"),ForestLanguage::Current());
   R->SetNumberField(TEXT("spent_majors"),Majors);R->SetNumberField(TEXT("screenshots"),Shots);
   R->SetBoolField(TEXT("screenshots_enabled"),!NoShots);
   R->SetBoolField(TEXT("zone_checks_enabled"),FOREST_LIVE_HAS_ZONES!=0);
   R->SetArrayField(TEXT("zones"),Zones);R->SetArrayField(TEXT("events"),Events);
   FString Text;
   return FJsonSerializer::Serialize(R,TJsonWriterFactory<>::Create(&Text)) &&
    FFileHelper::SaveStringToFile(Text,*(Folder/TEXT("journey.json")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
  }
  void End(const FString& Failure)
  {
   Reason=Failure;Finished=true;Phase=EPhase::Exit;
   if(!ZonesOK && Reason.IsEmpty())Reason=TEXT("zone checks failed");
   Log(Reason.IsEmpty()?FString(TEXT("PASS")):TEXT("FAIL ")+Reason);
   if(!Report())UE_LOG(LogTemp,Error,TEXT("[ForestLiveJourney] no report written"));
   LocaleScope.Reset();
   FPlatformMisc::RequestExit(false);
  }
  void Move(EPhase To,const FString& What,bool Capture=false,double Delay=.25)
  {
   Phase=To;const double Now=FPlatformTime::Seconds();Limit=Now+60.;Next=Now+Delay;
   ++Step;Log(What);
   if(Capture && !NoShots)Queued=FString::Printf(TEXT("%03d_d%d_%s.png"),Step,Day,*What);
   if(!Report())End(TEXT("cannot persist report"));
  }
  void Environment(UWorld* W,const FString& When)
  {
#if FOREST_LIVE_HAS_ZONES
   auto Sample=ForestLiveZones::Capture(W,Day,When);
   if(!Sample.IsValid()){ZonesOK=false;return;}
   bool OK=false;ZonesOK&=Sample->TryGetBoolField(TEXT("passed"),OK) && OK;
   Zones.Add(MakeShared<FJsonValueObject>(Sample));
#endif
  }
 };
}

// Called by the front-end tick, which also ticks while its menu is paused.
bool UForestJourneyValidation::TickLive(UWorld* W)
{
 using namespace ForestLive;
 static const bool Enabled=PLATFORM_WINDOWS && FParse::Param(FCommandLine::Get(),TEXT("ForestLiveJourney")) &&
     FParse::Param(FCommandLine::Get(),TEXT("game")) && !GIsEditor && !IsRunningCommandlet() && !IsRunningDedicatedServer();
 if(!Enabled || !W || W->WorldType!=EWorldType::Game)return false;
 static FRun R;
 if(R.Finished)return true;
 const double Now=FPlatformTime::Seconds();
 if(R.Folder.IsEmpty())
 {
  if(!Claim(R.Folder)){R.End(TEXT("refused UserDir: expected unused private Windows directory"));return true;}
  R.NoShots=FParse::Param(FCommandLine::Get(),TEXT("ForestLiveNoShots"));
  R.World=W;
  if(W->GetOutermost()->GetName()!=TEXT("/Game/DreamscapeSeries/DreamscapeTower/Maps/DemoMap"))
  {R.End(TEXT("unexpected world: launch the full DemoMap explicitly"));return true;}
  R.Log(TEXT("isolated_windows_game"));
  if(!R.Report()){R.End(TEXT("cannot write startup report"));return true;}
 }
 const auto Fail=[&](const FString& Why){R.End(Why);return true;};
 if(!R.World.IsValid() || R.World.Get()!=W || !IsInGameThread())return Fail(TEXT("world changed"));
 if(Now-R.Start>420. || Now>R.Limit || R.Step>240)
  return Fail(FString::Printf(TEXT("timeout phase=%d last=%s"),int32(R.Phase),*R.Last));
 auto* GI=W->GetGameInstance();
 if(!GI)return true;
 auto* AI=GI->GetSubsystem<UDialogueAIServiceSubsystem>();
 if(!AI || AI->HasApiKey())return Fail(TEXT("AI must be disabled before play"));
 if(Now<R.Next)return true;
 if(!R.ShotFile.IsEmpty())
 {
  if(!FScreenshotRequest::IsScreenshotRequested() && IFileManager::Get().FileSize(*R.ShotFile)>0)
  {++R.Shots;R.Log(TEXT("screenshot ")+FPaths::GetCleanFilename(R.ShotFile));R.ShotFile.Reset();}
  else if(Now>R.ShotLimit)return Fail(TEXT("screenshot timeout"));
  else return true;
 }
 if(!R.Queued.IsEmpty())
 {
  if(FScreenshotRequest::IsScreenshotRequested())return true;
  R.ShotFile=R.Folder/R.Queued;R.Queued.Reset();R.ShotLimit=Now+18.;
  FScreenshotRequest::RequestScreenshot(R.ShotFile,true,false,false,FIntRect(),true);
  return true;
 }
 auto* PC=UGameplayStatics::GetPlayerController(W,0);
 auto* P=PC?Cast<ACharacter>(PC->GetPawn()):nullptr;
 if(!W->HasBegunPlay() || !W->GetGameViewport() || !P)return true;
 auto* A=W->GetSubsystem<UForestAlchemy>();
 auto* H=W->GetSubsystem<UForestHarvestMagic>();
 auto* Regions=W->GetSubsystem<UForestElementRegions>();
 auto* Cycle=W->GetSubsystem<UForestDayCycle>();
 auto* D=GI->GetSubsystem<UForestNPCDialogueSubsystem>();
 auto* G=GI->GetSubsystem<UAlchemyGameplaySubsystem>();
 auto* F=GI->GetSubsystem<UForestFrontEnd>();
 auto* Storage=GI->GetSubsystem<UDialogueSessionStorage>();
 if(!A || !H || !Regions || !Cycle || !D || !G || !F || !Storage)return Fail(TEXT("missing gameplay subsystem"));
 if(R.Phase==EPhase::Boot)
 {
  if(F->HasRun || A->GetDay()!=1 || A->IsCampaignCompleted() || Storage->Contains(TEXT("ForestDailyArcana"),0))
    return Fail(TEXT("refused existing journey"));
  FString Language;
  if(!FParse::Value(FCommandLine::Get(),TEXT("-culture="),Language))Language=TEXT("zh-Hans");
  // Keep locale selection in this run. UE's ini key may not be an absolute path.
  R.LocaleScope=ForestLanguage::ScopedTestLanguage(Language);
  if(!R.LocaleScope || ForestLanguage::Current()!=Language)
    return Fail(TEXT("isolated language setting"));
  R.Log(TEXT("locale ")+Language);
  ForestLanguage::DismissInitialChoice();D->SetOfflineTestMode(true);
  Storage->RunId();F->HasRun=true;F->Resume();
  R.Move(EPhase::Day,TEXT("offline_start_skip_model_setup"),false,1.);
  return true;
 }
 if(!A->bReady || A->Player.Get()!=PC || !A->Save || !F->IsPlaying)return true;
 if(A->GetDay()!=R.Day)return Fail(TEXT("unexpected calendar transition"));
 const auto Place=[&](FVector Center,double Radius,double Height,int32 N)
 {
  const FVector Offset=FRotator(0,45.*N,0).Vector()*Radius;
  const FRotator Face=(-Offset).Rotation();
  if(!P->TeleportTo(Center+Offset+FVector(0,0,Height),Face,false,false))return false;
  PC->SetControlRotation(Face);PC->StopMovement();
  if(auto* M=P->GetCharacterMovement())M->StopMovementImmediately();
  return true;
 };
 auto* Manager=Cast<AForestNPCInteraction>(UGameplayStatics::GetActorOfClass(W,AForestNPCInteraction::StaticClass()));
 if(Manager)Manager->bOfflineTestMode=true;
 const auto Persona=[](int32 Id){return FName(Id<=3?TEXT("natta"):Id<=6?TEXT("fawnia"):TEXT("forest_witch"));};
 switch(R.Phase)
 {
 case EPhase::Day:
 {
  if(!A->IsCabinSpawnReady() || A->Bottles.IsEmpty() || A->Cauldrons.IsEmpty() || !Manager)return true;
  if(Manager->IsDialogueOpen())Manager->FinishInteraction();
#if FOREST_LIVE_HAS_ZONES
  if(!ForestLiveZones::Ready(W,R.Day))return true;
#endif
  if(A->GetTodayDrawCount()!=0 || !A->GetTodayMajors().IsEmpty() ||
     A->Save->Day!=R.Day || A->Save->Brews.Num()!=R.Done || A->PendingResult())return Fail(TEXT("day reset"));
  R.Ids=A->RequiredCommissions(R.Day);
  if(R.Ids.Num()!=3 || A->GetMaxDailyDraws()!=3)return Fail(TEXT("unexpected daily rules"));
  R.Index=0;R.Needs.Reset();R.HasMajor=false;R.SeenLand=false;R.SeenWater=false;
  if(R.Day==1)R.Morning=P->GetActorLocation();
  for(auto& Keys:R.Keys)Keys.Reset();
  R.Environment(W,TEXT("start"));
  R.Log(FString::Printf(TEXT("cabin location %s, bottles %d, focus %s"),*P->GetActorLocation().ToString(),A->Bottles.Num(),*GetNameSafe(A->FindFocus())));
  R.Move(EPhase::Draw,TEXT("cabin_ready"),true,.9);break;
 }
 case EPhase::Draw:
 {
  const int32 Before=A->GetTodayDrawCount();
  if(!Before)
  {
   R.Log(TEXT("morning settled ")+P->GetActorLocation().ToString());
   if(A->GetCabinPresence()!=1 || FVector::Dist(P->GetActorLocation(),R.Morning)>125.)
     return Fail(TEXT("morning landing outside the cabin"));
  }
  if(Before==3){R.Angle=0;R.Move(EPhase::Scout,TEXT("draws_complete"));break;}
  for(auto& Bottle:A->Bottles)
  {
   auto* Mesh=Bottle.Mesh.Get();
   if(!Mesh || !Bottle.Actor.IsValid() || A->Save->ClaimedBottles.Contains(Bottle.Key))continue;
   for(int32 N=0;N<8;++N)
   {
    if(!Place(Mesh->Bounds.Origin,147.,24.,N))continue;
    AActor* Focus=A->FindFocus();
    if(!Focus || !A->TakeBottle(Focus))continue;
    if(A->GetTodayDrawCount()!=Before+1 || !A->IsMajorDrawRevealOpen())return Fail(TEXT("real bottle did not reveal a card"));
    R.Move(EPhase::CloseDraw,FString::Printf(TEXT("draw_%d"),Before+1),Before==0,1.);
    return true;
   }
  }
  return Fail(TEXT("no reachable unclaimed real bottle"));
 }
 case EPhase::CloseDraw:
  A->CloseMajorDrawReveal();R.Move(EPhase::Draw,TEXT("dismiss_card"));break;
 case EPhase::Scout:
 {
  if(R.NoShots || R.Angle>=3)
  {
   PC->SetViewTarget(P);
   if(auto* Cam=R.Observer.Get())Cam->Destroy();
   R.Observer.Reset();R.Move(EPhase::Meet,TEXT("return_from_observation"));break;
  }
  // Lock all three days to the same locations and angles, even if placement changes.
  const FString Areas[]={TEXT("fire"),TEXT("wind"),TEXT("water")};
  const FString Area=Areas[R.Angle++];
  const FName Sector(*(Area+TEXT("_gather_a")));
  if(!R.Cameras.Contains(Area))
  {
   double Best=-1.e9;
   for(TActorIterator<AForestElementResource> It(W);It;++It)
   {
    if(It->ZoneId!=Sector || It->bZoneReserve)continue;
    const FVector At=It->RestLocation+FVector(0,0,36);
    const double Rank=ForestGroundPattern::Field(At.X,At.Y);
    if(Rank<=Best)continue;
    for(int32 I=0;I<8;++I)
    {
     const FRotator Look(-52.,45.*I,0);
     const FVector Eye=At-Look.Vector()*(It->bWaterShell?750.:915.);
     FCollisionQueryParams Trace(SCENE_QUERY_STAT(ForestLiveSight),true,*It);
     if(!It->bWaterShell && W->LineTraceTestByChannel(Eye,At,ECC_Visibility,Trace))continue;
     R.Cameras.Add(Area,FTransform(Look,Eye));Best=Rank;break;
    }
   }
  }
  if(!R.Cameras.Contains(Area)){R.Log(TEXT("no clear view ")+Area);break;}
  if(!R.Observer.IsValid())R.Observer=W->SpawnActor<ACameraActor>();
  if(!R.Observer.IsValid())return Fail(TEXT("cannot spawn test camera"));
  R.Observer->GetCameraComponent()->SetFieldOfView(58.f);
  R.Observer->GetCameraComponent()->bConstrainAspectRatio=false;
  R.Observer->SetActorTransform(R.Cameras[Area]);
  PC->SetViewTarget(R.Observer.Get());
  R.Move(EPhase::Scout,TEXT("sector_")+Area,true,1.15);break;
 }
 case EPhase::Meet:
 {
  if(!Manager || !Manager->Widget || !Manager->Widget->IsInViewport())return true;
  const int32 Id=R.Ids[R.Index];const FName Who=Persona(Id);
  if(Manager->IsDialogueOpen() && D->GetActiveNpcId()!=Who)Manager->FinishInteraction();
  for(TActorIterator<ACharacter> It(W);It && !Manager->IsDialogueOpen();++It)
  {
   if(*It==P || Manager->PersonaId(*It)!=Who)continue;
   for(int32 N=0;N<8;++N)
    if(Place(It->GetActorLocation(),145.,0,N) && Manager->TryInteractWith(*It))break;
  }
  if(!Manager->IsDialogueOpen()){R.Next=Now+.65;return true;}
  if(D->GetActiveNpcId()!=Who || !D->IsOfflineTestMode())return Fail(TEXT("wrong resident or online dialogue"));
  R.Move(EPhase::Gesture,FString::Printf(TEXT("npc_%d"),Id),true,.54);break;
 }
 case EPhase::Gesture:
 {
  const int32 Id=R.Ids[R.Index];
  if(!Manager || !Manager->IsDialogueOpen())return Fail(TEXT("conversation lost before gesture"));
  for(TActorIterator<ACharacter> It(W);It;++It)if(*It!=P && Manager->PersonaId(*It)==Persona(Id))
  {
   auto* Node=It->GetMesh()?It->GetMesh()->GetSingleNodeInstance():nullptr;
   R.Log(TEXT("greeting clip ")+GetNameSafe(Node?Node->GetCurrentAsset():nullptr));break;
  }
  if(const auto* Rig=P->FindComponentByClass<UForestIsometricPlayer>())
   R.Log(FString::Printf(TEXT("sight c%d %d->%d"),Id,Rig->DefaultClearSpeakers,Rig->FramedClearSpeakers));
  R.Move(EPhase::Accept,FString::Printf(TEXT("talk_%d"),Id),R.Day==1,.67);break;
 }
 case EPhase::Accept:
 {
  const int32 Id=R.Ids[R.Index];const FName Who=Persona(Id);
  if(!Manager || !Manager->IsDialogueOpen() || !Manager->Widget || !Manager->Widget->IsInViewport() ||
     D->GetActiveNpcId()!=Who || D->IsWaiting())
    return Fail(TEXT("no active offline conversation"));
  // Simulate only the verified turn's acceptance signal. Never forge the ledger.
  bool Accepted=false;
  {
   TGuardValue<bool> VerifiedTurn(D->bWaiting,true);
   Accepted=A->RecordConversationAcceptance(Who,R.Day);
  }
  Manager->FinishInteraction();
  if(!Accepted || !A->IsCommissionAccepted(Id))return Fail(TEXT("native commission acceptance"));
  FAlchemyCommissionDefinition C;
  if(!G->GetCommission(Id,C) || C.SlotCount!=R.Day+3)return Fail(TEXT("commission config"));
  // Day 1 and 2 deliberately underdose the forge. Wind recovers and water
  // changes independently. The game's own evaluation chooses the grades.
  // The second day's only Water 2 already went to Fawnia. Test oversupply
  // with 4/1/4 on c8 instead. A first-day Wind 3 exercises recovery on day 3.
  const double Ratio=(Id==1 || Id==2)?.5:Id==4?.60:Id==8?4./3.:1.;
  auto Need=[&](EAlchemyElement E,int32 Value)
  {
   if(Value>0)R.Needs.Add({R.Index,E,FMath::Max(1,int32(FMath::RoundToInt(Value*Ratio)))});
  };
  Need(EAlchemyElement::Fire,C.Target.Fire);Need(EAlchemyElement::Wind,C.Target.Wind);Need(EAlchemyElement::Water,C.Target.Water);
  const bool Last=++R.Index==3;
  if(Last){R.Index=0;if(A->Commissions().Num()!=3 || R.Needs.IsEmpty())return Fail(TEXT("incomplete task list"));}
  R.Move(Last?EPhase::Gather:EPhase::Meet,FString::Printf(TEXT("simulated_acceptance_%d"),Id));break;
 }
 case EPhase::Gather:
 {
  if(Manager && Manager->IsDialogueOpen())Manager->FinishInteraction();
  H->DismissNotice();
  const auto Need=R.Needs[R.Index];
  R.Before=A->ReadBag();
  if(Need.Pip<1 || Need.Pip>10 || !H->HasBagSpace())return Fail(TEXT("invalid required pip or full backpack"));
  for(TActorIterator<AForestElementResource> It(W);It;++It)
  {
   auto* Site=*It;
   if(Site->ValueDay!=R.Day || !Site->bZoneAvailable || Site->bCollected || Site->Element!=Need.Element ||
      Site->PipValue!=Need.Pip || !Site->Mesh || !Site->Mesh->GetStaticMesh() || Site->IsHidden())continue;
   for(int32 N=0;N<8;++N)
   {
    if(!Place(Site->RestLocation,100.,Site->bWaterShell?15.:98.,N) ||
       !Regions->CanHarvestResource(P,Site->bWaterShell,Site))continue;
    R.Target=Site;R.PlacedAt=Now;
    R.Move(EPhase::Reach,TEXT("approach ")+Site->ResourceId,false,.34);
    return true;
   }
  }
  return Fail(FString::Printf(TEXT("no reachable real item for c%d e%d p%d"),R.Ids[Need.For],int32(Need.Element),Need.Pip));
 }
 case EPhase::Reach:
 {
  auto* Site=R.Target.Get();auto* View=P->FindComponentByClass<UForestIsometricPlayer>();
  if(!Site || !View)return Fail(TEXT("no gathering component or site"));
  auto* Viewport=W->GetGameViewport()->Viewport;
  if(Viewport && Viewport->HasFocus() && View->bSwimming==Site->bWaterShell && View->BeginGather(Site))
  {
   bool& Seen=Site->bWaterShell?R.SeenWater:R.SeenLand;
   R.Move(EPhase::Pickup,Site->bWaterShell?TEXT("swim_highlight"):TEXT("land_highlight"),!Seen,.02);
   Seen=true;
  }
  else if(Now-R.PlacedAt>1.6)
  {
   // Still require the real resource, reach, sight and bag. Mark any action
   // coverage gap explicitly, so a focus loss cannot count as an animation.
   if(!Regions->CollectResource(P,Site->bWaterShell,Site))return Fail(TEXT("no reachable source after approach"));
   R.Move(EPhase::Pickup,TEXT("direct_collection_without_action"));
  }
  return true;
 }
 case EPhase::Pickup:
 {
  auto* Site=R.Target.Get();auto* View=P->FindComponentByClass<UForestIsometricPlayer>();
  if(!Site || !View)return Fail(TEXT("lost original pickup target"));
  if(View->bGathering)return true;
  if(!Site->bCollected || !Site->IsHidden() || Regions->CanHarvestResource(P,Site->bWaterShell,Site))
    return Fail(TEXT("collect or repeat protection"));
  const bool Action=R.Last!=TEXT("direct_collection_without_action");
  if(Action)
  {
   if(Site->bWaterShell){if(!View->bSwimming)return Fail(TEXT("stood up while gathering a shell"));++R.Water;}
   else ++R.Land;
  }
  ++R.Actual;
  const auto Need=R.Needs[R.Index];const auto& Before=R.Before;
  FString Key;
  const auto After=A->ReadBag();
  for(const auto& Pair:After)if(Pair.Value>Before.FindRef(Pair.Key))
  {
   if(!Key.IsEmpty() || Pair.Value!=Before.FindRef(Pair.Key)+1)return Fail(TEXT("ambiguous bag addition"));
   Key=Pair.Key;
  }
  FForestMagicItem Item;
  if(Key.IsEmpty() || !H->FindItem(Key,Item) || Item.HarvestDay!=R.Day || Item.PipValue!=Need.Pip ||
     Item.Element!=Need.Element || H->ReadBag().FindRef(Key)!=After.FindRef(Key))return Fail(TEXT("backpack and ledger mismatch"));
  R.Keys[Need.For].Add(TEXT("pip:")+Key);
  const bool First=R.Index==0;
  ++R.Index;
  R.Move(R.Index==R.Needs.Num()?EPhase::Bag:EPhase::Gather,
     FString::Printf(TEXT("%s_c%d_e%d_p%d"),TEXT("collected"),R.Ids[Need.For],int32(Need.Element),Need.Pip),First,.45);
  break;
 }
 case EPhase::Bag:
  H->DismissNotice();H->ToggleInventory();
  if(!H->IsInventoryOpen())return Fail(TEXT("inventory widget"));
  R.Environment(W,TEXT("after_harvest"));
  R.Move(EPhase::Home,TEXT("backpack"),true,.6);break;
 case EPhase::Home:
 {
  H->ToggleInventory();if(H->IsInventoryOpen())return Fail(TEXT("inventory remained open"));
  // Clear the initial spawn latch so an unsuccessful return cannot look successful.
  A->bCabinSpawnReady=false;A->StartInCabin();
  if(!A->IsCabinSpawnReady() || A->GetCabinPresence()!=1)return Fail(TEXT("cabin return"));
  // Advance the real day clock's departure time in this isolated world only.
  auto& Clock=Cycle->Clock;
  Clock.Update(R.Day,1,Now);Clock.Departure=Now-ForestDay::Moonlight-2.;Clock.Update(R.Day,0,Now);
  if(!A->CanStartBrewing())return Fail(TEXT("night or commission gate"));
  R.Move(EPhase::Bench,TEXT("accelerated_night"),false,1.);break;
 }
 case EPhase::Bench:
 {
  if(A->OtherMenuOpen()){R.Next=Now+.4;return true;}
  A->OpenWorkbench();
  if(!A->IsWorkbenchOpen())return Fail(TEXT("real workbench not in viewport"));
  R.Index=0;R.Move(EPhase::Choose,TEXT("workbench"),true,.8);break;
 }
 case EPhase::Choose:
 {
  if(!A->IsWorkbenchOpen() || A->PendingResult())return Fail(TEXT("workbench continuity"));
  if(R.Day==1 && R.Index==0){A->Workbench->Coach.Begin();A->Workbench->Refresh();}
  const int32 Id=R.Ids[R.Index];A->ChooseCommission(Id);
  FAlchemyCommissionDefinition C;
  if(!A->CurrentCommission(C) || C.OrderIndex!=Id || !A->Sequence.IsEmpty())return Fail(TEXT("selected commission"));
  R.Before=A->ReadBag();R.Held=A->GetTodayMajors().Num();R.MajorId.Reset();
  const auto Available=A->Choices();
  TArray<FForestBrewChoice> Draft;
  for(const auto& Key:R.Keys[R.Index])
  {
   const auto* Choice=Available.FindByPredicate([&](const auto& Entry){return Entry.Key==Key;});
   if(!Choice)return Fail(TEXT("collected item missing from choices"));
   Draft.Add(*Choice);
  }
  // Pick a real drawn major only after evaluating candidate placements. Never
  // rewrite cards, a score, or a receipt. Prefer an unchanged target.
  if(!R.HasMajor && Draft.Num()<C.SlotCount && (R.Day==3 || Id==7 || Id==5))
  {
   int32 Best=4,At=INDEX_NONE;FForestBrewChoice Fortune;
   for(const auto& Choice:Available)if(Choice.Key.StartsWith(TEXT("major:")))
   {
    for(int32 I=0;I<=Draft.Num();++I)
    {
     TArray<FAlchemyCardSequenceItem> Cards;
     for(const auto& Pip:Draft)Cards.Add(Pip.Card);
     Cards.Insert(Choice.Card,I);
     FAlchemyEvaluationResult Eval;int32 Grade=0;
     if(G->EvaluateAlchemySequence(Id,Cards,Eval) && ForestOutcome::Rate(Eval,Grade) && Grade<Best)
     {Best=Grade;At=I;Fortune=Choice;}
    }
   }
   if(At!=INDEX_NONE && (Best==0 || (R.Index==2 && R.Day==3)))
   {Draft.Insert(Fortune,At);R.MajorId=Fortune.Key.Mid(6);}
  }
  for(const auto& Choice:Draft)A->AddChoice(Choice);
  FAlchemyEvaluationResult Eval;int32 Grade=0;
  if(A->Sequence.Num()!=Draft.Num() || Draft.IsEmpty() || !A->Evaluate(Eval) ||
     !ForestOutcome::Rate(Eval,Grade) || Grade>=4)return Fail(TEXT("recipe evaluation or disconnected line"));
  R.Move(EPhase::Confirm,FString::Printf(TEXT("recipe_c%d_grade%d"),Id,Grade),true,.45);break;
 }
 case EPhase::Confirm:
 {
  A->ConfirmBrew();
  if(!A->bConfirming || A->PendingResult() || A->GetTodayMajors().Num()!=R.Held ||
     !A->ReadBag().OrderIndependentCompareEqual(R.Before))return Fail(TEXT("first seal must not consume anything"));
  R.Move(EPhase::Seal,FString::Printf(TEXT("confirm_c%d"),R.Ids[R.Index]),R.Index==0);break;
 }
 case EPhase::Seal:
 {
  A->ConfirmBrew();
  const auto* Result=A->PendingResult();
  if(!Result || Result->Day!=R.Day || Result->CommissionId!=R.Ids[R.Index] || !Result->Result.bValid ||
     Result->WorldOutcome.bDisconnected || !A->Sequence.IsEmpty() || A->bConfirming ||
     A->Save->Brews.Num()!=R.Done+1)return Fail(TEXT("second seal did not publish exactly one valid receipt"));
  for(const auto& Key:R.Keys[R.Index])
  {
   const FString BagKey=Key.Mid(4);
   int32* Count=R.Before.Find(BagKey);
   if(!Count || *Count<=0)return Fail(TEXT("missing original charge"));
   if(--(*Count)==0)R.Before.Remove(BagKey);
  }
  const auto Held=A->GetTodayMajors();
  if(!A->ReadBag().OrderIndependentCompareEqual(R.Before) || !H->ReadBag().OrderIndependentCompareEqual(R.Before) ||
     Held.Num()!=R.Held-(R.MajorId.IsEmpty()?0:1) || A->GetTodayDrawCount()!=3 ||
     Held.ContainsByPredicate([&](const auto& Card){return Card.InstanceId==R.MajorId;}))
   return Fail(TEXT("incorrect inventory or daily card charge"));
  if(!R.MajorId.IsEmpty()){R.HasMajor=true;++R.Majors;}
  R.Turned=0;R.Move(EPhase::Settle,FString::Printf(TEXT("receipt_c%d"),R.Ids[R.Index]),true,.8);break;
 }
 case EPhase::Settle:
 {
  const auto* Result=A->PendingResult();
  if(!Result || A->bNarrativePending || !Result->bNarrativeFallback ||
     Result->NarrativeFor(ForestLanguage::IsEnglish()).IsEmpty())return Fail(TEXT("offline receipt fallback"));
  const bool Last=R.Index==2,Final=Last && R.Day==3;
  if(A->IsDayResolved(R.Day)!=Last)return Fail(TEXT("day completion gate"));
  const FString Receipt=Result->ReceiptId;
  if(Last)
  {
   auto Book=A->Workbench->DawnJournal;
   if(!Book || !Book->GetVisibility().IsVisible() || Book->Records.Num()!=3 ||
      Book->Index!=R.Turned || Book->Records[Book->Index].CommissionId!=R.Ids[R.Turned])
     return Fail(TEXT("dawn book page mismatch"));
   if(R.Turned<2)
   {
    if(!Book->HandleKey(FKeyEvent(EKeys::Right,FModifierKeysState(),0,false,0,0)))return Fail(TEXT("page key rejected"));
    if(Book->Index==R.Turned){R.Next=Now+.12;return true;}
    ++R.Turned;
    R.Move(EPhase::Settle,FString::Printf(TEXT("journal_c%d"),R.Ids[R.Turned]),true,.45);
    break;
   }
   Book->Move(1);
  }
  else A->FinishResult();
  const auto* Restored=Cast<UForestAlchemySave>(Storage->Restore(TEXT("ForestDailyArcana"),0));
  const int32 After=R.Day+(Last && !Final?1:0);
  if(!Restored || Restored->Brews.Num()!=R.Done+1 || Restored->Brews.Last().ReceiptId!=Receipt ||
     Restored->Day!=After || !Restored->PendingResultId.IsEmpty() || Restored->PendingAdvanceFromDay ||
     A->GetDay()!=After || A->IsCampaignCompleted()!=Final || A->PendingResult() ||
     !A->ReadBag().OrderIndependentCompareEqual(R.Before))return Fail(TEXT("settlement, readback or calendar"));
  ++R.Done;++R.Index;
  R.Log(TEXT("settled_once"));
  if(Last && !R.HasMajor)R.Log(TEXT("no_safe_major_combination_today"));
  if(Last && !Final && (!Restored->ClaimedBottles.IsEmpty() || !Restored->Majors.IsEmpty()))
    return Fail(TEXT("stale daily resources in RAM save"));
  R.Day=After;
  R.Move(Final?EPhase::End:Last?EPhase::Day:EPhase::Choose,
    Final?TEXT("ending"):Last?TEXT("next_day"):TEXT("next_request"),Final || !Last,.85);break;
 }
 case EPhase::End:
 {
  const auto Ending=ForestEnding::Calculate(A->GetBrewRecords(),A->GetDay());
  if(R.Done!=9 || R.Actual!=20 || R.Supplied!=0 || R.Majors<1 || !A->IsWorkbenchOpen() || !A->IsCampaignCompleted() ||
     Ending.LastDay!=3 || Ending.Early || Ending.Terminated || Ending.Completed+Ending.Deviated!=9 ||
     !A->RequiredCommissions(4).IsEmpty() || A->IsEpiloguePending() || !A->CompletedEpilogues(false).IsEmpty() ||
     !A->CompletedEpilogues(true).IsEmpty() || IFileManager::Get().DirectoryExists(*(FPaths::ProjectSavedDir()/TEXT("SaveGames"))))
    return Fail(TEXT("final ending, inventory coverage or save isolation"));
  R.Log(TEXT("three_days_nine_receipts_no_fourth_day"));R.End(FString());break;
 }
 default:return Fail(TEXT("unexpected stage"));
 }
 return true;
}
#undef FOREST_LIVE_HAS_ZONES
#endif

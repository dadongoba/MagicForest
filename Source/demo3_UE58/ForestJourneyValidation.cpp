#include "ForestJourneyValidation.h"

#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "ForestAlchemy.h"
#include "ForestEnding.h"
#include "ForestLanguage.h"
#include "HttpModule.h"
#include "HttpManager.h"
#include "HAL/PlatformProcess.h"
#include "ForestEndingArchive.h"
#include "ForestNarrativePrompt.h"
#include "ForestWorldZones.h"
#include "AlchemyGameplaySubsystem.h"
#include "DailyMushroomSubsystem.h"
#include "DialogueAIServiceSubsystem.h"
#include "DialogueSessionStorage.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "UObject/Package.h"
#if PLATFORM_MAC
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace ForestJourneyFixture
{
 const TCHAR* Slot=TEXT("ForestCompletedEndingGallery_v1");
 // Only the explicit Mac fixture may create an archive. Require a new private
 // directory, reject symlinks at each level and claim SaveGames exclusively.
 bool ClaimEmptyGallery()
 {
#if PLATFORM_MAC
  FString Base;
  if(!FParse::Value(FCommandLine::Get(),TEXT("-UserDir="),Base))return false;
  FPaths::NormalizeDirectoryName(Base);
  const FString Prefix=TEXT("/private/tmp/ForestJourneyArchive-");
  FGuid Nonce;
  if(!Base.StartsWith(Prefix,ESearchCase::CaseSensitive) || Base.Len()!=Prefix.Len()+32 ||
     !FGuid::ParseExact(Base.Mid(Prefix.Len()),EGuidFormats::Digits,Nonce))return false;
  const FString Saved=Base/TEXT("Saved");
  if(!FPaths::ProjectUserDir().Equals(Base+TEXT("/"),ESearchCase::CaseSensitive) ||
     !FPaths::ProjectSavedDir().Equals(Saved+TEXT("/"),ESearchCase::CaseSensitive))return false;
  struct stat Info;
  if(::lstat(TCHAR_TO_UTF8(*Base),&Info)!=0 || !S_ISDIR(Info.st_mode) ||
     Info.st_uid!=::geteuid() || (Info.st_mode & 0077)!=0)return false;
  if(::lstat(TCHAR_TO_UTF8(*Saved),&Info)!=0)
  {
   if(::mkdir(TCHAR_TO_UTF8(*Saved),0700)!=0)return false;
  }
  else if(!S_ISDIR(Info.st_mode) || Info.st_uid!=::geteuid())return false;
  const FString Folder=Saved/TEXT("SaveGames");
  if(::mkdir(TCHAR_TO_UTF8(*Folder),0700)!=0)return false;
  return !UGameplayStatics::DoesSaveGameExist(Slot,0);
#else
  return false;
#endif
 }
}
#endif

FString UForestJourneyValidation::RunChecks()
{
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
 if(!GEngine || !IsRunningCommandlet() || !IsInGameThread())
  return TEXT("{\"passed\":false,\"reason\":\"Run in an editor Python commandlet on the game thread.\"}");

 const bool TestArchive=FParse::Param(FCommandLine::Get(),TEXT("ForestJourneyArchive"));
 FString ProbeLocale;
 const bool Probe=FParse::Value(FCommandLine::Get(),TEXT("-ForestEpilogueProbe="),ProbeLocale);
 if(Probe && (TestArchive || (ProbeLocale!=TEXT("en") && ProbeLocale!=TEXT("zh-Hans")) ||
    FPlatformMisc::GetEnvironmentVariable(TEXT("FOREST_EPILOGUE_TEST_KEY")).IsEmpty()))
  return TEXT("{\"passed\":false,\"reason\":\"Live probe requires a test key, explicit locale and no archive fixture.\"}");
 auto Language=ForestLanguage::ScopedTestLanguage(ProbeLocale);
 TArray<TSharedPtr<FJsonValue>> ProbeStages,ProbeStories;
 if((Probe || TestArchive) && !ForestJourneyFixture::ClaimEmptyGallery())
  return TEXT("{\"passed\":false,\"reason\":\"Archive test requires a new private Mac -UserDir and an absent SaveGames directory.\"}");
 const TArray<FString> Chinese={TEXT("林间重新有了小路。"),TEXT("娜塔点亮了炉火。"),TEXT("信使回到了渡口。"),TEXT("小说家翻开了新的一页。")};
 const TArray<FString> English={TEXT("The path opened again."),TEXT("Natta lit the forge."),TEXT("Fawnia returned to the ferry."),TEXT("Morganna turned the page.")};
 FString ArchivedRun;
 FDateTime ArchivedTime;
 TArray<TSharedPtr<FJsonValue>> Checks;
 auto Check=[&](const FString& Name,bool OK)
 {
  auto Row=MakeShared<FJsonObject>();
  Row->SetStringField(TEXT("check"),Name);
  Row->SetBoolField(TEXT("passed"),OK);
  Checks.Add(MakeShared<FJsonValueObject>(Row));
  return OK;
 };

 // Each scenario has its own package, world context, subsystem collections and RAM slots.
 // The zone subsystem requires the substring DemoMap in GetMapName(). Create a new
 // uniquely named package for it. No LoadMap, OpenLevel, actor tick or BeginPlay.
 auto Journey=[&](const FString& Path,int32 LastDay,int32 Count,int32 Lost)->bool
 {
  const FString Name=TEXT("ForestJourneyDemoMap_")+FGuid::NewGuid().ToString(EGuidFormats::Digits);
  auto* Package=CreatePackage(*(TEXT("/Temp/")+Name));
  Package->SetFlags(RF_Transient);
  auto* GI=NewObject<UGameInstance>(GEngine);
  GI->InitializeStandalone(FName(*Name),Package);
  auto* W=GI->GetWorld();
  ON_SCOPE_EXIT
  {
   GI->Shutdown();
   if(W){GEngine->DestroyWorldContext(W);W->DestroyWorld(false);}
  };
  if(!Check(Path+TEXT(" isolated empty world"),W && W->GetOutermost()==Package && !W->HasBegunPlay()))return false;
  W->SetShouldTick(false);
  auto* AI=GI->GetSubsystem<UDialogueAIServiceSubsystem>();
  auto* Daily=GI->GetSubsystem<UDailyMushroomSubsystem>();
  auto* Store=GI->GetSubsystem<UDialogueSessionStorage>();
  auto* Gameplay=GI->GetSubsystem<UAlchemyGameplaySubsystem>();
  auto* Archive=GI->GetSubsystem<UForestEndingArchive>();
  auto* A=W->GetSubsystem<UForestAlchemy>();
  auto* Zones=W->GetSubsystem<UForestWorldZones>();
  if(!Check(Path+TEXT(" native subsystem initialization"),AI && Daily && Store && Gameplay && Archive && A && Zones))return false;
  AI->SetGatewayConfig(FString(),FString(),FString());
  if(!Check(Path+TEXT(" offline and day one"),!AI->HasApiKey() && A->GetDay()==1 && !A->IsCampaignCompleted() &&
      !Store->Contains(TEXT("ForestDailyArcana"),0) && Gameplay->GetCommissions().Num()==9))return false;
  if(Path==TEXT("reload"))
  {
   const auto& Entries=Archive->Entries();
   return Check(TEXT("fresh game instance loads the bilingual gallery, with no active journey progress"),
      Entries.Num()==1 && Entries[0].RunId==ArchivedRun && Entries[0].CompletedUtc==ArchivedTime &&
      Entries[0].FinalDay==3 && Entries[0].Chinese==Chinese && Entries[0].English==English &&
      Store->RunId()!=ArchivedRun);
  }

  const bool Live=Probe && Path==TEXT("complete");
  double Start=0;
  ON_SCOPE_EXIT { if(Live){AI->CancelAllRequests();AI->SetGatewayConfig(FString(),FString(),FString());} };
  for(const TCHAR* Tag:{TEXT("Forest.Region.Fire"),TEXT("Forest.Region.Wind"),TEXT("Forest.Region.Water")})
  {
   auto* Anchor=W->SpawnActor<AActor>();
   if(!Check(Path+TEXT(" temporary region anchor ")+Tag,Anchor!=nullptr))return false;
   Anchor->Tags.Add(FName(Tag));
  }
  if(!Check(Path+TEXT(" production zone layout"),Zones->ReloadLayout() && Zones->GetZones().Num()==10))return false;

  // Supply the data normally installed by Setup without creating a player or a viewport.
  A->Save=NewObject<UForestAlchemySave>(A);
  Daily->DayCompletionGate.BindWeakLambda(A,[A](int32 Day){
   return A->Save && A->Save->PendingAdvanceFromDay==Day && A->IsDayResolved(Day);
  });
  if(!Check(Path+TEXT(" initial RAM save"),A->SyncDay() && A->Save->Day==1))return false;
  int32 Delivered=0;
  for(int32 Day=1;Day<=LastDay;++Day)
  {
   const FString Label=Path+FString::Printf(TEXT(" day %d"),Day);
   const auto Required=A->RequiredCommissions(Day);
   const int32 Expected=Path==TEXT("partial")?4-Day:3;
   if(!Check(Label+TEXT(" active lines and premature advance rejected"),A->GetDay()==Day &&
       Required.Num()==Expected && !A->IsDayResolved(Day) && !Daily->ConfirmSynthesisForDay(Day)))return false;

   // Stand in for completed NPC conversations. Selection, numeric evaluation,
   // world outcomes, fallback stories, storage and day confirmation are native.
   A->Save->AcceptedCommissions.Append(Required);
   if(!Check(Label+TEXT(" accepted commission list"),A->Persist() && A->Commissions().Num()==Expected))return false;
   for(int32 Index=0;Index<Required.Num();++Index)
   {
    const int32 Id=Required[Index];
    const FString Step=Label+FString::Printf(TEXT(" commission %d"),Id);
    A->ChooseCommission(Id);
    FAlchemyCommissionDefinition C;
    if(!Check(Step+TEXT(" selection"),A->CurrentCommission(C) && C.OrderIndex==Id && C.SlotCount==Day+3))return false;
    const bool Disconnect=(Path==TEXT("partial") && (Id==4 || Id==2)) ||
                          (Path.StartsWith(TEXT("early")) && Day==LastDay);
    const bool Underdose=Path==TEXT("partial") && Id==1;
    const bool Mixed=Probe && Path==TEXT("complete");
    auto AddPip=[&](EAlchemyElement E,int32 Pip)
    {
     if(Pip<=0)return;
     if(Mixed)
     {
      // Replay the live journey's under- and oversupply without touching player inventory.
      const double Ratio=(Id==1 || Id==2)?.5:Id==4?.60:Id==8?4./3.:1.;
      Pip=FMath::Max(1,int32(FMath::RoundToInt(Pip*Ratio)));
     }
     FForestBrewChoice Choice;
     Choice.Card.Type=EAlchemyCardType::Pip;
     Choice.Card.CardId=FName(*FString::Printf(TEXT("Temporary_%d_%d"),Id,A->Sequence.Num()));
     Choice.Card.Element=E;Choice.Card.PipValue=Pip;
     A->Sequence.Add(Choice);
    };
    if(Disconnect)
    {
     // Three valid high-value pips exceed the existing 24-point limit.
     for(int I=0;I<3;++I)AddPip(EAlchemyElement::Fire,9);
    }
    else
    {
     AddPip(EAlchemyElement::Fire,Underdose?1:C.Target.Fire);
     AddPip(EAlchemyElement::Wind,C.Target.Wind);
     AddPip(EAlchemyElement::Water,C.Target.Water);
    }
    FForestBrewRecord R;
    R.Day=Day;R.CommissionId=Id;R.Customer=C.Customer;R.ReceiptId=FGuid::NewGuid().ToString();
    for(const auto& Choice:A->Sequence)R.Sequence.Add(Choice.Card);
    if(!Check(Step+TEXT(" evaluate recipe"),!A->Sequence.IsEmpty() && A->Sequence.Num()<=C.SlotCount &&
        A->Evaluate(R.Result) && R.Result.bValid))return false;
    const int32 ExpectedGrade=Mixed?((Id==1 || Id==2 || Id==4)?3:Id==8?2:0):(Disconnect?4:Underdose?3:0);
    if(!Check(Step+TEXT(" score and world outcome"),
        ForestOutcome::Build(Id,R.Result,A->PreviousRegionState(C.CharacterId,Day),R.WorldOutcome) &&
        R.WorldOutcome.bDisconnected==Disconnect && R.WorldOutcome.Grade==ExpectedGrade))return false;
    R.ConsequencePrompt=ForestNarrativePrompt::Build(Gameplay,R,TEXT("{}"),A->OutcomeMemory(C.CharacterId));
    if(!Check(Step+TEXT(" native consequence prompt, network disabled"),!R.ConsequencePrompt.IsEmpty() && !AI->HasApiKey()))return false;

    // Only the inventory/UI portion of ConfirmBrew is bypassed. Publish the receipt
    // in the same order as ConfirmBrew, and drive the live continuation methods.
    A->Save->Brews.Add(R);A->Save->PendingResultId=R.ReceiptId;
    if(!Check(Step+TEXT(" publish receipt"),A->Persist() && A->PendingResult()!=nullptr))return false;
    A->Sequence.Reset();A->GenerateConsequence();
    const auto* Pending=A->PendingResult();
    const bool bEnglish=ForestLanguage::IsEnglish();
    if(!Check(Step+TEXT(" automatic local fallback"),Pending && !A->bNarrativePending &&
        Pending->bNarrativeFallback && !Pending->NarrativeFor(bEnglish).IsEmpty() &&
        (!Disconnect || !Pending->NoticeFor(bEnglish).IsEmpty())))return false;
    const bool Last=Index+1==Required.Num();
    if(!Check(Step+TEXT(" whole-day gate"),A->IsDayResolved(Day)==Last && A->RequiredCommissions(Day)==Required))return false;
    const bool Warm=Day==3 && Last;
    if(!Check(Step+TEXT(" only final settled journal can prepare"),A->CanPrepareEpilogue()==Warm))return false;
    if(Warm && Live)
    {
     AI->SetGatewayConfig(TEXT("https://api.deepseek.com/v1"),FPlatformMisc::GetEnvironmentVariable(TEXT("FOREST_EPILOGUE_TEST_KEY")),TEXT("deepseek-flash"));
     Start=FPlatformTime::Seconds();
     A->PollEpilogues();A->PollEpilogues();
     if(!Check(TEXT("three in flight before leaving journal, no premature archive"),
        A->EpilogueRequests.Num()==3 && !A->IsCampaignCompleted() && A->PendingResult() && !Archive->Capture(A,true)))return false;
    }
    A->FinishResult();++Delivered;
    const bool Final=Last && Day==LastDay;
    const int32 After=Last && !Final?Day+1:Day;
    auto* Restored=Cast<UForestAlchemySave>(Store->Restore(TEXT("ForestDailyArcana"),0));
    if(!Check(Step+TEXT(" settle and deserialize"),!A->PendingResult() && A->GetDay()==After &&
        A->IsCampaignCompleted()==Final && Restored && Restored->Day==After &&
        Restored->Brews.Num()==Delivered && Restored->PendingResultId.IsEmpty() &&
        Restored->PendingAdvanceFromDay==0 && Restored->Brews.Last().ReceiptId==R.ReceiptId))return false;
    if(Last && !Check(Step+TEXT(" stale receipt cannot rewind"),Daily->ConfirmSynthesisForDay(Day,true) &&
       A->GetDay()==After && A->IsCampaignCompleted()==Final))return false;
   }
   if(Day<LastDay)
   {
    for(const FString& Region:{FString(TEXT("fire")),FString(TEXT("wind")),FString(TEXT("water"))})
    {
     const FForestBrewRecord* Latest=nullptr;
     for(const auto& Receipt:A->Save->Brews)if(Receipt.WorldOutcome.Region==FName(*Region))Latest=&Receipt;
     if(!Check(Label+TEXT(" latest regional result ")+Region,Latest!=nullptr))return false;
     for(const TCHAR* Suffix:{TEXT("_gather_a"),TEXT("_gather_b")})
     {
      const auto State=Zones->GetZoneState(FName(*(Region+Suffix)),Day+1);
      if(!Check(Label+TEXT(" next-day region ")+Region+Suffix,State.SourceReceiptId==Latest->ReceiptId &&
         (State.NpcStateId==TEXT("disconnected"))==Latest->WorldOutcome.bDisconnected))return false;
     }
    }
   }
  }
  const auto Ending=ForestEnding::Calculate(A->GetBrewRecords(),A->GetDay());
  if(!Check(Path+TEXT(" final day, ending and no fourth day"),Delivered==Count && Ending.LastDay==LastDay &&
      Ending.Early==(LastDay<3) && Ending.Terminated==Lost && Ending.Completed+Ending.Deviated==Count &&
      A->IsCampaignCompleted() && A->RequiredCommissions(4).IsEmpty() && !Daily->ConfirmSynthesisForDay(4)))return false;
  if(Live)
  {
   double Last[4]={-1,-1,-1,-1};
   bool Ready[4]={};
   while(A->IsEpiloguePending())
   {
    A->PollEpilogues();
    for(const auto& Active:A->EpilogueRequests)
    {
     const auto* C=Active.Get();
     const int32 I=C->EpilogueIndex;
     if(Last[I]==C->EpilogueStarted)continue;
     Last[I]=C->EpilogueStarted;
     const TCHAR* Stage=C->bEpiloguePlanning?TEXT("plan"):C->bEpiloguePlanReview?TEXT("plan_review"):
      C->EpilogueEditBegin!=INDEX_NONE?TEXT("length_edit"):C->bEpilogueFactAudit?TEXT("audit"):
      C->bEpilogueReview?TEXT("review"):TEXT("draft");
     if(I==3 && !Check(TEXT("forest follows all three reviewed chapters"),Ready[0] && Ready[1] && Ready[2]))return false;
     auto Event=MakeShared<FJsonObject>();
     Event->SetStringField(TEXT("stage"),Stage);
     Event->SetNumberField(TEXT("chapter"),I);
     Event->SetNumberField(TEXT("seconds"),Last[I]-Start);
     ProbeStages.Add(MakeShared<FJsonValueObject>(Event));
     UE_LOG(LogTemp,Display,TEXT("ForestEpilogueProbe %d %s %.2fs"),I,Stage,Last[I]-Start);
    }
    if(FPlatformTime::Seconds()-Start>480)return Check(TEXT("epilogue request deadline"),false);
    FHttpModule::Get().GetHttpManager().Tick(.02f);
    for(int32 I=0;I<4;++I)
    {
     if(Ready[I] || A->EpilogueText((I+1)%4).IsEmpty())continue;
     Ready[I]=true;
     auto Event=MakeShared<FJsonObject>();
     Event->SetStringField(TEXT("stage"),TEXT("ready"));
     Event->SetNumberField(TEXT("chapter"),I);
     Event->SetNumberField(TEXT("seconds"),FPlatformTime::Seconds()-Start);
     ProbeStages.Add(MakeShared<FJsonValueObject>(Event));
     UE_LOG(LogTemp,Display,TEXT("ForestEpilogueProbe %d ready %.2fs"),I,FPlatformTime::Seconds()-Start);
    }
    FPlatformProcess::Sleep(.02f);
   }
   const bool EnglishProbe=ProbeLocale==TEXT("en");
   auto* Restored=Cast<UForestAlchemySave>(Store->Restore(TEXT("ForestDailyArcana"),0));
   if(!Check(TEXT("four reviewed epilogues round trip in RAM"),Restored &&
      A->CompletedEpilogues(EnglishProbe).Num()==4 && Restored->EpiloguesFor(EnglishProbe)==A->Save->EpiloguesFor(EnglishProbe) &&
      Restored->EpiloguesFor(!EnglishProbe).IsEmpty()))return false;
   for(const auto& Story:Restored->EpiloguesFor(EnglishProbe))ProbeStories.Add(MakeShared<FJsonValueString>(Story));
   return true;
  }
  A->StartEpilogue();
  // With no chapters and no key the real archive refuses to save, including manual retries.
  if(!Check(Path+TEXT(" offline epilogue is retryable, incomplete ending cannot be archived"),
     !A->IsEpiloguePending() && !A->Status.IsEmpty() && A->CompletedEpilogues(false).IsEmpty() &&
     A->CompletedEpilogues(true).IsEmpty() && !Archive->Capture(A,true)))return false;
  if(!TestArchive || Path!=TEXT("complete"))return true;

  // No earlier scenario may publish a snapshot. These short samples stand in
  // for already-reviewed output, entered in the generator's person-first order.
  const FString Slot=ForestJourneyFixture::Slot;
  const FString File=FPaths::ProjectSavedDir()/TEXT("SaveGames")/(Slot+TEXT(".sav"));
  if(!Check(TEXT("gallery is empty before writing"),Archive->Entries().IsEmpty() &&
      !UGameplayStatics::DoesSaveGameExist(Slot,0) && !FPaths::FileExists(File)))return false;
  A->Save->Epilogues={Chinese[1],Chinese[2],Chinese[3]};
  if(!Check(TEXT("three finished chapters remain in RAM"),A->Persist() &&
      !Archive->Capture(A,true) && !FPaths::FileExists(File)))return false;
  A->Save->Epilogues.Add(Chinese[0]);
  if(!Check(TEXT("four finished chapters persisted in RAM"),A->Persist()))return false;
  ArchivedRun=Store->RunId();
  A->RefreshUI(); // Normal automatic capture after the last chapter was saved.
  auto* First=Cast<UForestEndingGallerySave>(UGameplayStatics::LoadGameFromSlot(Slot,0));
  if(!Check(TEXT("automatic archive writes one forest-first Chinese snapshot"),FPaths::FileExists(File) &&
     First && First->Endings.Num()==1 && First->Endings[0].RunId==ArchivedRun &&
     First->Endings[0].FinalDay==3 && First->Endings[0].Chinese==Chinese &&
     First->Endings[0].English.IsEmpty()))return false;
  ArchivedTime=First->Endings[0].CompletedUtc;
  A->Save->Epilogues[0]=TEXT("此改动不能覆盖已收藏的原文。");
  A->Save->EnglishEpilogues={English[1],English[2],English[3],English[0]};
  if(!Check(TEXT("manual capture supplements missing language and tolerates duplicate saves"),
      A->Persist() && Archive->Capture(A,true) && Archive->Capture(A,true)))return false;
  auto* Both=Cast<UForestEndingGallerySave>(UGameplayStatics::LoadGameFromSlot(Slot,0));
  return Check(TEXT("disk reread keeps original text, completion time and identity"),
      Both && Both->Endings.Num()==1 && Both->Endings[0].RunId==ArchivedRun &&
      Both->Endings[0].CompletedUtc==ArchivedTime && Both->Endings[0].FinalDay==3 &&
      Both->Endings[0].Chinese==Chinese && Both->Endings[0].English==English);
 };

 bool Passed=Journey(TEXT("partial"),3,6,2);
 Passed=Journey(TEXT("early-two"),2,6,3) && Passed;
 Passed=Journey(TEXT("early-one"),1,3,3) && Passed;
 Passed=Journey(TEXT("complete"),3,9,0) && Passed;
 if(TestArchive && Passed)Passed=Journey(TEXT("reload"),0,0,0);
 auto Root=MakeShared<FJsonObject>();
 Root->SetBoolField(TEXT("passed"),Passed);Root->SetArrayField(TEXT("checks"),Checks);
 Root->SetBoolField(TEXT("isolated_archive_requested"),TestArchive);
 Root->SetStringField(TEXT("scope"),TEXT("Transient worlds, synthetic accepted tasks and pips. Native evaluation, consequence fallback, RAM save, world transition, ending. No live provider, UI or inventory."));
 if(Probe)
 {
  Root->SetStringField(TEXT("scope"),TEXT("Native three-day fixture with synthetic pips and offline daily narratives. Live DeepSeek epilogue only, no gameplay or player saves."));
  Root->SetStringField(TEXT("locale"),ProbeLocale);
  Root->SetArrayField(TEXT("stages"),ProbeStages);
  Root->SetArrayField(TEXT("chapters"),ProbeStories);
 }
 if(TestArchive)Root->SetStringField(TEXT("archive_scope"),TEXT("Short bilingual chapter fixtures. Isolated Mac archive, duplicate save, disk reread and fresh game instance."));
 FString Result;
 FJsonSerializer::Serialize(Root,TJsonWriterFactory<>::Create(&Result));
 return Result;
#else
 return TEXT("{\"passed\":false,\"reason\":\"Requires development editor.\"}");
#endif
}

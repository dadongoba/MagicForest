#pragma once
#include "CoreMinimal.h"
#include "ForestLanguage.h"
#include "Subsystems/WorldSubsystem.h"
#include "GameFramework/SaveGame.h"
#include "Blueprint/UserWidget.h"
#include "AlchemyGameplayTypes.h"
#include "ForestWorldOutcome.h"
#include "ForestBrewCoach.h"
#include "ForestOpeningPolicy.h"
#include "ForestAlchemy.generated.h"
class UInputComponent;class APlayerController;class UStaticMeshComponent;class UForestAlchemy;class UForestMajorDrawWidget;
struct FForestMagicItem;
class SForestBrewGraph;
class SForestDawnJournal;
class STextBlock;class SVerticalBox;class SBox;class SBorder;

/** Future restrictions are data, not an LLM decision. Empty allowlists accept any major and any of the seven bound workbench bottles. */
UCLASS(Config=ForestAlchemy,DefaultConfig)
class DEMO3_UE58_API UForestAlchemyRules : public UObject
{
 GENERATED_BODY()
public:
 UPROPERTY(Config,EditAnywhere,Category="Daily draw") int32 MaxDailyDraws=3;
 UPROPERTY(Config,EditAnywhere,Category="Daily draw") TArray<FName> AllowedMajorIds;
 UPROPERTY(Config,EditAnywhere,Category="Daily draw") TArray<FName> RequiredBottleTags;
 UPROPERTY(Config,EditAnywhere,Category="Daily draw") float InteractionDistance=280;
};
USTRUCT(BlueprintType)
struct FForestDailyMajor
{
 GENERATED_BODY()
 UPROPERTY(BlueprintReadOnly) FString InstanceId;
 UPROPERTY(BlueprintReadOnly) FName CardId;
 UPROPERTY(BlueprintReadOnly) FString SourceBottle;
 UPROPERTY(BlueprintReadOnly) int32 Day=1;
};
USTRUCT(BlueprintType)
struct FForestBrewRecord
{
 GENERATED_BODY()
 UPROPERTY(BlueprintReadOnly) FString ReceiptId;
 UPROPERTY(BlueprintReadOnly) FString Customer;
 UPROPERTY(BlueprintReadOnly) FString Narrative;
 UPROPERTY() FString EnglishNarrative;
 FString& NarrativeFor(bool E){return E?EnglishNarrative:Narrative;}
 const FString& NarrativeFor(bool E)const{return E?EnglishNarrative:Narrative;}
 UPROPERTY(BlueprintReadOnly) FString PlayerNotice;
 UPROPERTY() FString EnglishPlayerNotice;
 FString& NoticeFor(bool E){return E?EnglishPlayerNotice:PlayerNotice;}
 const FString& NoticeFor(bool E)const{return E?EnglishPlayerNotice:PlayerNotice;}
 UPROPERTY(BlueprintReadOnly) bool bPlayerNoticeFallback=false;
 UPROPERTY(BlueprintReadOnly) bool bNarrativeFallback=false;
 UPROPERTY() FString ConsequencePrompt;
 UPROPERTY(BlueprintReadOnly) int32 Day=1;
 UPROPERTY(BlueprintReadOnly) int32 CommissionId=0;
 UPROPERTY(BlueprintReadOnly) FAlchemyEvaluationResult Result;
 UPROPERTY(BlueprintReadOnly) TArray<FAlchemyCardSequenceItem> Sequence;
 UPROPERTY() FForestWorldOutcome WorldOutcome;
};
UCLASS()
class DEMO3_UE58_API UForestAlchemySave : public USaveGame
{
 GENERATED_BODY()
public:
 UPROPERTY() int32 Day=0;
 UPROPERTY() int32 Seed=0;
 UPROPERTY() TArray<FString> ClaimedBottles;
 UPROPERTY() TArray<FForestDailyMajor> Majors;
 UPROPERTY() TArray<FName> DiscoveredMajorIds;
 UPROPERTY() TArray<FForestBrewRecord> Brews;
 UPROPERTY() TArray<FString> Epilogues;
 UPROPERTY() TArray<FString> EnglishEpilogues;
 TArray<FString>& EpiloguesFor(bool English){return English?EnglishEpilogues:Epilogues;}
 UPROPERTY() TArray<FString> EpilogueSources;
 UPROPERTY() TMap<int32,FString> EpiloguePlans;
 UPROPERTY() TArray<int32> AcceptedCommissions;
 UPROPERTY() TSet<FName> OpeningTutorialProgress;
 UPROPERTY() int32 PendingAdvanceFromDay=0;
 UPROPERTY() FString PendingResultId;
};
struct FForestBrewChoice
{
 FString Key,Name,Description;
 FAlchemyCardSequenceItem Card;
};
UCLASS()
class DEMO3_UE58_API UForestBrewWidget : public UUserWidget
{
 GENERATED_BODY()
#if WITH_EDITOR
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
 friend class UForestJourneyValidation;
#endif
 friend class UForestLanguageChecks;
#endif
public:
 TWeakObjectPtr<UForestAlchemy> Owner;
 void Refresh();
 void BuildWorkbench();
 void OnGuideRead(){bGuideExpanded=false;Coach.ReadGuide();}
 void DismissBrewOptions(){PendingLanguage.Cancel();LanguageError.Reset();bLanguageSettingsOpen=false;}
 void BeginWorkbenchVisit(){DismissBrewOptions();bGuideExpanded=false;}
#if WITH_EDITOR
 void SetWorkbenchLayoutPreview(FVector2D Size,bool Stress=false);
 void SetEndingPreview(const TArray<FForestBrewRecord>& Records,int32 Page){PreviewRecords=Records;bEndingPreview=true;EndingPageIndex=Page;Refresh();}
#endif
protected:
 virtual TSharedRef<SWidget> RebuildWidget() override;
 virtual void NativeTick(const FGeometry&,float) override;
 virtual FReply NativeOnPreviewKeyDown(const FGeometry&,const FKeyEvent&) override;
private:
#if WITH_EDITOR
 bool bWorkbenchPreview=false;
 TArray<FForestBrewChoice> PreviewChoices;
#endif
 FForestLanguageSelection PendingLanguage;
 FString LanguageError;
 TSharedPtr<SForestBrewGraph> BrewGraph;
 TSharedPtr<SVerticalBox> Body;
 TSharedPtr<SBox> Frame;
 TSharedPtr<SBorder> Paper;
 bool bCompact=false;
 bool bStackWorkbench=false;
 bool bGuideExpanded=false;
 bool bHideBrewTips=false;
 bool bLanguageSettingsOpen=false;
 TSharedPtr<SForestDawnJournal> DawnJournal;
 bool bEndingPreview=false;
 TArray<FForestBrewRecord> PreviewRecords;
 bool bEndingPageChosen=false;
 int32 EndingPageIndex=0;
 int32 EndingTextPage=0;
 TSharedPtr<SBox> EndingBook;
 bool bNarrowBook=false;
 bool bEndingHistory=false;
 ForestBrewCoach::Progress Coach;
};
UCLASS()
class DEMO3_UE58_API UForestArcanaNotice : public UUserWidget
{
 GENERATED_BODY()
public:
 TSharedPtr<STextBlock> Text;
protected:
 virtual TSharedRef<SWidget> RebuildWidget() override;
};
/** One asynchronous request; receipt identity rejects late responses after timeout/travel. */
UCLASS()
class DEMO3_UE58_API UForestConsequenceRequest : public UObject
{
 GENERATED_BODY()
public:
 TWeakObjectPtr<UForestAlchemy> Owner;
 FString ReceiptId;
 bool bEpilogue=false,bEpilogueReview=false,bEpiloguePlanning=false,bEpiloguePlanReview=false;
 double EpilogueStarted=0;
 int32 EpilogueIndex=0,EpilogueRepairs=0,EpiloguePlanRepairs=0;
 int32 EpilogueLengthRepairs=0,EpilogueAuditRetries=0;
 int32 EpilogueEditBegin=INDEX_NONE,EpilogueEditEnd=INDEX_NONE;
 bool bEpilogueFactAudit=false,bEpilogueFactAuditPassed=false;
 bool bHistoryTranslation=false;
 FString TranslationOriginalStory,TranslationOriginalNotice;
 bool bEnglishConsequence=false;
 bool bEnglishEpilogue=false;
 FString EpilogueCandidate,EpiloguePlan;
 bool bNoticePending=false,bNoticeReview=false;
 FString CandidateNotice,DawnFirstDraft;
 UFUNCTION() void Completed(bool bSuccess,const FString& Text);
};
/** Daily card inventory, bottle interaction, indoor day start and the evening workbench. */
UCLASS()
class DEMO3_UE58_API UForestAlchemy : public UTickableWorldSubsystem
{
 GENERATED_BODY()
#if WITH_EDITOR
 friend class UForestLanguageChecks;
 friend class UForestJourneyValidation;
#endif
public:
 virtual void Tick(float DeltaTime) override;
 virtual void Deinitialize() override;
 virtual TStatId GetStatId() const override;
 virtual bool IsTickableInEditor() const override{return false;}
 UFUNCTION(BlueprintPure,Category="Alchemy|Daily") TArray<FForestDailyMajor> GetTodayMajors() const;
 UFUNCTION(BlueprintPure,Category="Alchemy|Daily") int32 GetTodayDrawCount() const;
 UFUNCTION(BlueprintPure,Category="Alchemy|Daily") int32 GetMaxDailyDraws() const;
 UFUNCTION(BlueprintPure,Category="Alchemy|Daily") bool GetMajorDefinition(FName Id,FAlchemyCardDefinition& Out) const;
 UFUNCTION(BlueprintPure,Category="Alchemy|Daily") bool HasDiscoveredMajor(FName Id) const;
 UFUNCTION(BlueprintPure,Category="Alchemy|Daily") int32 GetDay() const;
 UFUNCTION(BlueprintPure,Category="Alchemy|Brews") TArray<FForestBrewRecord> GetBrewRecords() const;
 TArray<FString> CompletedEpilogues(bool English) const;
 UFUNCTION(BlueprintCallable,Category="Alchemy|Daily") bool TakeBottle(AActor* Bottle);
 UFUNCTION(BlueprintCallable,Category="Alchemy|Night") void OpenWorkbench();
 UFUNCTION(BlueprintCallable,Category="Alchemy|Night") void CloseWorkbench();
 UFUNCTION(BlueprintPure,Category="Alchemy|Daily") bool IsCampaignCompleted() const;
 void ExitJourney();
 bool IsWorkbenchOpen() const;
 bool CanStartBrewing() const;
 bool HasBottleFocus() const;
 bool TutorialBottle(FVector& Location,bool& InReach) const;
 bool CabinHints(FString& Task,FString& Action) const;
 void OpenMajorGuide(bool bFortunes=true);
 void CloseMajorDrawReveal();
 bool IsMajorDrawRevealOpen() const;
 bool IsCabinSpawnReady() const{return bCabinSpawnReady;}
 int32 GetCabinPresence() const; // -1 unknown, 0 proven outside, 1 inside
 bool HasOpeningProgress(FName Id) const;
 bool SaveOpeningProgress(FName Id);
 void ResumeWorkbenchGuide();
 bool IsWorkbenchGuideSuspended() const{return bGuideSuspended;}
 bool PreviewDraft(FAlchemyVector& Out,int32& Cost) const;
 TArray<FForestBrewChoice> Choices() const;
 TArray<FAlchemyCommissionDefinition> Commissions() const;
 bool CurrentCommission(FAlchemyCommissionDefinition& Out) const;
 bool RecordConversationAcceptance(FName NpcId,int32 ExpectedDay);
 int32 CommissionForNpc(FName NpcId) const;
 bool IsCommissionAccepted(int32 Id) const;
 bool IsCommissionResolved(int32 Id) const;
 bool IsDayResolved(int32 Day) const;
 TArray<int32> RequiredCommissions(int32 Day) const;
 bool IsNpcDisconnected(FName NpcId,int32 Day=0) const;
 bool AllLinesDisconnectedAfter(int32 Day) const;
 FString OutcomeMemory(FName NpcId) const;
 FString OutcomeCatalog(FName NpcId,TArray<FName>& FactIds) const;
 FString OutcomeFallback(FName NpcId) const;
 int32 NpcWorkState(FName NpcId) const;
 FString TaskJournal() const;
 FString CommissionNote(int32 Id) const;
 FString TaskStatusForNpc(FName NpcId) const;
 void ChooseCommission(int32 Id);
 void ReturnToRequests();
 void AddChoice(const FForestBrewChoice& Choice);
 void RemoveSlot();void MoveSlot(int32 Direction);void ClearSequence();
 bool Evaluate(FAlchemyEvaluationResult& Out) const;
 void ConfirmBrew();
 const FForestBrewRecord* PendingResult() const;
 void FinishResult();
 bool IsHistoryTranslationPending(const FString& ReceiptId) const;
 void RetryEnglishHistory(const FString& ReceiptId);
 void EnsureEnglishHistory(const FString& ReceiptId);
 void HandleHistoryTranslation(UForestConsequenceRequest* Context,bool Success,const FString& Text);
 void StartEpilogue();
 void RequestEpilogueStory(UForestConsequenceRequest* Context);
 void HandleEpilogue(UForestConsequenceRequest* Context,bool Success,const FString& Text);
 FString EpilogueText(int32 Page) const;
 bool IsEpiloguePending() const{return !EpilogueRequests.IsEmpty();}
 void HandleConsequence(UForestConsequenceRequest* Context,bool bSuccess,const FString& Text);
 bool bNarrativePending=false;
 void RefreshUI();
 void RefreshHarvestItem(const FForestMagicItem& Item);
 TArray<FForestBrewChoice> Sequence;
 bool bCabinSpawnReady=false;
 mutable double CabinProbeAfter=0;
 mutable ForestOpening::FCabinPresence CabinPresence;
 TArray<TWeakObjectPtr<UStaticMeshComponent>> CabinFloors;
 int32 SelectedSlot=INDEX_NONE;
 FString Status;
 bool bConfirming=false;
private:
 UPROPERTY() TArray<TObjectPtr<UForestConsequenceRequest>> HistoryTranslationRequests;
 TSet<FString> HistoryTranslationAttempts;
 UPROPERTY() TObjectPtr<UForestConsequenceRequest> ConsequenceRequest;
 UPROPERTY() TArray<TObjectPtr<UForestConsequenceRequest>> EpilogueRequests;
 bool bEpilogueAttempted=false;
 bool CanPrepareEpilogue() const;
 void PollEpilogues();
 void StartEpilogueChapter(int32 Index);
 void RefreshEpilogue();
 UPROPERTY() TObjectPtr<UForestAlchemySave> Save;
 UPROPERTY() TObjectPtr<UInputComponent> Input;
 UPROPERTY() TObjectPtr<UForestBrewWidget> Workbench;
 UPROPERTY() TObjectPtr<UForestArcanaNotice> Notice;
 UPROPERTY() TObjectPtr<UForestMajorDrawWidget> DrawReveal;
 TWeakObjectPtr<APlayerController> Player;
 struct FBottle {TWeakObjectPtr<AActor> Actor;TWeakObjectPtr<UStaticMeshComponent> Mesh;FString Key;FTransform Home;bool bHidden=false,bCollision=true;};
 TArray<FBottle> Bottles;
 TArray<TWeakObjectPtr<AActor>> Cauldrons;
 TWeakObjectPtr<AActor> Focus;
 bool bReady=false,bNeedsCabinSpawn=true,bOldCursor=false,bDrawOldCursor=false;
 bool bGuideSuspended=false;
 int32 CommissionId=0;
 float ScanTime=1,SpawnTime=0,ToastUntil=0;
 FString Toast;
 float ConsequenceStarted=0;
 bool PrepareWorldForDay(int32 Day);
 int32 PreviousRegionState(FName Persona,int32 Day) const;
 bool CompleteDay(int32 Day);
 void StartPlayerNotice(UForestConsequenceRequest* Context);
 void GenerateConsequence();
 void Setup();bool Persist();bool SyncDay();void Discover();void StartInCabin();void Interact();
 void OpenMajorDrawReveal(const FAlchemyCardDefinition& Card);
 void ApplyBottleState(FBottle& Bottle,bool bClaimed);
 bool OtherMenuOpen() const;
 AActor* FindFocus() const;
 TMap<FString,int32> ReadBag() const;
 bool WriteBag(const TMap<FString,int32>& Bag);
 void Tell(const FString& Message);
};

#pragma once
#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "GameFramework/SaveGame.h"
#include "AlchemyGameplayTypes.h"
#include "AlchemyDialogueTurn.h"
#include "ForestMessengerLesson.h"
#include "ForestNPCDialogueSubsystem.generated.h"
class UForestNPCDialogueSubsystem;
namespace ForestDialogue
{
 FString NpcName(FName Id);
 FString FormatTranscript(FName Id,const TArray<FDialogueMessage>& History);
}
USTRUCT()
struct FForestConversationRow
{
 GENERATED_BODY()
 UPROPERTY() FName NpcId;
 UPROPERTY(Transient) TArray<FDialogueMessage> History;
 UPROPERTY() int32 HistoryDay=0;
 UPROPERTY() int32 OfferDay=0;
 UPROPERTY() int32 OfferCommissionId=0;
 UPROPERTY(Transient) FString OfferText;
 UPROPERTY() TArray<FName> OfferFactIds;
 UPROPERTY() FString OfferQuote;
 UPROPERTY() int32 PersonaRevision=0;
 UPROPERTY() int32 KnowledgeRevision=0;
 UPROPERTY() int32 KnowledgeDay=0;
 UPROPERTY() int32 KnowledgeCommission=0;
 UPROPERTY() int32 DisclosedTopics=0; // Legacy save field; no longer a disclosure ledger.
 UPROPERTY() TArray<FName> DeliveredTaskFacts;
 UPROPERTY() TArray<FName> DeliveredPersonaFacts;
 UPROPERTY() FString KnowledgeFingerprint;
 UPROPERTY() FString LastReplyError;
 UPROPERTY() FString LastActionReceipt;
 UPROPERTY() bool bLastReplyFallback=false;
 UPROPERTY(Transient) TArray<FDialogueMessage> ArchivedKnowledgeHistory;
 UPROPERTY(Transient) TArray<FDialogueMessage> ArchivedPersonaHistory;
 UPROPERTY() int64 NextSession=1;
 UPROPERTY() int64 PendingSession=0;
 UPROPERTY(Transient) TArray<FDialogueMessage> PendingTranscript;
};
// Session-only, keyed by the campaign's unique commission id (person + day).
USTRUCT()
struct FForestCommissionClues
{
 GENERATED_BODY()
 UPROPERTY() FString KnowledgeFingerprint;
 UPROPERTY() TArray<FName> Heard;
};

UCLASS()
class DEMO3_UE58_API UForestConversationSave : public USaveGame
{
 GENERATED_BODY()
public:
 UPROPERTY() TArray<FForestConversationRow> Rows;
 UPROPERTY() TMap<int32,FForestCommissionClues> CommissionClues;
 UPROPERTY() bool bFirstDayMessengerTutorialDelivered=false;
};
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FForestConversationUpdated);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FForestDialoguePerformance,FName,NpcId,FName,Cue);
UCLASS()
class DEMO3_UE58_API UForestDialogueRequestContext : public UObject
{
 GENERATED_BODY()
public:
 TWeakObjectPtr<UForestNPCDialogueSubsystem> Owner;
 FName NpcId;
 int64 Session=0;
 int32 Generation=0;
 bool bSummary=false,bAcceptanceCheck=false,bAllowAcceptance=false;
 int32 Topics=1,ReplyRepairs=0,PlanRepairs=0;
 int32 Day=0,Familiarity=1,CommissionId=0;
 TArray<FDialogueMessage> Evidence;
 bool bLineDisconnected=false;
 FString OutcomeContext,OutcomeHistory,OutcomeReplyFallback;
 TArray<FName> OutcomeFactIds;
 FString AcceptanceNotice;
 FString PlanRepairNotice;
 bool bPresentation=false,bVerifiedReply=false;
 FString Intent;
 FString KnowledgeFingerprint;
 FString MemoryCatalog,MemoryAnalysis,MemoryView;
 FString PlayerMemorySource;
 TArray<FName> SelectedFacts,AllowedFacts;
 FAlchemyDialogueTurnResult VerifiedReply;
 TSharedPtr<FDialogueRequestScope> Scope;
 UFUNCTION() void ReplyCompleted(const FAlchemyDialogueTurnResult& Reply);
 UFUNCTION() void Completed(bool bSuccess,const FString& Text);
};
/** Per-NPC conversations; delegates keep network responses scoped to a session. */
UCLASS()
class DEMO3_UE58_API UForestNPCDialogueSubsystem : public UGameInstanceSubsystem
{
 GENERATED_BODY()
public:
 virtual void Initialize(FSubsystemCollectionBase& Collection) override;
 virtual void Deinitialize() override;
 UPROPERTY(BlueprintAssignable) FForestConversationUpdated OnConversationUpdated;
 UPROPERTY(BlueprintAssignable,Category="NPC Dialogue") FForestDialoguePerformance OnDialoguePerformance;
 UFUNCTION(BlueprintCallable,Category="NPC Dialogue") bool BeginConversation(FName NpcId);
 UFUNCTION(BlueprintCallable,Category="NPC Dialogue") bool BeginFirstDayMessengerTutorial();
 FString MessengerQuestion() const;
 bool IsMessengerNavigation() const;
 bool ShowsMessengerTopics() const;
 FString MessengerTopicLabel(int32 Index) const;
 FString MessengerHeading() const;
 FString MessengerHint() const;
 FString MessengerLeadIn() const;
 void AdvanceMessengerLesson(int32 Choice=-1);
 UFUNCTION(BlueprintPure,Category="NPC Dialogue") bool IsFirstDayMessengerTutorialPending() const;
 UFUNCTION(BlueprintCallable,Category="NPC Dialogue") bool SendPlayerMessage(const FString& Text);
 UFUNCTION(BlueprintCallable,Category="NPC Dialogue") void EndConversation();
 UFUNCTION(BlueprintCallable,Category="NPC Dialogue") void SetOfflineTestMode(bool Enabled){bOfflineTest=Enabled;}
 UFUNCTION(BlueprintPure,Category="NPC Dialogue") bool IsOfflineTestMode() const{return bOfflineTest;}
 UFUNCTION(BlueprintPure,Category="NPC Dialogue") bool IsWaiting() const{return bWaiting;}
 UFUNCTION(BlueprintPure,Category="NPC Dialogue") FString GetTranscript() const;
 UFUNCTION(BlueprintPure,Category="NPC Dialogue") FString GetStatus() const{return Status;}
 FString ConsumeRetryQuestion(){if(!bRestoreQuestion)return {};bRestoreQuestion=false;return RetryQuestion;}
 UFUNCTION(BlueprintPure,Category="NPC Dialogue") FName GetActiveNpcId() const{return ActiveNpc;}
 FString GetCommissionNote(int32 Id) const;
 bool CanShowFieldTitle(int32 Id) const;
 FString GetEpilogueDisclosures(FName NpcId) const;
 UFUNCTION(BlueprintPure,Category="NPC Dialogue") FString GetCompactMemoryJson(FName NpcId) const;
 UFUNCTION(BlueprintCallable,Category="NPC Dialogue|Memory") bool SetRoundMemoryContext(FName NpcId,const FString& Json,FString& OutError);
 UFUNCTION(BlueprintPure,Category="NPC Dialogue|Memory") FString GetRoundMemoryContext(FName NpcId) const;
 UFUNCTION(BlueprintCallable,Category="NPC Dialogue|Memory") void ClearRoundMemoryContext(FName NpcId);
 UFUNCTION(BlueprintCallable,Category="NPC Dialogue") bool ConfigurePersistence(const FString& ConversationSlot,const FString& MemorySlot);
 UFUNCTION(BlueprintCallable,Category="NPC Dialogue") void RetryPendingSummaries();
 UFUNCTION(BlueprintPure,Category="NPC Dialogue") int32 GetPendingSummaryCount() const;
 bool SendPresentedItem(const FString& Text,const FString& ItemName);
 FString CurrentLine() const;
 FString Readback() const;
 // Keep roles separate from free text, even for multi-paragraph messages.
 TConstArrayView<FDialogueMessage> ReadbackLines() const
 {
  const auto* Lines=ReadbackByNpc.Find(ActiveNpc);
  return Lines?TConstArrayView<FDialogueMessage>(*Lines):TConstArrayView<FDialogueMessage>();
 }
 void HandleResponse(UForestDialogueRequestContext* Context,bool Success,const FString& Text);
private:
#if WITH_EDITOR
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
 friend class UForestJourneyValidation;
#endif
 friend class UForestLanguageChecks;
#endif
 UPROPERTY() TObjectPtr<UForestConversationSave> Save;
 void RememberCommissionFacts(FName NpcId,int32 Day,int32 Id,const FString& Fingerprint,const TArray<FName>& Heard);
 UPROPERTY() TArray<TObjectPtr<UForestDialogueRequestContext>> Requests;
 UPROPERTY(Transient) TMap<FName,FString> RoundMemoryContexts;
 FName ActiveNpc;
 ForestMessenger::EStep Lesson=ForestMessenger::EStep::Idle;
 ForestMessenger::FTopics Topics;
 FString MessengerLine() const;
 void SpeakLesson(FForestConversationRow& R);
 FString Slot=TEXT("ForestNPCConversations"),Status;
 FString RetryQuestion;
 bool bRestoreQuestion=false;

 int32 Generation=0;
 TSharedPtr<FDialogueRequestScope> ActiveTurnScope;
 bool bWaiting=false,bOfflineTest=false,bPersistenceReady=false;
 FForestConversationRow& Row(FName Id);
 bool Persist();
 void RegisterForestPersonas();
 bool CommitTurnMemory(UForestDialogueRequestContext* Context,const FString& Spoken,const FString& Review);
 // UI-only, per run. Never part of a save, a memory patch or a model request.
 TMap<FName,TArray<FDialogueMessage>> ReadbackByNpc;
 void RecordLine(FForestConversationRow& R,const FDialogueMessage& Message,const FString& DisplayText=FString());
 bool SendPlayerMessageInternal(const FString& Text,bool bPresentation,const FString& ItemName=FString());
 void RequestAcceptanceCheck(UForestDialogueRequestContext* Context);
 void RequestNpcReply(UForestDialogueRequestContext* Context);
 FString OfflineReply(const FString& Text) const;

};

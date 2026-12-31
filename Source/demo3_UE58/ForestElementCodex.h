#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Blueprint/UserWidget.h"
#include "AlchemyGameplayTypes.h"
#include "ForestElementCodex.generated.h"

class UForestElementCodex;class UInputComponent;class USkeletalMesh;class UAnimSequence;
class SBox;class SHorizontalBox;class SVerticalBox;
struct FForestCodexEntry
{
 FString Element,Title,Description,Reference,Whisper,Sensation,Anchor,Change;
 int32 Strength=1;
};
UCLASS()
class DEMO3_UE58_API UForestElementCodexWidget : public UUserWidget
{
 GENERATED_BODY()
#if WITH_EDITOR
 friend class UForestLanguageChecks;
#endif
public:
 TWeakObjectPtr<UForestElementCodex> Owner;
 void StartReading(bool FromWorkbench);
 void Refresh();
 bool ReadFortune() const { return bReadFortune; }
protected:
 virtual TSharedRef<SWidget> RebuildWidget() override;
 virtual void NativeTick(const FGeometry&,float) override;
 virtual FReply NativeOnPreviewKeyDown(const FGeometry&,const FKeyEvent&) override;
private:
 TSharedPtr<SBox> Frame;
 TSharedPtr<SVerticalBox> Body;
 bool bSinglePage=false,bNarrow=false,bShort=false;
 bool bIndexOpen=false,bShowUse=false,bElementHelp=false,bReadFortune=false;
 int32 UsesPage=0;
 void Turn(int32 Direction);
};
UCLASS()
class DEMO3_UE58_API UForestTaskJournalWidget : public UUserWidget
{
 GENERATED_BODY()
#if WITH_EDITOR
 friend class UForestLanguageChecks;
#endif
public:
 TWeakObjectPtr<UForestElementCodex> Owner;
protected:
 virtual TSharedRef<SWidget> RebuildWidget() override;
 virtual FReply NativeOnPreviewKeyDown(const FGeometry&,const FKeyEvent&) override;
 virtual void NativeTick(const FGeometry&,float) override;
private:
 TSharedPtr<SBox> Frame;
 TSharedPtr<SVerticalBox> Body;
 bool bSinglePage=false,bNarrow=false,bShort=false,bList=false;
 int32 PageDay=0,EntryId=INDEX_NONE;
 void Refresh();
 void Turn(int32 Direction);
 void OpenMap();
 void OpenBook();
 void FindClient();
};
/** Read-only, table-backed element reference. Contains no commission targets. */
UCLASS()
class DEMO3_UE58_API UForestElementCodex : public UTickableWorldSubsystem
{
 GENERATED_BODY()
public:
 UForestElementCodex();
 virtual void Tick(float DeltaTime) override;
 virtual TStatId GetStatId() const override;
 virtual bool IsTickableInEditor() const override{return false;}
 virtual void Deinitialize() override;
 UFUNCTION(BlueprintCallable,Category="Magic Book") void Toggle();
 UFUNCTION(BlueprintCallable,Category="Magic Book") void Open();
 UFUNCTION(BlueprintCallable,Category="Magic Book") void Close();
 UFUNCTION(BlueprintPure,Category="Magic Book") bool IsOpen() const;
 void OpenTodayMajors();
 void ShowDailyMajors(bool bDaily);
 UFUNCTION(BlueprintCallable,Category="Task Journal") void ToggleTaskJournal();
 UFUNCTION(BlueprintCallable,Category="Task Journal") void OpenTaskJournal();
 UFUNCTION(BlueprintCallable,Category="Task Journal") void CloseTaskJournal();
 UFUNCTION(BlueprintPure,Category="Task Journal") bool IsTaskJournalOpen() const;
 void SelectMajor(FName Id);
 TArray<FAlchemyCardDefinition> DailyCards() const;
 int32 DailyCount(FName Id) const;
 void Select(int32 Element,int32 Strength);
 void EnsureLanguage();
 void TurnPage(int32 Direction);
 const FForestCodexEntry* CurrentEntry() const;
 FString ReferenceFor(int32 Element,int32 Strength) const;
 TArray<FForestCodexEntry> Entries;
 FString Introduction,Notes,LoadError;
 int32 SelectedElement=0,SelectedStrength=1;
 bool bDailyMajors=false;
 FName SelectedMajor=NAME_None;
private:
 UPROPERTY() TObjectPtr<UInputComponent> Input;
 UPROPERTY() TObjectPtr<UForestElementCodexWidget> Widget;
 UPROPERTY() TObjectPtr<UForestTaskJournalWidget> JournalWidget;
 UPROPERTY() TObjectPtr<USkeletalMesh> BookMesh;
 UPROPERTY() TObjectPtr<UAnimSequence> OpenAnimation;
 UPROPERTY() TObjectPtr<UAnimSequence> FoldAnimation;
 TWeakObjectPtr<APlayerController> Player;
 TWeakObjectPtr<AActor> BookVisual;
 FString LoadedLocale;
 bool bReady=false,bOldCursor=false;
 bool bReturnToWorkbench=false;
 bool bJournalOldCursor=false;
 float OpeningTime=0;
 void Setup();
 void LoadEntries();
 void PlayBook(bool bOpening);
 bool OtherMenuOpen() const;
};

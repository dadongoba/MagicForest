#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "GameFramework/SaveGame.h"
#include "Blueprint/UserWidget.h"
#include "AlchemyGameplayTypes.h"
#include "ForestFieldLayout.h"
#include "ForestHarvestMagic.generated.h"

struct FDialogueRequestScope;
class UForestHarvestMagic;
class UInputComponent;
class UTextBlock;
class USkeletalMeshComponent;
class UStaticMeshComponent;
class UNiagaraComponent;
class STextBlock;
class SVerticalBox;
class SWrapBox;
class SBox;
class SImage;

USTRUCT(BlueprintType)
struct DEMO3_UE58_API FForestMagicItem
{
 GENERATED_BODY()
 UPROPERTY(BlueprintReadOnly) FString Id;
 UPROPERTY(BlueprintReadOnly) FString InventoryKey;
 UPROPERTY(BlueprintReadOnly) FString Name;
 UPROPERTY(BlueprintReadOnly) FString Description;
 UPROPERTY(BlueprintReadOnly) FString EnglishName;
 UPROPERTY(BlueprintReadOnly) FString EnglishDescription;
 UPROPERTY() bool bEnglishTranslationPending=false;
 UPROPERTY(BlueprintReadOnly) FString SourceMushroom;
 UPROPERTY(BlueprintReadOnly) EAlchemyElement Element=EAlchemyElement::Fire;
 UPROPERTY(BlueprintReadOnly) int32 PipValue=1;
 UPROPERTY(BlueprintReadOnly) int32 HarvestDay=1;
 UPROPERTY(BlueprintReadOnly) FAlchemyVector Value;
 UPROPERTY(BlueprintReadOnly) bool bGeneratedByAI=false;
 UPROPERTY(BlueprintReadOnly) bool bNamingPending=false;
};
class UForestWhisperWidget;
USTRUCT()
struct FForestWhisperLog
{
 GENERATED_BODY()
 UPROPERTY() TArray<FString> Questions;
 UPROPERTY() TArray<FString> Answers;
 UPROPERTY() TArray<FString> References;
};
UCLASS()
class DEMO3_UE58_API UForestMagicItemSave : public USaveGame
{
 GENERATED_BODY()
public:
 UPROPERTY() TArray<FForestMagicItem> Items;
 UPROPERTY() TMap<FString,FForestWhisperLog> Whispers;
 UPROPERTY() int32 WhisperDay=0;
};
UCLASS()
class DEMO3_UE58_API UForestHarvestRequest : public UObject
{
 GENERATED_BODY()
public:
 TWeakObjectPtr<UForestHarvestMagic> Owner;
 FString ItemId;
 bool bTranslateExisting=false;
 FString OriginalName,OriginalDescription;
 int32 RepairCount=0;
 TSharedPtr<FDialogueRequestScope> Scope;
 UFUNCTION() void Completed(bool bSuccess,const FString& Text);
};
UCLASS()
class DEMO3_UE58_API UForestHarvestNoticeWidget : public UUserWidget
{
 GENERATED_BODY()
#if WITH_EDITOR
 friend class UForestLanguageChecks;
#endif
public:
 TWeakObjectPtr<UForestHarvestMagic> Owner;
 TSharedPtr<STextBlock> Text;
 void ShowItem(const FForestMagicItem& Item);
protected:
 virtual TSharedRef<SWidget> RebuildWidget() override;
 virtual void NativeTick(const FGeometry&,float) override;
private:
 TSharedPtr<SBox> Frame;
 TSharedPtr<SBox> ElementImage;
 TSharedPtr<STextBlock> ItemName,Attribute;
 ForestFieldLayout::FMetrics Layout;
};
UCLASS()
class DEMO3_UE58_API UForestFieldHUDWidget : public UUserWidget
{
 GENERATED_BODY()
public:
 TSharedPtr<STextBlock> Daylight,Headline;
 TSharedPtr<STextBlock> Action;
 TSharedPtr<STextBlock> Task,Context;
 FString WorldAction,WorldContext;
protected:
 virtual TSharedRef<SWidget> RebuildWidget() override;
 virtual void NativeTick(const FGeometry&,float) override;
private:
 TSharedPtr<SBox> TaskFrame,KeyFrame;
 TSharedPtr<SWidget> FieldLayer;
 ForestFieldLayout::FMetrics Layout;
};
UCLASS()
class DEMO3_UE58_API UForestMagicInventoryWidget : public UUserWidget
{
 GENERATED_BODY()
#if WITH_EDITOR
 friend class UForestLanguageChecks;
#endif
public:
 TWeakObjectPtr<UForestHarvestMagic> Owner;
 virtual TSharedRef<SWidget> RebuildWidget() override;
 virtual FReply NativeOnPreviewKeyDown(const FGeometry&,const FKeyEvent&) override;
 void Refresh();
 void SelectMajor(const FString& InstanceId);
 void Select(const FString& Key);
 void OpenGatheredItem(const FString& Key);
 UFUNCTION() void Close();
protected:
 virtual void NativeTick(const FGeometry& Geometry,float DeltaTime) override;
private:
 void ReadGuide();
 void StepSelection(int32 Direction);
 void SwitchTab(bool Majors);
 TSharedPtr<SBox> BagBody,Details,LargeArt,Instructions,Zoom;
 TSharedPtr<STextBlock> CapacityLabel;
 TArray<FString> DisplayOrder;
 ForestFieldLayout::FMetrics Layout;
 bool bCompact=false;
 FString Selected;
 FString SelectedMajor;
 bool bMajorsTab=false;
 bool bMajorArtExpanded=false;
};

/** Bridges confirmed legacy Blueprint harvests to named, immutable magic items. */
UCLASS()
class DEMO3_UE58_API UForestHarvestMagic : public UTickableWorldSubsystem
{
 GENERATED_BODY()
#if WITH_EDITOR
 friend class UForestLanguageChecks;
 bool bLayoutBag=false;
#endif
public:
 virtual void Tick(float DeltaTime) override;
 virtual TStatId GetStatId() const override;
 virtual bool IsTickableInEditor() const override {return false;}
 virtual void Deinitialize() override;
 UFUNCTION(BlueprintCallable) void ToggleInventory();
 UFUNCTION(BlueprintPure) bool FindItem(const FString& Key,FForestMagicItem& Item) const;
 void EnsureEnglishItem(const FString& Key);
 /** Preserve region element/value; refine every collected source into an AI-named magic item. */
 bool GrantRegionalMaterial(EAlchemyElement Element,int32 PipValue,UStaticMeshComponent* SourceMesh);
 /** Keep harvest traces, but never obstruct either character channel or navigation. */
 static void ConfigureMushroomCollision(UStaticMeshComponent* Mesh);
 TMap<FString,int32> ReadBag() const;
 void TalkNearby();
 void CloseWhisper(bool Gather=false);
 int32 ElementCount() const;
 int32 Capacity() const;
 bool HasBagSpace() const;
 bool InWhisper() const{return Whisper!=nullptr;}
 bool IsInventoryOpen() const{return InWhisper() || (Inventory && Inventory->IsInViewport());}
 bool IsNoticeVisible() const { return NoticeWidget && NoticeWidget->GetVisibility()!=ESlateVisibility::Collapsed; }
 void DismissNotice();
 bool TryDismissNoticeWithEscape();
 void HandleResponse(UForestHarvestRequest*,bool,const FString&);
 static FString ElementText(EAlchemyElement Element);
private:
 friend class UForestWhisperWidget;
 UPROPERTY() TObjectPtr<UForestWhisperWidget> Whisper;
 UPROPERTY() TObjectPtr<UForestMagicItemSave> Ledger;
 UPROPERTY() TArray<TObjectPtr<UForestHarvestRequest>> Requests;
 TSet<FString> TranslationAttempted;
 TMap<TWeakObjectPtr<UTextBlock>,TPair<FString,FString>> LegacyTextSources;
 UPROPERTY() TObjectPtr<UForestMagicInventoryWidget> Inventory;
 UPROPERTY() TObjectPtr<UUserWidget> NoticeWidget;
 UPROPERTY() TObjectPtr<UForestFieldHUDWidget> FieldHUD;
 FString NoticeItemId;
 TSharedPtr<class IInputProcessor> NoticeInputProcessor;
 UPROPERTY() TObjectPtr<UInputComponent> Input;
 TWeakObjectPtr<class APlayerController> Player;
 TWeakObjectPtr<class APawn> BagOwner;
 TMap<FString,int32> Previous;
 bool bReady=false;
 bool bOldCursor=false;
 float NoticeUntil=0;
 float PollTime=0;
 float FieldUITime=0;
 struct FVisual
 {
  TWeakObjectPtr<AActor> Actor;
  TWeakObjectPtr<UStaticMeshComponent> Mushroom;
  FVector Origin;
  FVector PivotOffset;
  FVector Scale;
  float Age=0;
 };
 TArray<FVisual> Visuals;
 TMap<TWeakObjectPtr<UStaticMeshComponent>,bool> MushroomVisibility;
 TMap<FString,TWeakObjectPtr<UStaticMeshComponent>> JustHarvested;
 void Setup();
 void RefreshFieldUI();
 void Harvest(const FString& Source,int32 Count);
 void PrepareItem(FForestMagicItem& Item);
 void RequestItemName(const FString& ItemId,bool TranslateExisting=false);
 void SendItemNameRequest(UForestHarvestRequest* Request,const FString& Repair=FString());
 void RefreshItemViews(const FForestMagicItem& Item);
 void Adjust(const FString& Key,int32 Delta);
 void RefreshLegacyHUD();
 void Persist();
 void ShowResult(const FForestMagicItem& Item);
 void BeginVisual(const FString& Source,EAlchemyElement Element);
 void UpdateVisuals(float DeltaTime);
 static FString Prompt(const FForestMagicItem& Item);
};

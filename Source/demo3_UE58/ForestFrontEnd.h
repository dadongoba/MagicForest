#pragma once
#include "CoreMinimal.h"
#include "ForestEndingArchive.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Subsystems/WorldSubsystem.h"
#include "Blueprint/UserWidget.h"
#include "ForestFrontEnd.generated.h"
struct FDialogueRequestScope;
class UForestFrontEnd;class SBox;class SVerticalBox;class SEditableTextBox;class SWidget;
UCLASS()
class DEMO3_UE58_API UForestFrontEndWidget : public UUserWidget
{
 GENERATED_BODY()
public:
 friend class UForestFrontEnd;
 TWeakObjectPtr<UForestFrontEnd> Owner;
 void Refresh();
protected:
 virtual void NativeDestruct()override;
 virtual TSharedRef<SWidget> RebuildWidget()override;
 virtual void NativeTick(const FGeometry&,float)override;
 virtual FReply NativeOnPreviewKeyDown(const FGeometry&,const FKeyEvent&)override;
private:
 int32 Page=0,EndingIndex=-1,Chapter=0,TextPage=0;
 float Width=1280,Height=800;
 bool StartAfterLanguage=false;
 FString PendingLanguage,Message;
 TSharedPtr<SBox> Frame;
 TSharedPtr<SVerticalBox> Root;
 TSharedPtr<SEditableTextBox> Url,Model,Key;
 void Home();void Language(bool Start=false);void Settings();void Gallery();void Read();
 void Back();
 void LeaveSettings();
 void BuildLanguage();
 void BuildSettings();
 void BuildGallery();
 void BuildReader();
 bool ApplyModel();
 UFUNCTION()void ModelTestFinished(bool Success,const FString& Text);
 bool Testing=false,ShowingDisclosure=false;
 TSharedPtr<FDialogueRequestScope> TestScope;
#if WITH_EDITOR
 bool Preview=false;
 TArray<struct FForestEndingSnapshot> PreviewEndings;
#endif
 const TArray<struct FForestEndingSnapshot>& Rows()const;
};
UCLASS()
class DEMO3_UE58_API UForestFrontEnd : public UGameInstanceSubsystem
{
 GENERATED_BODY()
public:
 static bool Playing(const UObject* Context);
 static void Open(const UObject* Context);
 virtual void Initialize(FSubsystemCollectionBase& Collection)override;
 virtual void Deinitialize()override;
 void Show(UWorld* World);
 void Resume();void Start(bool NewRun=false);void Quit();
 bool HasRun=false,IsPlaying=false;
 FString Notice;
 UFUNCTION(BlueprintCallable,Category="Forest|Development")static FString RunChecks();
 UFUNCTION(BlueprintCallable,Category="Forest|Development")static FString CaptureChecks();
private:
 UPROPERTY()TObjectPtr<UForestFrontEndWidget> Widget;
 TWeakObjectPtr<class APlayerController> Player;
 TWeakPtr<SWidget> PreviousFocus;
 bool OldCursor=false,PausedByMenu=false,UnderlyingMenu=false;
 void Close();
};
UCLASS()
class DEMO3_UE58_API UForestFrontEndWorld : public UTickableWorldSubsystem
{
 GENERATED_BODY()
public:
 virtual void Tick(float DT)override;
 virtual TStatId GetStatId()const override;
 virtual bool IsTickableInEditor()const override{return false;}
 virtual bool IsTickableWhenPaused()const override{return true;}
};

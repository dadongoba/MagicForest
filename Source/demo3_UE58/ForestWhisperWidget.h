#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ForestWhisperPolicy.h"
#include "ForestWhisperWidget.generated.h"

class UForestHarvestMagic;
class AForestElementResource;
class SScrollBox;
class SEditableTextBox;
class SBox;
class SVerticalBox;
class STextBlock;
struct FDialogueRequestScope;
struct FForestWhisperLog;

UCLASS()
class UForestWhisperTurn : public UObject
{
 GENERATED_BODY()
public:
 TWeakObjectPtr<class UForestWhisperWidget> Owner;
 UFUNCTION() void Complete(bool Success,const FString& Text);
};
UCLASS()
class DEMO3_UE58_API UForestWhisperWidget : public UUserWidget
{
 GENERATED_BODY()
public:
 TWeakObjectPtr<UForestHarvestMagic> Bag;
 TWeakObjectPtr<AForestElementResource> Target;
 int32 Day=0;
 FString Resource;
 void Start();
 void Cancel();
 void Reply(bool Success,const FString& Text);
protected:
 virtual TSharedRef<SWidget> RebuildWidget() override;
 virtual void NativeTick(const FGeometry& Geometry,float DeltaTime) override;
 virtual FReply NativeOnPreviewKeyDown(const FGeometry&,const FKeyEvent&) override;
private:
#if WITH_EDITOR
 friend class UForestLanguageChecks;
#endif
 friend class UForestWhisperTurn;
 bool IsCurrent() const;
 FForestWhisperLog& Log() const;
 void FocusEntry();
 void Redraw();
 void DrawTranscript(const FString& Speaker);
 void SizeTranscript(const FGeometry& G);
 static FString SpeciesLabel(bool Shell,bool Fire);
 void ShowItems();
 void Send();
 void RequestTurn(bool bRewrite);
 int32 ShownPower() const;
 FString IntentKey;
 int32 JobLevel=0;
 void Finish(ForestWhisper::Kind Intent,int32 Operand,FString Voice,FString OutcomeKey=FString());
 void End(bool Collect);
 FString CreatureName() const;
 FString SelectedName() const;
 FString ChoiceKey,Question,Feedback,LastChat;
 bool bSelecting=false,bClosed=false;
 double NextRequest=0;
 UPROPERTY() TObjectPtr<class UForestWhisperTurn> Pending;
 TSharedPtr<FDialogueRequestScope> Scope;
 TSharedPtr<SBox> Frame,TranscriptBox;
 TSharedPtr<SScrollBox> Transcript;
 TSharedPtr<SVerticalBox> Body;
 TSharedPtr<SEditableTextBox> Entry;
 TSharedPtr<STextBlock> Heading,Counter,ReferenceLabel;
};

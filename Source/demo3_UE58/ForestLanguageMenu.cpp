#include "ForestLanguageMenu.h"
#include "ForestFrontEnd.h"
#include "ForestTutorial.h"
#include "ForestLanguage.h"
#include "ForestMenuStyle.h"
#include "ForestAlchemy.h"
#include "ForestHarvestMagic.h"
#include "ForestElementCodex.h"
#include "ForestNPCInteraction.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SButton.h"
#include "InputCoreTypes.h"
TSharedRef<SWidget> UForestLanguageMenuWidget::RebuildWidget()
{
 SetIsFocusable(true);
 auto Choices=ForestMenuStyle::Languages(
  TAttribute<FString>::CreateLambda([this](){return Pending;}),
  [this](const FString& Locale){Pending=Locale;Error.Reset();});
 auto Apply=ForestMenuStyle::Action(TEXT("确认 / Apply"),FOnClicked::CreateLambda([this](){
  if(ForestLanguage::Confirm(Pending))
  {
   if(Owner.IsValid())Owner->Close();
  }
  else Error=ForestLanguage::Pick(TEXT("无法保存语言设置。"),TEXT("Could not save the language setting."));
  return FReply::Handled();
 }),true);
 Apply->SetEnabled(TAttribute<bool>::CreateLambda([this](){return !Pending.IsEmpty();}));
 auto Actions=SNew(SVerticalBox)
  +SVerticalBox::Slot().AutoHeight()
   [SNew(STextBlock).Text_Lambda([this](){return FText::FromString(Error);})
    .Visibility_Lambda([this](){return Error.IsEmpty()?EVisibility::Collapsed:EVisibility::HitTestInvisible;})
    .Font(ForestField::Font(18)).ColorAndOpacity(ForestField::Gold).AutoWrapText(true).Margin(FMargin(0,0,0,8))]
  +SVerticalBox::Slot().AutoHeight()
   [SNew(SHorizontalBox)
    +SHorizontalBox::Slot().FillWidth(1).Padding(0,0,12,0)
     [ForestMenuStyle::Action(TEXT("取消 / Cancel"),FOnClicked::CreateLambda([this](){
       if(Owner.IsValid())Owner->Close();
       return FReply::Handled();
      }))]
    +SHorizontalBox::Slot().FillWidth(1)[Apply]];
 return SAssignNew(Frame,SBox)
  [SNew(ForestMenuStyle::SDockedPane).Width(460.f).Height(266.f).BottomRight(true)
   [ForestMenuStyle::PageBody(TEXT("语言 / Language"),Choices,Actions)]];
}
void UForestLanguageMenuWidget::NativeTick(const FGeometry& G,float DT)
{
 Super::NativeTick(G,DT);
}
FReply UForestLanguageMenuWidget::NativeOnPreviewKeyDown(const FGeometry& G,const FKeyEvent& E){if(E.GetKey()==EKeys::Escape){if(Owner.IsValid())Owner->Close();return FReply::Handled();}return Super::NativeOnPreviewKeyDown(G,E);}
void UForestLanguageMenu::Tick(float)
{
 if(!UForestFrontEnd::Playing(this))return;
 if(UForestTutorial::Blocking(this))return;auto* PC=UGameplayStatics::GetPlayerController(this,0);if(!PC || !PC->GetPawn() || Widget)return;
 if(!ForestLanguage::NeedsInitialChoice() && !PC->WasInputKeyJustPressed(EKeys::F10))return;
 if(auto* A=GetWorld()->GetSubsystem<UForestAlchemy>();A && A->IsWorkbenchOpen())return;
 if(auto* H=GetWorld()->GetSubsystem<UForestHarvestMagic>();H && H->IsInventoryOpen())return;
 if(auto* B=GetWorld()->GetSubsystem<UForestElementCodex>();B && (B->IsOpen() || B->IsTaskJournalOpen()))return;
 for(TActorIterator<AForestNPCInteraction> I(GetWorld());I;++I)if(I->IsDialogueOpen() || I->IsFinderActive())return;
 Widget=CreateWidget<UForestLanguageMenuWidget>(PC);if(!Widget)return;Player=PC;OldCursor=PC->bShowMouseCursor;Widget->Owner=this;Widget->AddToViewport(500);ForestLanguage::SetChoosing(true);PC->StopMovement();PC->SetIgnoreMoveInput(true);PC->SetIgnoreLookInput(true);PC->bShowMouseCursor=true;FInputModeUIOnly Mode;Mode.SetWidgetToFocus(Widget->TakeWidget());PC->SetInputMode(Mode);
}
TStatId UForestLanguageMenu::GetStatId() const{RETURN_QUICK_DECLARE_CYCLE_STAT(UForestLanguageMenu,STATGROUP_Tickables);}
void UForestLanguageMenu::Close(){if(Widget){Widget->RemoveFromParent();Widget=nullptr;}ForestLanguage::SetChoosing(false);ForestLanguage::DismissInitialChoice();if(auto* PC=Player.Get()){PC->SetIgnoreMoveInput(false);PC->SetIgnoreLookInput(false);PC->bShowMouseCursor=OldCursor;PC->SetInputMode(FInputModeGameOnly());}Player.Reset();}
void UForestLanguageMenu::Deinitialize(){if(Widget)Close();Super::Deinitialize();}

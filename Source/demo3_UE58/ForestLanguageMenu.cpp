#include "ForestLanguageMenu.h"
#include "ForestFrontEnd.h"
#include "ForestTutorial.h"
#include "ForestLanguage.h"
#include "ForestUITheme.h"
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
 SetIsFocusable(true);auto Text=[](const FString& Value,int Size){return SNew(STextBlock).Text(FText::FromString(Value)).Font(ForestTheme::Font(Size)).ColorAndOpacity(ForestTheme::Ink).AutoWrapText(true);};
 auto Body=SNew(SVerticalBox);
 Body->AddSlot().AutoHeight().Padding(0,0,0,16)[Text(TEXT("语言 / Language"),24)];
 Body->AddSlot().FillHeight(1)[SNew(SScrollBox)+SScrollBox::Slot()[Text(TEXT("选择界面、图鉴和 AI 叙事的语言。确认后生效；取消保留当前语言。\n\nChoose the language for the interface, guides and AI stories. Apply to confirm; Cancel keeps your current language."),18)]];
 auto Choices=SNew(SHorizontalBox);
 for(const FString L:{FString(TEXT("zh-Hans")),FString(TEXT("en"))})Choices->AddSlot().FillWidth(1).Padding(0,12,8,12)[SNew(SButton).ButtonStyle(&ForestTheme::SecondaryButton()).ButtonColorAndOpacity_Lambda([this,L](){return Pending==L?ForestTheme::SelectedPaper:FLinearColor::White;}).OnClicked_Lambda([this,L](){Pending=L;Error.Reset();return FReply::Handled();})[Text(L==TEXT("en")?TEXT("English"):TEXT("中文"),20)]];
 Body->AddSlot().AutoHeight()[Choices];
 Body->AddSlot().AutoHeight().Padding(0,0,0,12)[SNew(STextBlock).Text_Lambda([this](){return FText::FromString(Error);}).Font(ForestTheme::Font(16)).ColorAndOpacity(ForestTheme::Ink).AutoWrapText(true)];
 auto Actions=SNew(SHorizontalBox);
 Actions->AddSlot().FillWidth(1).Padding(0,0,8,0)[SNew(SButton).ButtonStyle(&ForestTheme::SecondaryButton()).OnClicked_Lambda([this](){if(Owner.IsValid())Owner->Close();return FReply::Handled();})[Text(TEXT("取消 / Cancel"),18)]];
 Actions->AddSlot().FillWidth(1)[SNew(SButton).ButtonStyle(&ForestTheme::PrimaryButton()).IsEnabled_Lambda([this](){return !Pending.IsEmpty();}).OnClicked_Lambda([this](){if(ForestLanguage::Confirm(Pending)){if(Owner.IsValid())Owner->Close();}else Error=TEXT("无法保存语言设置 / Could not save the language setting");return FReply::Handled();})[SNew(STextBlock).Text(FText::FromString(TEXT("确认 / Apply"))).Font(ForestTheme::Font(18)).ColorAndOpacity(ForestTheme::OnMoss)]];
 Body->AddSlot().AutoHeight()[Actions];
 return SNew(SOverlay)+SOverlay::Slot()[SNew(SBorder).BorderImage(ForestTheme::Fill()).BorderBackgroundColor(FLinearColor(0,0,0,.65f))]+SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(16)[SAssignNew(Frame,SBox).WidthOverride(620).HeightOverride(430)[SNew(SForestPaperBorder).Padding(28)[Body]]];
}
void UForestLanguageMenuWidget::NativeTick(const FGeometry& G,float DT){Super::NativeTick(G,DT);const auto S=G.GetLocalSize();if(Frame && S.X>0 && S.Y>0){Frame->SetWidthOverride(FMath::Max(1.f,FMath::Min(620.f,float(S.X)-32)));Frame->SetHeightOverride(FMath::Max(1.f,FMath::Min(430.f,float(S.Y)-32)));}}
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

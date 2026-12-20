#include "ForestNPCInteraction.h"
#include "ForestFrontEnd.h"
#include "ForestLanguage.h"
#include "ForestTutorial.h"
#include "ForestOpeningPolicy.h"
#include "ForestNarrativePanel.h"
#include "ForestNPCPerformance.h"
#include "ForestNPCPortraits.h"
#include "ForestAlchemy.h"
#include "ForestElementCodex.h"
#include "ForestIsometricPlayer.h"
#include "ForestUITheme.h"
#include "ForestNPCDialogueSubsystem.h"
#include "ForestRoadAIController.h"
#include "DailyMushroomSubsystem.h"
#include "ForestHarvestMagic.h"
#include "Components/InputComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Blueprint/AIBlueprintHelperLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "UObject/UnrealType.h"
#include "EngineUtils.h"
#include "Engine/GameInstance.h"
#include "InputCoreTypes.h"
#include "Framework/Application/SlateApplication.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/SNullWidget.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace ForestUI
{
 using ForestTheme::Ink;using ForestTheme::Muted;using ForestTheme::Moss;
 using ForestTheme::Font;using ForestTheme::Fill;
 FSlateFontInfo FinderFont(int32 Size){return ForestNarrativePanel::Font(Size);}

 struct FItemView
 {
  FString Name,Attribute,Description;
  int32 Icon=-1,Count=0,Points=0;
 };
 FItemView ReadItem(UWorld* World,const FString& Key)
 {
  FItemView View;View.Name=Key;View.Description=ForestLanguage::Translate(TEXT("这件物品还没有留下详细记录，也可以交给引路的魔法。"));
  if(auto* Harvest=World?World->GetSubsystem<UForestHarvestMagic>():nullptr)
  {
   View.Count=Harvest->ReadBag().FindRef(Key);
   FForestMagicItem Item;
   if(Harvest->FindItem(Key,Item))
   {
    View.Name=Item.Name;View.Description=Item.Description;
    View.Attribute=FString::Printf(TEXT("%s%d"),ForestLanguage::Translate(*UForestHarvestMagic::ElementText(Item.Element)),Item.PipValue);
    View.Points=Item.PipValue;
    View.Icon=Item.Element==EAlchemyElement::Fire?0:Item.Element==EAlchemyElement::Water?2:1;
   }
  }
  return View;
 }
 TSharedRef<SWidget> Portrait(TAttribute<FName> Persona,float Width,float Height)
 {
  static const FSlateRoundedBoxBrush Frame(FLinearColor(1,1,1,.08f),FVector4(24,24,3,3),ForestTheme::Edge,1.f);
  return SNew(SBox).WidthOverride(Width).HeightOverride(Height)
   [SNew(SOverlay)
    +SOverlay::Slot()[SNew(SBorder).BorderImage(&Frame)]
    +SOverlay::Slot()[SNew(SImage).Image_Lambda([Persona](){return ForestNPCPortraits::BrushFor(Persona.Get());})]];
 }

}

void UForestNPCInteractionWidget::SetPanel(EPanel Mode)
{
 Panel=Mode;bFinderVisible=Mode==EPanel::Selecting || Mode==EPanel::Confirming;
 Switcher->SetActiveWidgetIndex(static_cast<int32>(Mode));
 Root->SetVisibility(bFinderVisible || Mode==EPanel::Conversation || Mode==EPanel::History?EVisibility::Visible:EVisibility::HitTestInvisible);
 AdaptivePanel->SetHAlign(bFinderVisible?HAlign_Right:HAlign_Left);
 AdaptivePanel->SetVAlign(bFinderVisible?VAlign_Center:VAlign_Bottom);
 Title->SetVisibility(Mode==EPanel::Travelling?EVisibility::Collapsed:EVisibility::HitTestInvisible);
 Subtitle->SetVisibility(bFinderVisible?EVisibility::HitTestInvisible:EVisibility::Collapsed);
 Prompt->SetVisibility(Mode==EPanel::Travelling || Mode==EPanel::History || bFinderVisible?EVisibility::Collapsed:EVisibility::HitTestInvisible);
}
TSharedRef<SWidget> UForestNPCInteractionWidget::RebuildWidget()
{
 SetIsFocusable(true);
 auto Text=[this](const FString& Value,int32 Size){return SNew(STextBlock).Text(FText::FromString(ForestLanguage::Display(Value)))
  .Font_Lambda([this,Size](){return Panel==EPanel::Selecting || Panel==EPanel::Confirming || Panel==EPanel::Travelling?ForestUI::FinderFont(Size):ForestUI::Font(Size);})
  .ColorAndOpacity(ForestUI::Ink).AutoWrapText(true);};
 auto Secondary=[&Text](const TCHAR* Label,FOnClicked Action)->TSharedRef<SWidget>{return SNew(SButton).ButtonStyle(&ForestTheme::SecondaryButton()).ContentPadding(FMargin(16,10)).OnClicked(Action)[Text(Label,12)];};
 auto Cancel=FOnClicked::CreateLambda([this](){FinderCancelClicked();return FReply::Handled();});
 auto NpcCard=[this](const TCHAR* Role,const TCHAR* Name,FName Persona)->TSharedRef<SWidget>
 {
   return SNew(SBox).WidthOverride_Lambda([this](){return FMath::Max(1.f,FMath::Min(186.f,LayoutWidth<510.f?LayoutWidth-88.f:(LayoutWidth-116.f)/3.f));})
  [SNew(SButton).ButtonStyle(&ForestTheme::SecondaryButton()).ContentPadding(FMargin(4,8))
   .ButtonColorAndOpacity_Lambda([this,Persona](){return SelectedFinderPersona==Persona?ForestTheme::SelectedPaper:FLinearColor::White;})
   .OnClicked_Lambda([this,Persona](){SelectedFinderPersona=Persona;return FReply::Handled();})
   [SNew(SVerticalBox)
    +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0,0,0,12)[ForestUI::Portrait(Persona,88,100)]
    +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(ForestLanguage::Display(Role))).Font(ForestUI::FinderFont(10)).ColorAndOpacity(ForestUI::Muted).Justification(ETextJustify::Center).AutoWrapText(true)]
    +SVerticalBox::Slot().AutoHeight().Padding(0,6)[SNew(STextBlock).Text(FText::FromString(ForestLanguage::Display(Name))).Font(ForestUI::FinderFont(16)).ColorAndOpacity(ForestUI::Ink).Justification(ETextJustify::Center).AutoWrapText(true)]]];
 };
 TSharedRef<SWidget> Selection=SNew(SVerticalBox)
  +SVerticalBox::Slot().FillHeight(1).Padding(0,16)
   [SNew(SScrollBox).ScrollBarAlwaysVisible(true)+SScrollBox::Slot()
    [SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(16,16))
     +SWrapBox::Slot()[NpcCard(ForestLanguage::Translate(TEXT("小说家")),TEXT("Morganna"),TEXT("forest_witch"))]
     +SWrapBox::Slot()[NpcCard(ForestLanguage::Translate(TEXT("铁匠")),TEXT("Natta"),TEXT("natta"))]
     +SWrapBox::Slot()[NpcCard(ForestLanguage::Translate(TEXT("传信人")),TEXT("Fawnia"),TEXT("fawnia"))]]]
  +SVerticalBox::Slot().AutoHeight()
   [SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(10,8))
    +SWrapBox::Slot()[Secondary(ForestLanguage::Translate(TEXT("收起")),Cancel)]
    +SWrapBox::Slot()[SNew(SButton).ButtonStyle(&ForestTheme::PrimaryButton()).ContentPadding(FMargin(16,10)).IsEnabled_Lambda([this](){return !SelectedFinderPersona.IsNone();})
     .OnClicked_Lambda([this](){if(Manager.IsValid() && !SelectedFinderPersona.IsNone())Manager->SelectNpcForFinding(SelectedFinderPersona);return FReply::Handled();})
     [SNew(STextBlock).Text(FText::FromString(ForestLanguage::Display(ForestLanguage::Translate(TEXT("选择带路的小物 →"))))).Font(ForestUI::FinderFont(12)).ColorAndOpacity(ForestTheme::OnMoss).AutoWrapText(true)]]];
 TSharedRef<SWidget> Confirmation=SNew(SVerticalBox)
  +SVerticalBox::Slot().FillHeight(1).Padding(0,16)
   [SNew(SScrollBox).ScrollBarAlwaysVisible(true)+SScrollBox::Slot()
    [SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(24,18))
     +SWrapBox::Slot()[SNew(SBox).WidthOverride_Lambda([this](){const float Inner=FMath::Max(1.f,LayoutWidth-88.f);return LayoutWidth<656.f?Inner:(Inner-24.f)*.55f;})
      [SAssignNew(FinderGrid,SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(9,9))]]
     +SWrapBox::Slot()[SNew(SBox).WidthOverride_Lambda([this](){const float Inner=FMath::Max(1.f,LayoutWidth-88.f);return LayoutWidth<656.f?Inner:(Inner-24.f)*.45f;})
      [SNew(SVerticalBox)
       +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,16)
        [SNew(SHorizontalBox)
         +SHorizontalBox::Slot().AutoWidth().Padding(0,0,12,0)[ForestUI::Portrait(TAttribute<FName>::CreateLambda([this](){return DisplayPortraitPersona;}),52,60)]
         +SHorizontalBox::Slot().FillWidth(1)[SNew(SVerticalBox)
          +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text_Lambda([this](){return FText::FromString(ForestLanguage::Display(bPresentingItem?ForestLanguage::Translate(TEXT("展示给面前的同伴")):ForestLanguage::Translate(TEXT("这次要去见"))));}).Font(ForestUI::FinderFont(10)).ColorAndOpacity(ForestUI::Muted)]
          +SVerticalBox::Slot().AutoHeight().Padding(0,4)[SAssignNew(FinderTargetName,STextBlock).Font(ForestUI::FinderFont(16)).ColorAndOpacity(ForestUI::Ink).AutoWrapText(true)]]]
       +SVerticalBox::Slot().AutoHeight()[SAssignNew(FinderItemName,STextBlock).Font(ForestUI::FinderFont(20)).ColorAndOpacity(ForestUI::Ink).AutoWrapText(true)]
       +SVerticalBox::Slot().AutoHeight().Padding(0,6)[SAssignNew(FinderItemAttribute,STextBlock).Font(ForestUI::FinderFont(11)).ColorAndOpacity(ForestUI::Muted).AutoWrapText(true)]
       +SVerticalBox::Slot().AutoHeight().Padding(0,8)[SAssignNew(FinderItemDescription,STextBlock).Font(ForestUI::FinderFont(16)).ColorAndOpacity(ForestUI::Ink).AutoWrapText(true)]
       +SVerticalBox::Slot().AutoHeight().Padding(0,10,0,0)[SAssignNew(FinderFee,STextBlock).Font(ForestUI::FinderFont(12)).ColorAndOpacity(ForestUI::Moss).AutoWrapText(true)]]]]]
  +SVerticalBox::Slot().AutoHeight()
   [SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(10,8))
    +SWrapBox::Slot()[SNew(SButton).ButtonStyle(&ForestTheme::SecondaryButton()).OnClicked(Cancel).ContentPadding(FMargin(16,10))[SNew(STextBlock).Text_Lambda([this](){return FText::FromString(ForestLanguage::Display(bPresentingItem?ForestLanguage::Translate(TEXT("返回交谈")):ForestLanguage::Translate(TEXT("返回选人"))));}).Font(ForestUI::FinderFont(12)).ColorAndOpacity(ForestUI::Ink)]]
    +SWrapBox::Slot()[SAssignNew(FinderConfirm,SButton).Tag(TEXT("NpcFinderConfirm")).ButtonStyle(&ForestTheme::PrimaryButton()).ContentPadding(FMargin(16,10)).OnClicked_Lambda([this](){FinderConfirmClicked();return FReply::Handled();})
     [SNew(STextBlock).Text_Lambda([this](){return FText::FromString(ForestLanguage::Display(bPresentingItem?ForestLanguage::Translate(TEXT("展示给对方")):ForestLanguage::Translate(TEXT("交付 1 个并启程"))));}).Font(ForestUI::FinderFont(12)).ColorAndOpacity(ForestTheme::OnMoss).AutoWrapText(true)]]];
 auto TravelHeader=SNew(SHorizontalBox)
  +SHorizontalBox::Slot().AutoWidth().Padding(0,0,14,0)[ForestUI::Portrait(TAttribute<FName>::CreateLambda([this](){return DisplayPortraitPersona;}),52,60)]
  +SHorizontalBox::Slot().FillWidth(1)[SNew(SVerticalBox)
   +SVerticalBox::Slot().AutoHeight().Padding(0,5)[SAssignNew(TravelTarget,STextBlock).Font(ForestUI::FinderFont(19)).ColorAndOpacity(ForestUI::Ink).AutoWrapText(true)]];
 auto TravelProse=SAssignNew(TravelStory,STextBlock).Font(ForestUI::FinderFont(16)).ColorAndOpacity(ForestUI::Ink).AutoWrapText(true);
 auto TravelFooter=SNew(SVerticalBox)
  +SVerticalBox::Slot().AutoHeight()[SAssignNew(TravelFee,STextBlock).Font(ForestUI::FinderFont(10)).ColorAndOpacity(ForestUI::Muted).AutoWrapText(true)]
  +SVerticalBox::Slot().AutoHeight().Padding(0,4,0,0)[SAssignNew(TravelHint,STextBlock).Font(ForestUI::FinderFont(11)).ColorAndOpacity(ForestUI::Ink).AutoWrapText(true)];
 TSharedRef<SWidget> Travel=ForestNarrativePanel::Content(TravelHeader,TravelProse,TravelFooter);
 auto Toggle=FOnClicked::CreateLambda([this](){if(Manager.IsValid())Manager->ToggleHistory();return FReply::Handled();});
 TSharedRef<SWidget> HistoryPanel=SNew(SVerticalBox)
  +SVerticalBox::Slot().FillHeight(1).Padding(0,12)
   [SAssignNew(HistoryScroll,SScrollBox)+SScrollBox::Slot()
    [SAssignNew(HistoryText,STextBlock).Font(ForestUI::Font(15)).ColorAndOpacity(ForestUI::Ink).AutoWrapText(true)]]
  +SVerticalBox::Slot().AutoHeight()
   [SNew(SHorizontalBox)
    +SHorizontalBox::Slot().AutoWidth()[Secondary(*ForestLanguage::Pick(TEXT("返回  Tab"),TEXT("Back  Tab")),Toggle)]
    +SHorizontalBox::Slot().AutoWidth().Padding(8,0)[Secondary(*ForestLanguage::Pick(TEXT("最近一轮"),TEXT("Latest")),FOnClicked::CreateLambda([this](){HistoryScroll->ScrollToEnd();return FReply::Handled();}))]];
 static_assert(UE_ARRAY_COUNT(TopicLabels)==ForestMessenger::TopicCount);
 SAssignNew(TopicList,SVerticalBox).Visibility(EVisibility::Collapsed);
 for(int32 I=0;I<ForestMessenger::TopicCount;++I)
 {
  TopicList->AddSlot().AutoHeight().Padding(0,5,0,0)
   [SNew(SButton).ButtonStyle(&ForestTheme::SecondaryButton()).ContentPadding(FMargin(12,6))
    .HAlign(HAlign_Fill).OnClicked_Lambda([this,I](){LessonClicked(I);return FReply::Handled();})
    [SAssignNew(TopicLabels[I],STextBlock).Font(ForestUI::Font(14)).ColorAndOpacity(ForestUI::Ink).AutoWrapText(true)]];
 }
 TSharedRef<SWidget> DialoguePanel=SNew(SVerticalBox)
  +SVerticalBox::Slot().FillHeight(1).Padding(0,12,0,10)
   [SAssignNew(Scroll,SScrollBox)
    +SScrollBox::Slot()[SAssignNew(LessonLeadIn,STextBlock).Font(ForestUI::Font(14)).ColorAndOpacity(ForestUI::Muted).AutoWrapText(true).Margin(FMargin(0,0,0,8))]
    +SScrollBox::Slot()[SAssignNew(Message,STextBlock).Font(ForestUI::Font(15)).ColorAndOpacity(ForestUI::Ink).AutoWrapText(true)]
    +SScrollBox::Slot()[SAssignNew(LessonHint,STextBlock).Font(ForestUI::Font(13)).ColorAndOpacity(ForestUI::Muted).AutoWrapText(true).Margin(FMargin(0,10,0,0))]
    +SScrollBox::Slot()[TopicList.ToSharedRef()]]
  +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,10)
   [SNew(SVerticalBox)
    +SVerticalBox::Slot().AutoHeight()
     [SAssignNew(LessonButton,SButton).Visibility(EVisibility::Collapsed).ButtonStyle(&ForestTheme::PrimaryButton())
      .ContentPadding(FMargin(14,8)).OnClicked_Lambda([this](){LessonClicked();return FReply::Handled();})
      [SAssignNew(LessonText,STextBlock).AutoWrapText(true).Font(ForestUI::Font(14)).ColorAndOpacity(ForestTheme::OnMoss)]]
    +SVerticalBox::Slot().AutoHeight()
     [SAssignNew(Input,SEditableTextBox).Style(&ForestTheme::InputStyle()).HintText(FText::FromString(ForestLanguage::Display(ForestLanguage::Translate(TEXT("写下想说的话……"))))).Font(ForestUI::Font(14))
    .OnTextCommitted_Lambda([this](const FText&,ETextCommit::Type Method){if(Method==ETextCommit::OnEnter)SendClicked();})]]
  +SVerticalBox::Slot().AutoHeight()
   [SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly).HAlign(HAlign_Left)
    [SNew(SHorizontalBox)
     +SHorizontalBox::Slot().AutoWidth()
      [SAssignNew(Send,SButton).Tag(TEXT("NpcDialogueSend")).ButtonStyle(&ForestTheme::PrimaryButton()).ContentPadding(FMargin(12,5)).OnClicked_Lambda([this](){SendClicked();return FReply::Handled();})
       [SNew(STextBlock).Text(FText::FromString(ForestLanguage::Pick(TEXT("发送  Enter"),TEXT("Send  Enter")))).Font(ForestUI::Font(12)).ColorAndOpacity(ForestTheme::OnMoss)]]
     +SHorizontalBox::Slot().AutoWidth().Padding(8,0)
      [SAssignNew(Present,SButton).ButtonStyle(&ForestTheme::SecondaryButton()).ContentPadding(FMargin(12,5)).ToolTipText(FText::FromString(ForestLanguage::Pick(TEXT("只展示，不交付物品"),TEXT("Show an item without giving it away."))))
       .IsEnabled_Lambda([this](){return Send.IsValid() && Send->IsEnabled();}).OnClicked_Lambda([this](){if(Manager.IsValid())Manager->OpenItemPresentation();return FReply::Handled();})
       [SNew(STextBlock).Text(FText::FromString(ForestLanguage::Pick(TEXT("展示物品"),TEXT("Show item")))).Font(ForestUI::Font(12)).ColorAndOpacity(ForestUI::Ink)]]
     +SHorizontalBox::Slot().AutoWidth().Padding(0,0,8,0)
      [SNew(SButton).Tag(TEXT("NpcDialogueHistory")).ButtonStyle(&ForestTheme::SecondaryButton()).ContentPadding(FMargin(12,5)).OnClicked(Toggle)
       [SNew(STextBlock).Text(FText::FromString(ForestLanguage::Pick(TEXT("回看  Tab"),TEXT("History  Tab")))).Font(ForestUI::Font(12)).ColorAndOpacity(ForestUI::Ink)]]
     +SHorizontalBox::Slot().AutoWidth()
      [SNew(SButton).ButtonStyle(&ForestTheme::SecondaryButton()).ContentPadding(FMargin(12,5)).OnClicked_Lambda([this](){CloseClicked();return FReply::Handled();})
       [SNew(STextBlock).Text(FText::FromString(ForestLanguage::Pick(TEXT("结束交谈  Esc"),TEXT("Leave  Esc")))).Font(ForestUI::Font(12)).ColorAndOpacity(ForestUI::Ink)]]]];
 TSharedRef<SOverlay> Built=SNew(SOverlay)
  +SOverlay::Slot().Padding(FMargin(24))
   [SAssignNew(AdaptivePanel,SBox).HAlign(HAlign_Center).VAlign(VAlign_Bottom)
    [SAssignNew(PanelFrame,SBox).WidthOverride(616)
     [SNew(SForestSlip).Padding(FMargin(28,26,28,30))
      [SNew(SVerticalBox)
       +SVerticalBox::Slot().AutoHeight()[SAssignNew(Title,STextBlock).Font_Lambda([this](){return bFinderVisible?ForestUI::FinderFont(21):ForestUI::Font(21);}).ColorAndOpacity(ForestUI::Ink).AutoWrapText(true)]
       +SVerticalBox::Slot().AutoHeight().Padding(0,8,0,0)[SAssignNew(Subtitle,STextBlock).Font(ForestUI::FinderFont(11)).ColorAndOpacity(ForestUI::Muted).AutoWrapText(true)]
       +SVerticalBox::Slot().FillHeight(1)[SAssignNew(Switcher,SWidgetSwitcher)
        +SWidgetSwitcher::Slot()[SNullWidget::NullWidget]
        +SWidgetSwitcher::Slot()[DialoguePanel]
        +SWidgetSwitcher::Slot()[Selection]
        +SWidgetSwitcher::Slot()[Confirmation]
        +SWidgetSwitcher::Slot()[Travel]
        +SWidgetSwitcher::Slot()[HistoryPanel]]
       +SVerticalBox::Slot().AutoHeight().Padding(0,12,0,0)[SAssignNew(Prompt,STextBlock).Font_Lambda([this](){return bFinderVisible?ForestUI::FinderFont(10):ForestUI::Font(10);}).ColorAndOpacity(ForestUI::Muted).AutoWrapText(true)]]]]];
 Root=Built;HidePanel();return Built;
}
void UForestNPCInteractionWidget::NativeTick(const FGeometry& Geometry,float DeltaTime)
{
 Super::NativeTick(Geometry,DeltaTime);if(!PanelFrame.IsValid())return;
 const FVector2D Size=Geometry.GetLocalSize();if(Size.X<=0 || Size.Y<=0)return;
 const float Limit=Panel==EPanel::Confirming?816.f:Panel==EPanel::Selecting?674.f:Panel==EPanel::Travelling?560.f:616.f;
 LayoutWidth=FMath::Max(1.f,FMath::Min(Limit,static_cast<float>(Size.X)-48.f));PanelFrame->SetWidthOverride(LayoutWidth);
 const float Height=Panel==EPanel::History?660.f:Panel==EPanel::Travelling?334.f:Panel==EPanel::Confirming?524.f:Panel==EPanel::Selecting?430.f:408.f;
 const float Available=FMath::Max(1.f,FMath::Min(Height,static_cast<float>(Size.Y)-48.f));
 // Let short conversations hug their content. Only the transcript scrolls at the cap.
 PanelFrame->SetMaxDesiredHeight(Panel==EPanel::Conversation?FOptionalSize(Available):FOptionalSize());
 PanelFrame->SetHeightOverride(Panel==EPanel::Notice || Panel==EPanel::Conversation?FOptionalSize():FOptionalSize(Available));
}
void UForestNPCInteractionWidget::HidePanel()
{
 // An idle interaction must not draw a paper background or lay out a notice.
 if(!Root.IsValid() || Root->GetVisibility()==EVisibility::Collapsed)return;
 Panel=EPanel::Notice;
 bFinderVisible=false;
 Root->SetVisibility(EVisibility::Collapsed);
}
void UForestNPCInteractionWidget::ShowFinderNotice(const FString& Hint)
{
 if(!Title.IsValid() || Hint.IsEmpty()){HidePanel();return;}
 SetPanel(EPanel::Notice);
 Title->SetVisibility(EVisibility::Collapsed);
 Prompt->SetText(FText::FromString(ForestLanguage::Display(Hint)));
}
void UForestNPCInteractionWidget::ShowConversation(const FString& Name,const FString& Body,const FString& Status,bool Waiting)
{
 if(!Title.IsValid())return;bPresentingItem=false;SetPanel(EPanel::Conversation);
 const auto* Dialogue=GetGameInstance()?GetGameInstance()->GetSubsystem<UForestNPCDialogueSubsystem>():nullptr;
 const bool Menu=Dialogue && Dialogue->ShowsMessengerTopics();
 const FString Heading=Dialogue?Dialogue->MessengerHeading():FString();
 Title->SetText(FText::FromString(Heading.IsEmpty()?Name:Name+TEXT("   ·   ")+Heading));
 TopicList->SetVisibility(Menu?EVisibility::Visible:EVisibility::Collapsed);
 if(Menu)for(int32 I=0;I<ForestMessenger::TopicCount;++I)
  TopicLabels[I]->SetText(FText::FromString(Dialogue->MessengerTopicLabel(I)));
 auto ShowText=[](const TSharedPtr<STextBlock>& Field,const FString& Line)
 {
  Field->SetText(FText::FromString(Line));
  Field->SetVisibility(Line.IsEmpty()?EVisibility::Collapsed:EVisibility::HitTestInvisible);
 };
 ShowText(LessonLeadIn,Dialogue?Dialogue->MessengerLeadIn():FString());
 ShowText(Message,Body.IsEmpty() && !Menu?FString::Format(*ForestLanguage::Pick(TEXT("你叫住了 {0}。"),TEXT("You call out to {0}.")),{Name}):Body);
 ShowText(LessonHint,Dialogue?Dialogue->MessengerHint():FString());
 FString TaskHint;if(Dialogue)if(auto* A=GetWorld()->GetSubsystem<UForestAlchemy>())TaskHint=A->TaskStatusForNpc(Dialogue->GetActiveNpcId());
 const bool Routine=Status==TEXT("可以交谈") || Status==TEXT("输入内容，按 Enter 发送") || Status==TEXT("Enter 发送 · Esc 结束") || Status.StartsWith(TEXT("Fawnia 找到了你"));
 const FString Note=Routine?TaskHint:Waiting?ForestLanguage::Pick(TEXT("……"),TEXT("…")):ForestLanguage::Display(Status);
 Prompt->SetText(FText::FromString(Note));
 Prompt->SetVisibility(Note.IsEmpty()?EVisibility::Collapsed:EVisibility::HitTestInvisible);
 const FString Question=Dialogue?Dialogue->MessengerQuestion():FString();
 const bool Guided=Menu || !Question.IsEmpty();
 LessonText->SetText(FText::FromString(Question));
 LessonButton->SetVisibility(!Question.IsEmpty()?EVisibility::Visible:EVisibility::Collapsed);
 const EVisibility Free=Guided?EVisibility::Collapsed:EVisibility::Visible;
 Input->SetVisibility(Free);Send->SetVisibility(Free);Present->SetVisibility(Free);
 Input->SetEnabled(!Waiting && !Guided);Send->SetEnabled(!Waiting && !Guided);Scroll->ScrollToStart();
}
void UForestNPCInteractionWidget::ShowHistory(const FString& Name,const FString& Body)
{
 const bool Opening=!IsReadingHistory();
 SetPanel(EPanel::History);
 Title->SetText(FText::FromString(Name+ForestLanguage::Pick(TEXT(" · 对话记录"),TEXT(" · History"))));
 HistoryText->SetText(FText::FromString(Body.IsEmpty()?ForestLanguage::Pick(TEXT("还没有对话记录。"),TEXT("No messages yet.")):Body));
 if(Opening)HistoryScroll->ScrollToEnd();
}
void UForestNPCInteractionWidget::ShowFinderSelection()
{
 if(!Title.IsValid())return;SetPanel(EPanel::Selecting);SelectedFinderPersona=NAME_None;SelectedFee.Reset();
 Title->SetText(FText::FromString(ForestLanguage::Display(ForestLanguage::Translate(TEXT("想去见谁？")))));Subtitle->SetText(FText::FromString(ForestLanguage::Display(ForestLanguage::Translate(TEXT("选一位同伴，再交出一件随身小物，让它为你带路。")))));
 SetKeyboardFocus();
}
void UForestNPCInteractionWidget::ShowFinderConfirmation(const FString& CharacterName,const TArray<FString>& Items)
{
 if(!Title.IsValid())return;DisplayPortraitPersona=ForestNPCPortraits::CanonicalId(FName(*CharacterName));bPresentingItem=false;SetPanel(EPanel::Confirming);SelectedFee.Reset();FinderGrid->ClearChildren();
 Title->SetText(FText::FromString(ForestLanguage::Display(ForestLanguage::Translate(TEXT("让一件小物为你带路")))));Subtitle->SetText(FText::FromString(ForestLanguage::Display(ForestLanguage::Translate(TEXT("从背包中选一件。确认启程后，将消耗其中 1 个。")))));
 FinderTargetName->SetText(FText::FromString(ForestLanguage::Display(CharacterName+(CharacterName==TEXT("Natta")?ForestLanguage::Translate(TEXT(" · 铁匠")):CharacterName==TEXT("Fawnia")?ForestLanguage::Translate(TEXT(" · 传信人")):ForestLanguage::Translate(TEXT(" · 小说家"))))));ShowSelectedFee(TEXT(""));
 for(const FString& Key:Items)
 {
  const auto View=ForestUI::ReadItem(GetWorld(),Key);
  FinderGrid->AddSlot()[SNew(SBox).WidthOverride_Lambda([this](){return FMath::Max(1.f,FMath::Min(174.f,(LayoutWidth<656.f?LayoutWidth-100.f:(LayoutWidth-112.f)*.55f-12.f)*.5f));}).HeightOverride(148)
   [SNew(SButton).ButtonStyle(&ForestTheme::SecondaryButton()).ContentPadding(FMargin(8,7))
    .ButtonColorAndOpacity_Lambda([this,Key](){return SelectedFee==Key?ForestTheme::SelectedPaper:FLinearColor::White;})
    .OnClicked_Lambda([this,Key](){if(Manager.IsValid())Manager->SelectFeeItem(Key);return FReply::Handled();})
    [SNew(SVerticalBox)
     +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ForestTheme::ItemIcon(View.Icon,View.Points,54)]
     +SVerticalBox::Slot().FillHeight(1).VAlign(VAlign_Center)[SNew(STextBlock).Text(FText::FromString(ForestLanguage::Display(View.Name))).Font(ForestUI::FinderFont(12)).ColorAndOpacity(ForestUI::Ink).AutoWrapText(true).Justification(ETextJustify::Center)]
     +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[SNew(STextBlock).Text(FText::FromString(ForestLanguage::Display(View.Attribute+(View.Count>0?FString::Format(ForestLanguage::Translate(TEXT(" · 持有{0}个")),{View.Count}):ForestLanguage::Translate(TEXT(" · 可交付1个")))))).Font(ForestUI::FinderFont(9)).ColorAndOpacity(ForestUI::Muted).AutoWrapText(true)]]]];
 }
 if(Items.IsEmpty())FinderItemDescription->SetText(FText::FromString(ForestLanguage::Display(ForestLanguage::Translate(TEXT("背包里还没有可交付的物品。采集一些小物后，再来寻找同伴吧。")))));
 SetKeyboardFocus();
}
void UForestNPCInteractionWidget::ShowSelectedFee(const FString& FeeItem)
{
 if(!FinderFee.IsValid())return;SelectedFee=FeeItem;FinderConfirm->SetEnabled(!FeeItem.IsEmpty());
 if(FeeItem.IsEmpty())
 {
  FinderItemName->SetText(FText::FromString(ForestLanguage::Display(ForestLanguage::Translate(TEXT("选择一件小物")))));FinderItemAttribute->SetText(FText::GetEmpty());
  FinderItemDescription->SetText(FText::GetEmpty());FinderFee->SetText(FText::GetEmpty());return;
 }
 const auto View=ForestUI::ReadItem(GetWorld(),FeeItem);
 FinderItemName->SetText(FText::FromString(ForestLanguage::Display(View.Name)));FinderItemAttribute->SetText(FText::FromString(ForestLanguage::Display(View.Attribute)));FinderItemDescription->SetText(FText::FromString(ForestLanguage::Display(View.Description)));
 FinderFee->SetText(FText::FromString(ForestLanguage::Display(bPresentingItem?FString():FString::Format(ForestLanguage::Translate(TEXT("本次交付：{0} ×1")),{*View.Name}))));
}
void UForestNPCInteractionWidget::ShowTravel(const FString& CharacterName,const FString& FeeItem,const FString& Story,bool Arrived)
{
 if(!TravelTarget.IsValid())return;
 if(Panel==EPanel::Travelling && LastTravelTarget==CharacterName && LastTravelFee==FeeItem && LastTravelStory==Story && bLastTravelArrived==Arrived)return;
 bLastTravelArrived=Arrived;
 TravelHint->SetText(FText::FromString(Arrived?ForestLanguage::Pick(TEXT("E  直接交谈     Esc  离开"),TEXT("E  Talk now     Esc  Leave")):
  ForestLanguage::Pick(TEXT("WASD / Esc  停止跟随"),TEXT("WASD / Esc  Stop following"))));
 LastTravelTarget=CharacterName;LastTravelFee=FeeItem;LastTravelStory=Story;DisplayPortraitPersona=ForestNPCPortraits::CanonicalId(FName(*CharacterName));SetPanel(EPanel::Travelling);
 TravelTarget->SetText(FText::FromString(Arrived?CharacterName:FString::Format(*ForestLanguage::Pick(TEXT("去见 {0}"),TEXT("Find {0}")),{CharacterName})));
 TravelStory->SetText(FText::FromString(Story.IsEmpty()?
  (Arrived?ForestLanguage::Pick(TEXT("掌心还留着一点引路的魔法……"),TEXT("A trace of the guiding spell lingers in your palm…")):
   ForestLanguage::Pick(TEXT("小物轻轻一颤，正为你辨认林间的方向……"),TEXT("The keepsake stirs, feeling out a path through the trees…"))):Story));
 TravelFee->SetText(FText::FromString(ForestLanguage::Display(FString::Format(ForestLanguage::Translate(TEXT("已交付　{0} ×1")),{*ForestUI::ReadItem(GetWorld(),FeeItem).Name}))));
}
void UForestNPCInteractionWidget::LessonClicked(int32 Choice)
{
 if(auto* D=GetGameInstance()->GetSubsystem<UForestNPCDialogueSubsystem>())D->AdvanceMessengerLesson(Choice);
}
void UForestNPCInteractionWidget::FocusInput(){if((TopicList && TopicList->GetVisibility()==EVisibility::Visible) || (LessonButton && LessonButton->GetVisibility()==EVisibility::Visible)){SetKeyboardFocus();return;}if(Input.IsValid() && Input->IsEnabled())FSlateApplication::Get().SetKeyboardFocus(Input,EFocusCause::SetDirectly);}
void UForestNPCInteractionWidget::SendClicked(){if(Manager.IsValid() && Input && Manager->SubmitDialogueText(Input->GetText().ToString()))Input->SetText(FText::GetEmpty());FocusInput();}
void UForestNPCInteractionWidget::CloseClicked(){if(Manager.IsValid())Manager->FinishInteraction();}
void UForestNPCInteractionWidget::FindNovelistClicked(){if(Manager.IsValid())Manager->SelectNpcForFinding(TEXT("forest_witch"));}
void UForestNPCInteractionWidget::FindBlacksmithClicked(){if(Manager.IsValid())Manager->SelectNpcForFinding(TEXT("natta"));}
void UForestNPCInteractionWidget::FindMessengerClicked(){if(Manager.IsValid())Manager->SelectNpcForFinding(TEXT("fawnia"));}
void UForestNPCInteractionWidget::FinderConfirmClicked(){if(Manager.IsValid()){if(bPresentingItem)Manager->ConfirmItemPresentation();else Manager->ConfirmNpcFinding();}}
void UForestNPCInteractionWidget::FinderCancelClicked(){if(Manager.IsValid()){if(bPresentingItem)Manager->CancelItemPresentation();else Manager->CancelNpcFinder();}}
FReply UForestNPCInteractionWidget::NativeOnPreviewKeyDown(const FGeometry& Geometry,const FKeyEvent& Event)
{
 if(Panel==EPanel::Conversation && TopicList && TopicList->GetVisibility()==EVisibility::Visible)
 {
  const int32 Choice=Event.GetKey()==EKeys::One?0:Event.GetKey()==EKeys::Two?1:Event.GetKey()==EKeys::Three?2:INDEX_NONE;
  if(Choice!=INDEX_NONE)
  {
   if(!Event.IsRepeat())LessonClicked(Choice);
   return FReply::Handled();
  }
 }
 if(Panel==EPanel::Conversation && LessonButton && LessonButton->GetVisibility()==EVisibility::Visible &&
    (Event.GetKey()==EKeys::Enter || Event.GetKey()==EKeys::SpaceBar))
 {
  if(!Event.IsRepeat())LessonClicked();
  return FReply::Handled();
 }
 const bool Tab=Event.GetKey()==EKeys::Tab && !Event.IsShiftDown() && !Event.IsCommandDown() && !Event.IsControlDown() && !Event.IsAltDown();
 if((Tab && (Panel==EPanel::Conversation || IsReadingHistory())) || (Event.GetKey()==EKeys::Escape && IsReadingHistory()))
 {
  if(!Event.IsRepeat() && Manager.IsValid())Manager->ToggleHistory();
  return FReply::Handled();
 }
 if(Event.GetKey()==EKeys::Escape){if(!Event.IsRepeat()){if(bFinderVisible)FinderCancelClicked();else CloseClicked();}return FReply::Handled();}
 return Super::NativeOnPreviewKeyDown(Geometry,Event);
}
AForestNPCInteraction::AForestNPCInteraction(){PrimaryActorTick.bCanEverTick=true;SetActorEnableCollision(false);InputPriority=100;}
FString AForestNPCInteraction::NearbyTalkHint() const
{
 if(!Nearby.IsValid() || IsDialogueOpen() || IsFinderActive())return FString();
 return ForestLanguage::Pick(TEXT("E 与角色交谈 · "),TEXT("E Talk to "))+CharacterName(Nearby.Get());
}
FString AForestNPCInteraction::CharacterName(const ACharacter* C) const
{const FString Name=GetNameSafe(C);return Name.Contains(TEXT("Natta"))?TEXT("Natta"):Name.Contains(TEXT("Fawnia"))?TEXT("Fawnia"):TEXT("Morganna");}
FName AForestNPCInteraction::PersonaId(const ACharacter* C) const
{const FString Name=GetNameSafe(C);if(Name.Contains(TEXT("Natta")))return TEXT("natta");if(Name.Contains(TEXT("Fawnia")))return TEXT("fawnia");if(Name.Contains(TEXT("NPC_WanderTest")) || Name.Contains(TEXT("KindWitch")))return TEXT("forest_witch");return NAME_None;}
bool AForestNPCInteraction::CanReach(ACharacter* C) const
{
 auto* PC=Player.Get();if(!PC || !PC->GetPawn() || !C || PC->GetViewTarget()!=PC->GetPawn())return false;
 if(FVector::Dist(PC->GetPawn()->GetActorLocation(),C->GetActorLocation())>InteractionRange)return false;
 FCollisionQueryParams Params(SCENE_QUERY_STAT(ForestEncounterVisibility),false);Params.AddIgnoredActor(PC->GetPawn());Params.AddIgnoredActor(C);
 FHitResult Hit;return !GetWorld()->LineTraceSingleByChannel(Hit,PC->GetPawn()->GetActorLocation()+FVector(0,0,40),C->GetActorLocation()+FVector(0,0,40),ECC_Camera,Params);
}
bool AForestNPCInteraction::TryInteractWith(ACharacter* C)
{return OpenInteraction(C,Dialogue && C && PersonaId(C)==TEXT("fawnia") && Dialogue->IsFirstDayMessengerTutorialPending());}
void AForestNPCInteraction::OpenNpcFinder()
{
 if(auto* Book=GetWorld()->GetSubsystem<UForestElementCodex>();Book && Book->IsOpen())return;
 auto* PC=Player.Get();if(!PC || !PC->GetPawn() || Active.IsValid() || FinderStage==EFinderStage::Travelling || !Widget)return;
 if(auto* Messenger=TutorialMessenger.Get())if(auto* AI=Cast<AForestRoadAIController>(Messenger->GetController()))AI->CancelPlayerApproach();
 TutorialMessenger.Reset();bTutorialSearchIssued=false;FinderStage=EFinderStage::Selecting;PendingFinderPersona=NAME_None;PendingFeeItem.Reset();
 bFinderPreviousMouse=PC->bShowMouseCursor;PC->bShowMouseCursor=true;FInputModeUIOnly Mode;Mode.SetWidgetToFocus(Widget->TakeWidget());Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);PC->SetInputMode(Mode);Widget->ShowFinderSelection();
}
void AForestNPCInteraction::ToggleNpcFinder()
{if(FinderStage==EFinderStage::Selecting || FinderStage==EFinderStage::Confirming)CancelNpcFinder();else OpenNpcFinder();}
void AForestNPCInteraction::CloseNpcFinderMenu()
{
 if(auto* PC=Player.Get()){PC->bShowMouseCursor=bFinderPreviousMouse;PC->SetInputMode(FInputModeGameOnly());}
 PendingFinderPersona=NAME_None;PendingFeeItem.Reset();
}
void AForestNPCInteraction::CancelNpcFinder()
{
 if(FinderStage==EFinderStage::Travelling){StopNpcFinder(ForestLanguage::Translate(TEXT("已取消寻找；交付的物品不会退回。")),false);return;}
 if(FinderStage==EFinderStage::Confirming){FinderStage=EFinderStage::Selecting;PendingFinderPersona=NAME_None;PendingFeeItem.Reset();if(Widget)Widget->ShowFinderSelection();return;}
 FinderStage=EFinderStage::Closed;CloseNpcFinderMenu();if(Widget)Widget->HidePanel();
}
ACharacter* AForestNPCInteraction::FindCharacterByPersona(const FName Persona) const
{for(TActorIterator<ACharacter> It(GetWorld());It;++It)if(!Persona.IsNone() && PersonaId(*It)==Persona)return *It;return nullptr;}
TArray<FString> AForestNPCInteraction::GetFeeItems() const
{
 TArray<FString> Items;const auto* PC=Player.Get();APawn* Pawn=nullptr;if(PC)Pawn=PC->GetPawn();if(!Pawn)return Items;
 auto* Map=FindFProperty<FMapProperty>(Pawn->GetClass(),TEXT("Backpack"));auto* Key=Map?CastField<FStrProperty>(Map->KeyProp):nullptr;auto* Value=Map?CastField<FIntProperty>(Map->ValueProp):nullptr;if(!Key || !Value)return Items;
 FScriptMapHelper Helper(Map,Map->ContainerPtrToValuePtr<void>(Pawn));for(int32 I=0;I<Helper.GetMaxIndex();++I)if(Helper.IsValidIndex(I) && Value->GetPropertyValue(Helper.GetValuePtr(I))>0)Items.Add(Key->GetPropertyValue(Helper.GetKeyPtr(I)));Items.Sort();return Items;
}
void AForestNPCInteraction::RebuildBackpackList() const
{
 const auto* PC=Player.Get();APawn* Pawn=nullptr;if(PC)Pawn=PC->GetPawn();if(!Pawn)return;
 auto* Map=FindFProperty<FMapProperty>(Pawn->GetClass(),TEXT("Backpack"));auto* Key=Map?CastField<FStrProperty>(Map->KeyProp):nullptr;auto* Value=Map?CastField<FIntProperty>(Map->ValueProp):nullptr;auto* List=FindFProperty<FStrProperty>(Pawn->GetClass(),TEXT("BackpackList"));if(!Map || !Key || !Value || !List)return;
 FScriptMapHelper Helper(Map,Map->ContainerPtrToValuePtr<void>(Pawn));TArray<FString> Lines;
 for(int32 I=0;I<Helper.GetMaxIndex();++I)if(Helper.IsValidIndex(I)){const int32 Count=Value->GetPropertyValue(Helper.GetValuePtr(I));if(Count>0)Lines.Add(FString::Printf(TEXT("%s × %d"),*Key->GetPropertyValue(Helper.GetKeyPtr(I)),Count));}
 Lines.Sort();List->SetPropertyValue_InContainer(Pawn,FString::Join(Lines,TEXT("\n")));if(auto* Refresh=Pawn->FindFunction(TEXT("RefreshHUD")))Pawn->ProcessEvent(Refresh,nullptr);
}
bool AForestNPCInteraction::ConsumeFeeItem(const FString& Item)
{
 const auto* PC=Player.Get();APawn* Pawn=nullptr;if(PC)Pawn=PC->GetPawn();if(!Pawn || Item.IsEmpty())return false;
 auto* Map=FindFProperty<FMapProperty>(Pawn->GetClass(),TEXT("Backpack"));auto* Key=Map?CastField<FStrProperty>(Map->KeyProp):nullptr;auto* Value=Map?CastField<FIntProperty>(Map->ValueProp):nullptr;if(!Map || !Key || !Value)return false;
 FScriptMapHelper Helper(Map,Map->ContainerPtrToValuePtr<void>(Pawn));
 for(int32 I=0;I<Helper.GetMaxIndex();++I)if(Helper.IsValidIndex(I) && Key->GetPropertyValue(Helper.GetKeyPtr(I))==Item){const int32 Count=Value->GetPropertyValue(Helper.GetValuePtr(I));if(Count<=0)return false;if(Count==1){Helper.RemoveAt(I);Helper.Rehash();}else Value->SetPropertyValue(Helper.GetValuePtr(I),Count-1);RebuildBackpackList();return true;}
 return false;
}
void AForestNPCInteraction::RefundFeeItem(const FString& Item)
{
 const auto* PC=Player.Get();APawn* Pawn=nullptr;if(PC)Pawn=PC->GetPawn();if(!Pawn || Item.IsEmpty())return;
 auto* Map=FindFProperty<FMapProperty>(Pawn->GetClass(),TEXT("Backpack"));auto* Key=Map?CastField<FStrProperty>(Map->KeyProp):nullptr;auto* Value=Map?CastField<FIntProperty>(Map->ValueProp):nullptr;if(!Map || !Key || !Value)return;
 FScriptMapHelper Helper(Map,Map->ContainerPtrToValuePtr<void>(Pawn));
 for(int32 I=0;I<Helper.GetMaxIndex();++I)if(Helper.IsValidIndex(I) && Key->GetPropertyValue(Helper.GetKeyPtr(I))==Item){Value->SetPropertyValue(Helper.GetValuePtr(I),Value->GetPropertyValue(Helper.GetValuePtr(I))+1);RebuildBackpackList();return;}
 int32 One=1;FString NewKey=Item;Helper.AddPair(&NewKey,&One);RebuildBackpackList();
}
bool AForestNPCInteraction::HasCompletePathTo(ACharacter* Character) const
{
 const auto* PC=Player.Get();APawn* Pawn=nullptr;if(PC)Pawn=PC->GetPawn();if(!Pawn || !Character)return false;
 const auto* Path=UNavigationSystemV1::FindPathToActorSynchronously(GetWorld(),Pawn->GetActorLocation(),Character,InteractionRange*0.7f,Pawn);return Path && Path->IsValid() && !Path->IsPartial() && Path->PathPoints.Num()>1;
}
void AForestNPCInteraction::RequestTravelNarrative(const FString& ConsumedItem,ACharacter* Target)
{
 TravelTiming={};TravelNarrativeText.Reset();TravelFallback.Reset();ActiveTravelNarrativeRequestId=0;
 auto* Narrative=GetGameInstance()?GetGameInstance()->GetSubsystem<UForestTravelNarrativeSubsystem>():nullptr;if(!Narrative || !Target)return;
 TravelTiming.Start(GetWorld()->GetTimeSeconds());
 FForestTravelNarrativeInput Input;Input.RequestId=NextTravelNarrativeRequestId++;Input.ConsumedItemId=ConsumedItem;Input.ConsumedItemName=ConsumedItem;Input.TargetNpcId=PersonaId(Target);Input.TargetNpcName=CharacterName(Target);
 FForestMagicItem MagicItem;
 if(auto* Harvest=GetWorld()->GetSubsystem<UForestHarvestMagic>(); Harvest && Harvest->FindItem(ConsumedItem,MagicItem))
 {Input.ConsumedItemId=MagicItem.Id;Input.ConsumedItemName=MagicItem.Name;Input.ConsumedItemDescription=MagicItem.Description;Input.bHasElementValue=true;Input.Element=MagicItem.Element;Input.PipValue=MagicItem.PipValue;Input.Value=MagicItem.Value;Input.bUsesPlaceholderValue=false;Input.ValueSource=TEXT("harvest_snapshot");}
 else if(auto* Daily=GetGameInstance()->GetSubsystem<UDailyMushroomSubsystem>())
 {
  FDailyMushroomCardRow Row;if(Daily->GetDailyMushroom(FName(*ConsumedItem),Row)){Input.bHasElementValue=true;Input.Element=Row.Element;Input.PipValue=Row.PipValue;Input.Value=Row.Value;Input.ValueSource=TEXT("current_day_mushroom_table_placeholder");}
 }
 ActiveTravelNarrativeRequestId=Input.RequestId;const auto Fallback=Narrative->BuildFallback(Input);EmergentTravelItemName=Fallback.EmergentItemName;TravelFallback=Fallback.ShortNarrative;
 FForestTravelNarrativeCompletion Completion;Completion.BindDynamic(this,&AForestNPCInteraction::HandleTravelNarrative);Narrative->GenerateTravelNarrative(Input,Completion);
}
void AForestNPCInteraction::HandleTravelNarrative(const FForestTravelNarrativeResult& Result)
{
 if(!GetWorld() || FinderStage!=EFinderStage::Travelling || Result.RequestId!=ActiveTravelNarrativeRequestId ||
    !TravelTiming.Accept(GetWorld()->GetTimeSeconds()) || !TravelNarrativeText.IsEmpty())return;
 EmergentTravelItemName=Result.EmergentItemName;
 TravelNarrativeText=Result.ShortNarrative.IsEmpty()?TravelFallback:Result.ShortNarrative;
}
void AForestNPCInteraction::SelectNpcForFinding(const FName Persona)
{
 if(FinderStage!=EFinderStage::Selecting && FinderStage!=EFinderStage::Confirming)return;PendingFinderPersona=Persona;PendingFeeItem.Reset();FinderStage=EFinderStage::Confirming;
 if(Widget){auto* Character=FindCharacterByPersona(Persona);Widget->ShowFinderConfirmation(Character?CharacterName(Character):(Persona==TEXT("natta")?TEXT("Natta"):Persona==TEXT("fawnia")?TEXT("Fawnia"):TEXT("Morganna")),GetFeeItems());}
}
void AForestNPCInteraction::SelectFeeItem(const FString& Item)
{
 if(FinderStage!=EFinderStage::Confirming && !bItemPresentationOpen)return;PendingFeeItem=GetFeeItems().Contains(Item)?Item:FString();if(Widget)Widget->ShowSelectedFee(PendingFeeItem);
}
void AForestNPCInteraction::ConfirmNpcFinding()
{
 if(FinderStage!=EFinderStage::Confirming || PendingFeeItem.IsEmpty())return;auto* Target=FindCharacterByPersona(PendingFinderPersona);
 if(!Target){FinderStage=EFinderStage::Closed;CloseNpcFinderMenu();FinderNotice=ForestLanguage::Translate(TEXT("这位 NPC 当前不在场景中，没有扣除物品。"));FinderNoticeUntil=GetWorld()->GetTimeSeconds()+4;if(Widget)Widget->ShowFinderNotice(FinderNotice);return;}
 if(!CanReach(Target) && !HasCompletePathTo(Target)){FinderStage=EFinderStage::Closed;CloseNpcFinderMenu();FinderNotice=ForestLanguage::Translate(TEXT("目前没有可到达这位 NPC 的完整路线，没有扣除物品。"));FinderNoticeUntil=GetWorld()->GetTimeSeconds()+4;if(Widget)Widget->ShowFinderNotice(FinderNotice);return;}
 const FString Fee=PendingFeeItem;if(!GetFeeItems().Contains(Fee) || !ConsumeFeeItem(Fee)){PendingFeeItem.Reset();if(Widget)Widget->ShowFinderConfirmation(CharacterName(Target),GetFeeItems());return;}
 SpentFeeItem=Fee;FinderTarget=Target;FinderStage=EFinderStage::Travelling;FinderNextMove=0;CloseNpcFinderMenu();if(auto* AI=Cast<AForestRoadAIController>(Target->GetController()))AI->CancelPlayerApproach();RequestTravelNarrative(Fee,Target);UpdateNpcFinder();
}
void AForestNPCInteraction::ReleaseFinderHold()
{
 if(auto* Road=WaitingAtDestination.Get())Road->EndInteraction();
 WaitingAtDestination.Reset();
}
void AForestNPCInteraction::StopNpcFinder(const FString& Notice,const bool bRefundFee)
{
 ReleaseFinderHold();TravelTiming={};TravelFallback.Reset();
 if(auto* PC=Player.Get())PC->StopMovement();if(bRefundFee && !SpentFeeItem.IsEmpty())RefundFeeItem(SpentFeeItem);SpentFeeItem.Reset();FinderTarget.Reset();FinderStage=EFinderStage::Closed;ActiveTravelNarrativeRequestId=0;EmergentTravelItemName.Reset();TravelNarrativeText.Reset();FinderNotice=Notice;FinderNoticeUntil=GetWorld()?GetWorld()->GetTimeSeconds()+4:0;
}
void AForestNPCInteraction::UpdateNpcFinderFacing(const float DeltaTime)
{
 if(FinderStage!=EFinderStage::Travelling)return;
 auto* PC=Player.Get();APawn* Pawn=nullptr;if(PC)Pawn=PC->GetPawn();if(!PC || !Pawn)return;
 // The three-view component owns player yaw and body facing in this map.
 if(Pawn->FindComponentByClass<UForestIsometricPlayer>())return;
 FVector Direction=Pawn->GetVelocity();Direction.Z=0.f;if(Direction.SizeSquared2D()<FMath::Square(8.f))return;
 const float DesiredYaw=Direction.Rotation().Yaw;const float SafeDelta=FMath::Clamp(DeltaTime,0.f,0.1f);
 FRotator PawnTarget=Pawn->GetActorRotation();PawnTarget.Pitch=0.f;PawnTarget.Yaw=DesiredYaw;PawnTarget.Roll=0.f;
 Pawn->SetActorRotation(FMath::RInterpTo(Pawn->GetActorRotation(),PawnTarget,SafeDelta,10.f));
 FRotator ControlTarget=PC->GetControlRotation();ControlTarget.Yaw=DesiredYaw;
 PC->SetControlRotation(FMath::RInterpTo(PC->GetControlRotation(),ControlTarget,SafeDelta,8.f));
}
void AForestNPCInteraction::UpdateNpcFinder()
{
 if(FinderStage!=EFinderStage::Travelling)return;auto* PC=Player.Get();APawn* Pawn=nullptr;if(PC)Pawn=PC->GetPawn();auto* Target=FinderTarget.Get();if(!PC || !Pawn || !Target){StopNpcFinder(ForestLanguage::Translate(TEXT("NPC 已离开，交付的物品已退回。")),true);return;}
 if(PC->WasInputKeyJustPressed(EKeys::W) || PC->WasInputKeyJustPressed(EKeys::A) || PC->WasInputKeyJustPressed(EKeys::S) || PC->WasInputKeyJustPressed(EKeys::D) || PC->WasInputKeyJustPressed(EKeys::Escape)){StopNpcFinder(ForestLanguage::Translate(TEXT("已取消寻找；交付的物品不会退回。")),false);return;}
 const double Now=GetWorld()->GetTimeSeconds();
 const bool Arrived=CanReach(Target);
 if(Arrived)
 {
  PC->StopMovement();
  // Hold the NPC at the meeting point while the player reads. OpenInteraction
  // inherits the reservation without beginning a second interaction.
  if(!WaitingAtDestination.IsValid())
   if(auto* Road=Cast<AForestRoadAIController>(Target->GetController());Road && Road->BeginInteraction(Pawn))
    WaitingAtDestination=Road;
 }
 else
 {
  if(WaitingAtDestination.IsValid())ReleaseFinderHold();
  if(Now>=FinderNextMove)
  {
   if(!HasCompletePathTo(Target)){StopNpcFinder(ForestLanguage::Translate(TEXT("路线中断，交付的物品已退回。")),true);return;}
   UAIBlueprintHelperLibrary::SimpleMoveToActor(PC,Target);FinderNextMove=Now+1;
  }
 }
 if(TravelTiming.Pending)
 {
  if(TravelNarrativeText.IsEmpty() && TravelTiming.Expired(Now))TravelNarrativeText=TravelFallback;
  if(!TravelNarrativeText.IsEmpty())TravelTiming.Publish(Now,TravelNarrativeText.Len(),ForestLanguage::IsEnglish());
 }
 if(Arrived && TravelTiming.CanTalk(Now,PC->WasInputKeyJustPressed(EKeys::E)))
 {
  FinderStage=EFinderStage::Closed;FinderTarget.Reset();SpentFeeItem.Reset();ActiveTravelNarrativeRequestId=0;
  TravelTiming={};TravelFallback.Reset();TravelNarrativeText.Reset();
  if(TryInteractWith(Target))return;
  ReleaseFinderHold();
  FinderNotice=FString::Format(*ForestLanguage::Pick(TEXT("已经找到 {0}。"),TEXT("Found {0}.")),{CharacterName(Target)});
  FinderNoticeUntil=Now+4;if(Widget)Widget->ShowFinderNotice(FinderNotice);return;
 }
 if(Widget)Widget->ShowTravel(CharacterName(Target),SpentFeeItem,TravelNarrativeText,Arrived);
}
bool AForestNPCInteraction::OpenInteraction(ACharacter* C,const bool bFirstDayTutorial)
{
 if(auto* Book=GetWorld()->GetSubsystem<UForestElementCodex>();Book && Book->IsOpen())return false;
 auto* PC=Player.Get();auto* AI=C?Cast<AAIController>(C->GetController()):nullptr;auto* RoadAI=Cast<AForestRoadAIController>(AI);
 if(!PC || Active.IsValid() || !AI || !Dialogue || PersonaId(C).IsNone() || !CanReach(C))return false;
 if(RoadAI)
 {
  if(WaitingAtDestination.Get()==RoadAI && RoadAI->IsInteracting())WaitingAtDestination.Reset();
  else if(!RoadAI->BeginInteraction(PC->GetPawn()))return false;
 }
 else AI->StopMovement();
 Dialogue->SetOfflineTestMode(bOfflineTestMode);const bool Began=bFirstDayTutorial?Dialogue->BeginFirstDayMessengerTutorial():Dialogue->BeginConversation(PersonaId(C));if(!Began){if(RoadAI)RoadAI->EndInteraction();return false;}
 Active=AI;if(auto* Performance=UForestNPCPerformance::Ensure(C))Performance->BeginConversation();PC->SetIgnoreMoveInput(true);PC->SetIgnoreLookInput(true);bLockedMovement=true;bPreviousMouse=PC->bShowMouseCursor;PC->bShowMouseCursor=true;
 RefreshConversation();FInputModeUIOnly Mode;Mode.SetWidgetToFocus(Widget->TakeWidget());Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);PC->SetInputMode(Mode);Widget->FocusInput();return true;
}
void AForestNPCInteraction::UpdateFirstDayTutorial()
{
 if(ForestLanguage::NeedsInitialChoice() || ForestLanguage::IsChoosing())return;
 const auto* Alchemy=GetWorld()->GetSubsystem<UForestAlchemy>();
 if(!Alchemy || !ForestOpening::MessengerCanApproach(Alchemy->GetCabinPresence(),UForestTutorial::Blocking(this)))
 {if(auto* Messenger=TutorialMessenger.Get())if(auto* AI=Cast<AForestRoadAIController>(Messenger->GetController()))AI->CancelPlayerApproach();TutorialMessenger.Reset();bTutorialSearchIssued=false;return;}
 auto* PC=Player.Get();if(!PC || !PC->GetPawn() || !Dialogue || Active.IsValid() || !Dialogue->IsFirstDayMessengerTutorialPending())return;
 const double Now=GetWorld()->GetTimeSeconds();if(TutorialSearchAfter<=0)TutorialSearchAfter=Now+1.5;if(Now<TutorialSearchAfter)return;
 if(!TutorialMessenger.IsValid())
 {
  for(TActorIterator<ACharacter> It(GetWorld());It;++It)if(PersonaId(*It)==TEXT("fawnia") && Cast<AForestRoadAIController>(It->GetController())){TutorialMessenger=*It;break;}
 }
 auto* Messenger=TutorialMessenger.Get();auto* AI=Messenger?Cast<AForestRoadAIController>(Messenger->GetController()):nullptr;if(!Messenger || !AI)return;
 if(!bTutorialSearchIssued){bTutorialSearchIssued=AI->BeginPlayerApproach(PC->GetPawn());if(!bTutorialSearchIssued){TutorialSearchAfter=Now+1;return;}}
 if(CanReach(Messenger) && OpenInteraction(Messenger,true)){AI->CancelPlayerApproach();TutorialMessenger.Reset();}
}
bool AForestNPCInteraction::SubmitDialogueText(const FString& Text){return Active.IsValid() && Dialogue && Dialogue->SendPlayerMessage(Text);}
FString AForestNPCInteraction::GetDialogueStatus() const{return Dialogue?Dialogue->GetStatus():ForestLanguage::Translate(TEXT("对话系统尚未初始化"));}
void AForestNPCInteraction::HandleDialoguePerformance(FName NpcId,FName Cue)
{
 auto* C=Active.IsValid()?Cast<ACharacter>(Active->GetPawn()):nullptr;
 if(!C || !Dialogue || PersonaId(C)!=NpcId)return;
 if(auto* Performance=UForestNPCPerformance::Ensure(C))Performance->Cue(Cue);
}
void AForestNPCInteraction::ToggleHistory()
{
 if(!Widget || !Dialogue || !Active.IsValid() || bItemPresentationOpen)return;
 if(!Widget->IsReadingHistory())
 {
  Widget->ShowHistory(ForestDialogue::NpcName(Dialogue->GetActiveNpcId()),Dialogue->Readback());
  Widget->SetKeyboardFocus();
  return;
 }
 IgnoreDialogueEscapeUntil=GetWorld()->GetTimeSeconds()+.25f;
 Widget->ShowConversation(ForestDialogue::NpcName(Dialogue->GetActiveNpcId()),Dialogue->CurrentLine(),Dialogue->GetStatus(),Dialogue->IsWaiting());
 if(Dialogue->IsWaiting())Widget->SetKeyboardFocus();else Widget->FocusInput();
}
void AForestNPCInteraction::RefreshConversation()
{
 if(!Widget || !Dialogue || !Active.IsValid() || Dialogue->GetActiveNpcId().IsNone())return;
 const FString Name=ForestDialogue::NpcName(Dialogue->GetActiveNpcId());
 if(Widget->IsReadingHistory()){Widget->ShowHistory(Name,Dialogue->Readback());return;}
 Widget->ShowConversation(Name,Dialogue->CurrentLine(),Dialogue->GetStatus(),Dialogue->IsWaiting());
 if(Dialogue->IsWaiting())Widget->SetKeyboardFocus();else Widget->FocusInput();
}
void AForestNPCInteraction::InteractNearby(){if(!IsFinderActive() && !bSuppressInteractUntilRelease && Nearby.IsValid() && !Active.IsValid())TryInteractWith(Nearby.Get());}
void AForestNPCInteraction::FinishInteraction()
{
 bItemPresentationOpen=false;PendingFeeItem.Reset();if(Dialogue && Active.IsValid())Dialogue->EndConversation();if(Active.IsValid())if(auto* Performance=Active->GetPawn()?Active->GetPawn()->FindComponentByClass<UForestNPCPerformance>():nullptr)Performance->EndConversation();if(auto* AI=Cast<AForestRoadAIController>(Active.Get()))AI->EndInteraction();Active.Reset();bSuppressInteractUntilRelease=true;
 if(bLockedMovement){if(auto* PC=Player.Get()){PC->SetIgnoreMoveInput(false);PC->SetIgnoreLookInput(false);PC->bShowMouseCursor=bPreviousMouse;PC->SetInputMode(FInputModeGameOnly());}bLockedMovement=false;}
 if(Widget)Widget->HidePanel();
}
void AForestNPCInteraction::Tick(float DT)
{
 Super::Tick(DT);if(!UForestFrontEnd::Playing(this))return;if(UForestTutorial::Blocking(this)){UpdateFirstDayTutorial();return;}auto* PC=Player.Get();if(!PC){PC=UGameplayStatics::GetPlayerController(this,0);Player=PC;}if(!PC || !PC->GetPawn())return;
 if(!Dialogue){Dialogue=GetGameInstance()->GetSubsystem<UForestNPCDialogueSubsystem>();if(Dialogue){Dialogue->OnConversationUpdated.AddDynamic(this,&AForestNPCInteraction::RefreshConversation);Dialogue->OnDialoguePerformance.AddDynamic(this,&AForestNPCInteraction::HandleDialoguePerformance);}}
 if(!Widget){Widget=CreateWidget<UForestNPCInteractionWidget>(PC);if(Widget){Widget->Manager=this;Widget->AddToViewport(20);}}if(!Widget)return;
 EnableInput(PC);if(InputComponent && !bInputBound){auto& InteractBinding=InputComponent->BindKey(EKeys::E,IE_Pressed,this,&AForestNPCInteraction::InteractNearby);InteractBinding.bConsumeInput=false;auto& FinderBinding=InputComponent->BindKey(EKeys::C,IE_Pressed,this,&AForestNPCInteraction::ToggleNpcFinder);FinderBinding.bConsumeInput=true;bInputBound=true;}
 if(auto* Bag=GetWorld()->GetSubsystem<UForestHarvestMagic>();Bag && Bag->InWhisper())return;
 if(FinderStage==EFinderStage::Travelling){UpdateNpcFinder();UpdateNpcFinderFacing(DT);return;}
 if(FinderStage==EFinderStage::Selecting || FinderStage==EFinderStage::Confirming)return;
 if(auto* Alchemy=GetWorld()->GetSubsystem<UForestAlchemy>())for(TActorIterator<ACharacter> It(GetWorld());It;++It)if(const FName Id=PersonaId(*It);!Id.IsNone())if(auto* Road=Cast<AForestRoadAIController>(It->GetController()))Road->SetCommissionWorkState(Alchemy->NpcWorkState(Id));
 UpdateFirstDayTutorial();
 if(Active.IsValid()){if(!Cast<AForestRoadAIController>(Active.Get()))Active->StopMovement();if((PC->WasInputKeyJustPressed(EKeys::Escape) && !bItemPresentationOpen && !Widget->IsReadingHistory() && GetWorld()->GetTimeSeconds()>=IgnoreDialogueEscapeUntil) || PC->GetViewTarget()!=PC->GetPawn() || !Active->GetPawn() || FVector::Dist(Active->GetPawn()->GetActorLocation(),PC->GetPawn()->GetActorLocation())>InteractionRange*1.8f)FinishInteraction();return;}
 if(bLockedMovement)FinishInteraction();if(bSuppressInteractUntilRelease){if(!PC->IsInputKeyDown(EKeys::E))bSuppressInteractUntilRelease=false;else return;}
 ACharacter* Nearest=nullptr;float Distance=InteractionRange;for(TActorIterator<ACharacter> It(GetWorld());It;++It)if(!PersonaId(*It).IsNone() && Cast<AAIController>(It->GetController())){const float D=FVector::Dist(It->GetActorLocation(),PC->GetPawn()->GetActorLocation());if(D<Distance && CanReach(*It)){Distance=D;Nearest=*It;}}
 Nearby=Nearest;
 const double Now=GetWorld()->GetTimeSeconds();if(Now<FinderNoticeUntil && !FinderNotice.IsEmpty()){Widget->ShowFinderNotice(FinderNotice);return;}
 Widget->HidePanel();
}
void AForestNPCInteraction::EndPlay(const EEndPlayReason::Type Reason)
{if(auto* Messenger=TutorialMessenger.Get())if(auto* AI=Cast<AForestRoadAIController>(Messenger->GetController()))AI->CancelPlayerApproach();if(FinderStage==EFinderStage::Travelling)StopNpcFinder(TEXT(""),false);else if(FinderStage!=EFinderStage::Closed){FinderStage=EFinderStage::Closed;CloseNpcFinderMenu();}FinishInteraction();if(Dialogue){Dialogue->OnConversationUpdated.RemoveDynamic(this,&AForestNPCInteraction::RefreshConversation);Dialogue->OnDialoguePerformance.RemoveDynamic(this,&AForestNPCInteraction::HandleDialoguePerformance);}if(Widget)Widget->RemoveFromParent();Super::EndPlay(Reason);}

void UForestNPCInteractionWorldSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
 Super::OnWorldBeginPlay(InWorld);
 if(InWorld.IsGameWorld() && InWorld.GetGameInstance() && InWorld.GetGameInstance()->GetWorld()==&InWorld && InWorld.GetNetMode()!=NM_DedicatedServer && !UGameplayStatics::GetActorOfClass(&InWorld,AForestNPCInteraction::StaticClass()))
 {
  FActorSpawnParameters Params;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
  InWorld.SpawnActor<AForestNPCInteraction>(AForestNPCInteraction::StaticClass(),FTransform::Identity,Params);
 }
}

void UForestNPCInteractionWorldSubsystem::Tick(float DeltaTime)
{
 UWorld* World=GetWorld();if(!World || !World->IsGameWorld() || !World->GetGameInstance() || World->GetGameInstance()->GetWorld()!=World || World->GetNetMode()==NM_DedicatedServer)return;
 BootstrapDelay+=DeltaTime;if(BootstrapDelay<1.f)return;BootstrapDelay=0;
 if(!UGameplayStatics::GetActorOfClass(World,AForestNPCInteraction::StaticClass()))
 {FActorSpawnParameters Params;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;World->SpawnActor<AForestNPCInteraction>(AForestNPCInteraction::StaticClass(),FTransform::Identity,Params);}
 // Existing level blueprints may still have the old generic controller. Bind the actual
 // scene NPCs to the controller used by approach, tutorial, stop/resume and dialogue.
 for(TActorIterator<ACharacter> It(World);It;++It)
 {
  ACharacter* Character=*It;const FString Name=Character->GetName();
  const bool Supported=Name.Contains(TEXT("NPC_WanderTest")) || Name.Contains(TEXT("NPC_Natta_Wander")) || Name.Contains(TEXT("NPC_Fawnia_Wander"));
  if(!Supported || Character->IsPlayerControlled() || Cast<AForestRoadAIController>(Character->GetController()))continue;
  FActorSpawnParameters Params;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
  auto* Controller=World->SpawnActor<AForestRoadAIController>(AForestRoadAIController::StaticClass(),Character->GetActorTransform(),Params);
  if(!Controller)continue;
  if(auto* Previous=Character->GetController())Previous->UnPossess();
  Controller->Possess(Character);
  UE_LOG(LogTemp,Log,TEXT("Forest NPC runtime connected: %s -> %s"),*Name,*Controller->GetName());
 }
}
TStatId UForestNPCInteractionWorldSubsystem::GetStatId() const
{RETURN_QUICK_DECLARE_CYCLE_STAT(UForestNPCInteractionWorldSubsystem,STATGROUP_Tickables);}

void AForestNPCInteraction::RefreshHarvestItemViews()
{
 if(!Widget)return;
 if(bItemPresentationOpen && Active.IsValid()){Widget->ShowItemPresentation(CharacterName(Cast<ACharacter>(Active->GetPawn())),GetFeeItems());Widget->ShowSelectedFee(PendingFeeItem);return;}
 if(FinderStage!=EFinderStage::Confirming)return;
 if(auto* Target=FindCharacterByPersona(PendingFinderPersona))
 {Widget->ShowFinderConfirmation(CharacterName(Target),GetFeeItems());Widget->ShowSelectedFee(PendingFeeItem);}
}

void UForestNPCInteractionWidget::ShowItemPresentation(const FString& Name,const TArray<FString>& Items)
{
 ShowFinderConfirmation(Name,Items);bPresentingItem=true;
 Title->SetText(FText::FromString(FString::Format(*ForestLanguage::Pick(TEXT("给 {0} 看看"),TEXT("Show {0} an item")),{Name})));
 Subtitle->SetText(FText::FromString(ForestLanguage::Display(ForestLanguage::Translate(TEXT("从背包选择一件物品。只展示，不交付、不消耗。")))));
 if(Items.IsEmpty())Subtitle->SetText(FText::FromString(ForestLanguage::Pick(TEXT("背包是空的。"),TEXT("Your bag is empty."))));
 ShowSelectedFee(TEXT(""));SetKeyboardFocus();
}
void AForestNPCInteraction::OpenItemPresentation()
{
 if(!Active.IsValid() || !Dialogue || Dialogue->IsWaiting() || !Widget)return;
 bItemPresentationOpen=true;PendingFeeItem.Reset();
 Widget->ShowItemPresentation(CharacterName(Cast<ACharacter>(Active->GetPawn())),GetFeeItems());
}
void AForestNPCInteraction::CancelItemPresentation()
{
 if(!bItemPresentationOpen)return;
 bItemPresentationOpen=false;PendingFeeItem.Reset();IgnoreDialogueEscapeUntil=GetWorld()->GetTimeSeconds()+.25f;RefreshConversation();
}
void AForestNPCInteraction::ConfirmItemPresentation()
{
 if(!bItemPresentationOpen || !Active.IsValid() || !Dialogue || Dialogue->IsWaiting() || PendingFeeItem.IsEmpty())return;
 if(!GetFeeItems().Contains(PendingFeeItem)){PendingFeeItem.Reset();Widget->ShowItemPresentation(CharacterName(Cast<ACharacter>(Active->GetPawn())),GetFeeItems());return;}
 const auto View=ForestUI::ReadItem(GetWorld(),PendingFeeItem);
 const FString Text=FString::Format(ForestLanguage::Translate(TEXT("我把「{0}」拿出来给你看。\n这是一件背包物品，名称：{1}；属性：{2}；物品描述：{3}。\n我只是展示给你，并没有交付、赠送或消耗它。请你谈谈看到它的感受。")),{*View.Name,*View.Name,*View.Attribute,*View.Description});
 // Reuse the active NPC's persona, familiarity, history, compact memory and
 // shared gateway. No inventory write, reward, quest or world-state mutation.
 const FString PresentedKey=PendingFeeItem;auto* Npc=Cast<ACharacter>(Active->GetPawn());
 bItemPresentationOpen=false;PendingFeeItem.Reset();
 if(Active.IsValid() && Dialogue && Dialogue->SendPresentedItem(Text,View.Name)){if(auto* Performance=UForestNPCPerformance::Ensure(Npc))Performance->Cue(TEXT("inspect"));OnItemPresented.Broadcast(Npc,PresentedKey);}else RefreshConversation();
}

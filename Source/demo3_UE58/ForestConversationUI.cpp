#include "ForestNPCInteraction.h"
#include "ForestNPCDialogueSubsystem.h"
#include "ForestNPCPortraits.h"
#include "ForestFieldStyle.h"
#include "ForestLanguage.h"
#include "Engine/GameInstance.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SDPIScaler.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Brushes/SlateNoResource.h"

namespace ForestTalk
{
 using namespace ForestField;
 const FButtonStyle& Link()
 {
  static const FButtonStyle Style=[](){
   FButtonStyle S;
   S.SetNormal(FSlateNoResource()).SetDisabled(FSlateNoResource());
   S.SetHovered(FSlateRoundedBoxBrush(Gold.CopyWithNewOpacity(.13f),4.f));
   S.SetPressed(FSlateRoundedBoxBrush(Gold.CopyWithNewOpacity(.24f),4.f));
   S.SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0));
   return S;
  }();
  return Style;
 }
 const FEditableTextBoxStyle& Entry()
 {
  static const FEditableTextBoxStyle Style=[](){
   auto S=FCoreStyle::Get().GetWidgetStyle<FEditableTextBoxStyle>("NormalEditableTextBox");
   S.SetBackgroundImageNormal(FSlateNoResource()).SetBackgroundImageHovered(FSlateNoResource());
   S.SetBackgroundImageFocused(FSlateNoResource()).SetBackgroundImageReadOnly(FSlateNoResource());
   S.SetForegroundColor(Ivory).SetFocusedForegroundColor(Ivory).SetReadOnlyForegroundColor(Soft);
   S.SetPadding(FMargin(0,6));
   return S;
  }();
  return Style;
 }
 TSharedRef<SWidget> Key(const FString& Label)
 {
  static const FSlateRoundedBoxBrush Frame(FLinearColor::Transparent,4.f,Gold.CopyWithNewOpacity(.65f),1.f);
  return SNew(SBorder).BorderImage(&Frame).Padding(FMargin(7,1))[Type(16,Gold,Label)];
 }
 TSharedRef<SWidget> Fit(TSharedRef<SWidget> Child)
 {
  return SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
   .HAlign(HAlign_Left)[Child];
 }
}

TSharedRef<SWidget> UForestNPCInteractionWidget::BuildDialogueLayer()
{
 using namespace ForestTalk;
 using ForestLanguage::Pick;
 const auto Toggle=FOnClicked::CreateLambda([this](){
  if(Manager.IsValid())Manager->ToggleHistory();
  return FReply::Handled();
 });
 auto HistoryHeader=SNew(SHorizontalBox)
  +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
   [Fit(Type(32,Ivory,Pick(TEXT("对话回看"),TEXT("Conversation"))))]
  +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
   [SNew(SButton).ButtonStyle(&Link()).ContentPadding(FMargin(6)).OnClicked(Toggle)
    [Type(18,Gold,Pick(TEXT("收起   Tab"),TEXT("Close   Tab")))]];
 HistoryLayer=SNew(SBox).Tag(TEXT("NpcHistorySidebar")).WidthOverride_Lambda([this](){return Reading.History;})
  [SNew(SOverlay)
   +SOverlay::Slot()[SNew(SWash).Kind(EWash::Sidebar)]
   +SOverlay::Slot().Padding(TAttribute<FMargin>::CreateLambda([this](){
     const float P=FMath::Clamp(Reading.History*.084f,18.f,50.f);
     return FMargin(P,P,P,28.f);
    }))
    [SNew(SVerticalBox)
     +SVerticalBox::Slot().AutoHeight()[HistoryHeader]
     +SVerticalBox::Slot().AutoHeight().Padding(0,14,0,20)[Rule()]
     +SVerticalBox::Slot().FillHeight(1)
      [SAssignNew(HistoryScroll,SScrollBox)
       +SScrollBox::Slot()[SAssignNew(HistoryText,STextBlock).Font(Font(21)).ColorAndOpacity(Ivory).AutoWrapText(true)]
       +SScrollBox::Slot()[SAssignNew(HistoryLines,SVerticalBox)]]
     +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0,12,0,0)
      [SNew(SButton).ButtonStyle(&Link()).ContentPadding(FMargin(8,5))
       .OnClicked_Lambda([this](){HistoryScroll->ScrollToEnd();return FReply::Handled();})
       [Type(18,Gold,Pick(TEXT("回到最新"),TEXT("Latest")))]]]];

 auto Header=SNew(SHorizontalBox)
  +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
   [SAssignNew(Speaker,STextBlock).Font(Font(37)).ColorAndOpacity(Gold)]
  +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(16,0)
   [SAssignNew(Occupation,STextBlock).Font(Font(20)).ColorAndOpacity(Soft)]
  +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[Rule()]
  +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(14,0,0,0)
   [SAssignNew(TopicHeading,STextBlock).Font(Font(19)).ColorAndOpacity(Gold)];

 static_assert(UE_ARRAY_COUNT(TopicLabels)==ForestMessenger::TopicCount);
 SAssignNew(TopicList,SVerticalBox).Visibility(EVisibility::Collapsed);
 for(int32 I=0;I<ForestMessenger::TopicCount;++I)
 {
  TopicList->AddSlot().AutoHeight().Padding(0,5,0,0)
   [SNew(SButton).ButtonStyle(&Link()).ContentPadding(FMargin(8,6)).HAlign(HAlign_Fill)
    .OnClicked_Lambda([this,I](){LessonClicked(I);return FReply::Handled();})
    [SAssignNew(TopicLabels[I],STextBlock).Font(Font(22)).ColorAndOpacity(Gold).AutoWrapText(true)]];
 }
 // The text grows upward. Only the reading area scrolls, never the input or main controls.
 auto Body=SNew(SBox).MaxDesiredHeight_Lambda([this](){return Reading.Response;})
  [SAssignNew(Scroll,SScrollBox)
   +SScrollBox::Slot()[SAssignNew(LessonLeadIn,STextBlock).Font(Font(21)).ColorAndOpacity(Soft).AutoWrapText(true).Margin(FMargin(0,0,0,5))]
   +SScrollBox::Slot()[SAssignNew(Message,STextBlock).Tag(TEXT("NpcCurrentLine")).Font(Font(25)).ColorAndOpacity(Ivory)
    .LineHeightPercentage(1.12f).ApplyLineHeightToBottomLine(false).AutoWrapText(true)]
   +SScrollBox::Slot()[SAssignNew(LessonHint,STextBlock).Font(Font(20)).ColorAndOpacity(Soft).AutoWrapText(true).Margin(FMargin(0,5,0,0))]
   +SScrollBox::Slot()[TopicList.ToSharedRef()]
   +SScrollBox::Slot()[SAssignNew(DialogueNote,STextBlock).Font(Font(18)).ColorAndOpacity(Gold).AutoWrapText(true).Margin(FMargin(0,7,0,0))]];

 InputRow=SNew(SHorizontalBox)
  +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(0,0,14,0)
   [SAssignNew(Input,SEditableTextBox).Style(&Entry()).Font(Font(22))
    .HintText(FText::FromString(Pick(TEXT("想问些什么？"),TEXT("What would you like to ask?"))))
    .OnTextCommitted_Lambda([this](const FText&,ETextCommit::Type Method){if(Method==ETextCommit::OnEnter)SendClicked();})]
  +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
   [SAssignNew(Send,SButton).Tag(TEXT("NpcDialogueSend")).ButtonStyle(&Link()).ContentPadding(FMargin(8,5))
    .OnClicked_Lambda([this](){SendClicked();return FReply::Handled();})
    [Type(21,Gold,Pick(TEXT("发送    Enter"),TEXT("Send    Enter")))]];
 auto Footer=SNew(SHorizontalBox)
  +SHorizontalBox::Slot().FillWidth(1).HAlign(HAlign_Left).VAlign(VAlign_Center)
   [SAssignNew(Present,SButton).ButtonStyle(&Link()).ContentPadding(FMargin(5,6))
    .ToolTipText(FText::FromString(Pick(TEXT("只展示，不交付物品"),TEXT("Show an item without giving it away."))))
    .IsEnabled_Lambda([this](){return Send.IsValid() && Send->IsEnabled();})
    .OnClicked_Lambda([this](){if(Manager.IsValid())Manager->OpenItemPresentation();return FReply::Handled();})
    [Type(20,Ivory,Pick(TEXT("展示物品"),TEXT("Show item")))]]
  +SHorizontalBox::Slot().AutoWidth().Padding(8,0)
   [SNew(SButton).Tag(TEXT("NpcDialogueHistory")).ButtonStyle(&Link()).ContentPadding(FMargin(7,5)).OnClicked(Toggle)
    [SNew(SHorizontalBox)
     +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Key(TEXT("Tab"))]
     +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8,0,0,0)
      [SNew(STextBlock).Font(Font(19)).ColorAndOpacity(Ivory).Text_Lambda([this](){return FText::FromString(IsReadingHistory()?
       ForestLanguage::Pick(TEXT("收起"),TEXT("Close")):ForestLanguage::Pick(TEXT("回看"),TEXT("History")));})]]]
  +SHorizontalBox::Slot().AutoWidth()
   [SNew(SButton).ButtonStyle(&Link()).ContentPadding(FMargin(7,5))
    .OnClicked_Lambda([this](){CloseClicked();return FReply::Handled();})
    [SNew(SHorizontalBox)
     +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Key(TEXT("Esc"))]
     +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8,0,0,0)
      [Type(19,Ivory,Pick(TEXT("结束交谈"),TEXT("Leave")))]]];

 auto Content=SNew(SVerticalBox)
  +SVerticalBox::Slot().AutoHeight()[Header]
  +SVerticalBox::Slot().AutoHeight().Padding(0,10,0,6)[Body]
  +SVerticalBox::Slot().AutoHeight()
   [SAssignNew(LessonButton,SButton).Visibility(EVisibility::Collapsed).ButtonStyle(&Link())
    .ContentPadding(FMargin(0,5)).HAlign(HAlign_Fill).OnClicked_Lambda([this](){LessonClicked();return FReply::Handled();})
    [SAssignNew(LessonText,STextBlock).AutoWrapText(true).Justification(ETextJustify::Left)
      .ApplyLineHeightToBottomLine(false).Font(Font(22)).ColorAndOpacity(Gold)]]
  +SVerticalBox::Slot().AutoHeight()[InputRow.ToSharedRef()]
  +SVerticalBox::Slot().AutoHeight().Padding(0,5,0,9)[Rule()]
  +SVerticalBox::Slot().AutoHeight()[Footer];

 auto HasArt=[this](){return !IsReadingHistory() && Reading.Portrait>0 && ForestNPCPortraits::BustFor(SpeakingPersona);};
 auto Portrait=SNew(SBox).Tag(TEXT("NpcDialogueBust"))
  .Visibility_Lambda([HasArt](){return HasArt()?EVisibility::HitTestInvisible:EVisibility::Collapsed;})
  .WidthOverride_Lambda([this](){return Reading.Portrait;}).HeightOverride_Lambda([this](){return Reading.Portrait;})
  [SNew(SOverlay)
   +SOverlay::Slot()[SNew(SImage).Image_Lambda([this](){return ForestNPCPortraits::BustFor(SpeakingPersona);})]
   +SOverlay::Slot().VAlign(VAlign_Bottom)[SNew(SBox).HeightOverride_Lambda([this](){return Reading.Portrait*.16f;})
     [SNew(SWash).Kind(EWash::Hem)]]];

 TalkColumn=SNew(SOverlay).Tag(TEXT("NpcDialogueVeil"))
  .Visibility_Lambda([this](){return IsReadingHistory() && Reading.FullHistory?EVisibility::Collapsed:EVisibility::SelfHitTestInvisible;})
  +SOverlay::Slot().VAlign(VAlign_Bottom)
   [SNew(SOverlay)
    +SOverlay::Slot()[SNew(SWash).Kind(EWash::Dialogue)]
    +SOverlay::Slot().Padding(TAttribute<FMargin>::CreateLambda([this,HasArt](){
      const float Side=IsReadingHistory()?FMath::Min(Reading.Margin,Reading.Width*.035f):Reading.Margin;
      return FMargin(HasArt()?Reading.Portrait+42.f:Side,76.f,Side,34.f);
     }))[Content]]
  +SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(18,0,0,0)[Portrait];
 return SNew(SDPIScaler).DPIScale_Lambda([this](){return Reading.Scale;})
  [SNew(SHorizontalBox)
   +SHorizontalBox::Slot().AutoWidth()[HistoryLayer.ToSharedRef()]
   +SHorizontalBox::Slot().FillWidth(1)[TalkColumn.ToSharedRef()]];
}

void UForestNPCInteractionWidget::ShowHistory(const FString& Name,const FString& Body)
{
 using namespace ForestField;
 const bool Opening=!IsReadingHistory();
 SetPanel(EPanel::History);
 const auto* Dialogue=GetGameInstance()?GetGameInstance()->GetSubsystem<UForestNPCDialogueSubsystem>():nullptr;
 const auto Lines=Dialogue?Dialogue->ReadbackLines():TConstArrayView<FDialogueMessage>();
 HistoryLines->ClearChildren();
 HistoryText->SetVisibility(Lines.IsEmpty()?EVisibility::HitTestInvisible:EVisibility::Collapsed);
 if(Lines.IsEmpty())
  HistoryText->SetText(FText::FromString(Body.IsEmpty()?ForestLanguage::Pick(TEXT("还没有对话记录。"),TEXT("No messages yet.")):Body));
 for(const auto& Line:Lines)
 {
  const FString Label=Line.Role==TEXT("user")?ForestLanguage::Pick(TEXT("你"),TEXT("You")):Name;
  HistoryLines->AddSlot().AutoHeight().Padding(0,0,12,3)[Type(18,Gold,Label)];
  HistoryLines->AddSlot().AutoHeight().Padding(0,0,12,18)
   [SNew(STextBlock).Font(Font(21)).ColorAndOpacity(Ivory).Text(FText::FromString(Line.Content)).AutoWrapText(true)];
 }
 if(Opening)HistoryScroll->ScrollToEnd();
}

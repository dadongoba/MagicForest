#include "ForestNPCInteraction.h"
#include "ForestNPCDialogueSubsystem.h"
#include "ForestNPCPortraits.h"
#include "ForestFieldStyle.h"
#include "ForestDisplayText.h"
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
 const FButtonStyle& Answer()
 {
  static const FButtonStyle Style=[](){
   FButtonStyle B;
   B.SetNormal(FSlateRoundedBoxBrush(Color(TEXT("143631E6")),4.f,Gold.CopyWithNewOpacity(.58f),1.f));
   B.SetHovered(FSlateRoundedBoxBrush(Color(TEXT("28524AFF")),4.f,Gold,2.f));
   B.SetPressed(FSlateRoundedBoxBrush(Color(TEXT("403421FF")),4.f,Gold,2.f));
   B.SetDisabled(B.Normal).SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0));
   return B;
  }();
  return Style;
 }
 const FButtonStyle& SendStyle()
 {
  static const FButtonStyle Style=[](){
   FButtonStyle B;
   B.SetNormal(FSlateRoundedBoxBrush(Gold,4.f));
   B.SetHovered(FSlateRoundedBoxBrush(Ivory,4.f));
   B.SetPressed(FSlateRoundedBoxBrush(Color(TEXT("E3BB79")),4.f));
   B.SetDisabled(FSlateRoundedBoxBrush(Soft.CopyWithNewOpacity(.55f),4.f));
   B.SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0));
   return B;
  }();
  return Style;
 }
 const FEditableTextBoxStyle& Entry()
 {
  static const FEditableTextBoxStyle Style=[](){
   auto S=FCoreStyle::Get().GetWidgetStyle<FEditableTextBoxStyle>("NormalEditableTextBox");
   const auto Ink=Color(TEXT("061916EE"));
   S.SetBackgroundImageNormal(FSlateRoundedBoxBrush(Ink,4.f,Gold.CopyWithNewOpacity(.7f),1.5f));
   S.SetBackgroundImageHovered(FSlateRoundedBoxBrush(Ink,4.f,Gold,1.5f));
   S.SetBackgroundImageFocused(FSlateRoundedBoxBrush(Ink,4.f,Gold,2.f));
   S.SetBackgroundImageReadOnly(FSlateRoundedBoxBrush(Ink,4.f));
   S.SetForegroundColor(Ivory).SetFocusedForegroundColor(Ivory).SetReadOnlyForegroundColor(Soft);
   S.SetPadding(FMargin(16,8));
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
 class SChevron final : public SLeafWidget
 {
 public:
  SLATE_BEGIN_ARGS(SChevron){} SLATE_END_ARGS()
  void Construct(const FArguments&){SetCanTick(false);SetVisibility(EVisibility::HitTestInvisible);}
  FVector2D ComputeDesiredSize(float) const override{return FVector2D(20,20);}
  int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,
                int32 Layer,const FWidgetStyle& Style,bool) const override
  {
   FSlateDrawElement::MakeLines(Out,Layer,G.ToPaintGeometry(),TArray<FVector2f>{{6,3},{13,10},{6,17}},
    ESlateDrawEffect::None,Gold*Style.GetColorAndOpacityTint(),true,2.f);
   return Layer;
  }
 };
}

TSharedRef<SWidget> UForestNPCInteractionWidget::BuildDialogueLayer()
{
 using namespace ForestTalk;
 auto HasArt=[this](){return !IsReadingHistory() && Reading.Portrait>0 && ForestNPCPortraits::BustFor(SpeakingPersona);};
 auto ProseWidth=[this,HasArt](){return ForestFieldLayout::TalkWrap(Reading,IsReadingHistory(),HasArt());};
 auto ReplyWidth=[this,HasArt](){return ForestFieldLayout::TalkWrap(Reading,IsReadingHistory(),HasArt(),true);};
 const auto Toggle=FOnClicked::CreateLambda([this](){
  if(Manager.IsValid())Manager->ToggleHistory();
  return FReply::Handled();
 });
 auto HistoryHeader=SNew(SHorizontalBox)
  +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
   [Fit(LiveLabel(32,Ivory,TEXT("对话回看"),TEXT("Conversation")))]
  +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
   [SNew(SButton).ButtonStyle(&Link()).ContentPadding(FMargin(6)).OnClicked(Toggle)
    [LiveLabel(18,Gold,TEXT("收起   Tab"),TEXT("Close   Tab"))]];
 HistoryLayer=SNew(SBox).Tag(TEXT("NpcHistorySidebar")).WidthOverride_Lambda([this](){return Reading.History;})
  [SNew(SOverlay)
   +SOverlay::Slot()[SNew(SWash).Kind(EWash::Sidebar)]
   +SOverlay::Slot().Padding(TAttribute<FMargin>::CreateLambda([this](){
     const float P=ForestFieldLayout::HistoryInset(Reading);
     return FMargin(P,P,P,28.f);
    }))
    [SNew(SVerticalBox)
     +SVerticalBox::Slot().AutoHeight()[HistoryHeader]
     +SVerticalBox::Slot().AutoHeight().Padding(0,14,0,20)[Rule()]
     +SVerticalBox::Slot().FillHeight(1)
      [SAssignNew(HistoryScroll,SScrollBox).Style(&ForestField::ReadingScrollStyle())
       +SScrollBox::Slot()[SAssignNew(HistoryText,STextBlock).Font(Font(21)).ColorAndOpacity(Ivory)
        .WrapTextAt_Lambda([this](){return ForestFieldLayout::HistoryWrap(Reading);}).WrappingPolicy(ETextWrappingPolicy::AllowPerCharacterWrapping)]
       +SScrollBox::Slot()[SAssignNew(HistoryLines,SVerticalBox)]]
     +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0,12,0,0)
      [SNew(SButton).ButtonStyle(&Link()).ContentPadding(FMargin(8,5))
       .OnClicked_Lambda([this](){HistoryScroll->ScrollToEnd();return FReply::Handled();})
       [LiveLabel(18,Gold,TEXT("回到最新"),TEXT("Latest"))]]]];

 auto Header=SNew(SHorizontalBox)
  +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
   [SAssignNew(Speaker,STextBlock).Font(Font(37)).ColorAndOpacity(Gold)]
  +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(16,0)
   [SAssignNew(Occupation,STextBlock).Font(Font(20)).ColorAndOpacity(Soft)]
  +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
   [SNew(SOverlay)
    +SOverlay::Slot().VAlign(VAlign_Center)
     [SNew(SBox).Visibility_Lambda([this](){
       return TopicHeading && !TopicHeading->GetText().IsEmpty()?EVisibility::Collapsed:EVisibility::HitTestInvisible;
      })[Rule()]]
    +SOverlay::Slot().HAlign(HAlign_Right)
     [Fit(SAssignNew(TopicHeading,STextBlock).Font(Font(19)).ColorAndOpacity(Gold))]]
  +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
   [SNew(SButton).Tag(TEXT("NpcReadMore")).ButtonStyle(&Link()).ContentPadding(FMargin(8,4))
    .Cursor(EMouseCursor::Hand).IsFocusable(false)
    .Visibility_Lambda([this](){
     if(!Scroll || Scroll->GetCachedGeometry().GetLocalSize().Y<=0)return EVisibility::Collapsed;
     return ForestFieldLayout::MoreText(Scroll->GetScrollOffset(),Scroll->GetScrollOffsetOfEnd())
      ?EVisibility::Visible:EVisibility::Collapsed;
    })
    .OnClicked_Lambda([this](){
     if(Scroll)Scroll->SetScrollOffset(ForestFieldLayout::ReadOn(Scroll->GetScrollOffset(),
      Scroll->GetScrollOffsetOfEnd(),Scroll->GetCachedGeometry().GetLocalSize().Y));
     return FReply::Handled();
    })
    [LiveLabel(18,Gold,TEXT("继续读 ↓"),TEXT("Read on ↓"))]];

 static_assert(UE_ARRAY_COUNT(TopicLabels)==ForestMessenger::TopicCount);
 SAssignNew(TopicList,SVerticalBox).Tag(TEXT("NpcLessonChoices")).Visibility(EVisibility::Collapsed);
 TopicList->AddSlot().AutoHeight()
  [LiveLabel(19,Gold,TEXT("选择一个话题"),TEXT("Choose a topic"))];
 for(int32 I=0;I<ForestMessenger::TopicCount;++I)
 {
  TopicList->AddSlot().AutoHeight().Padding(0,6,0,0)
   [SNew(SBox).HeightOverride(48)
    [SNew(SButton).ButtonStyle(&Answer()).ContentPadding(FMargin(14,4)).HAlign(HAlign_Fill)
     .VAlign(VAlign_Center).Cursor(EMouseCursor::Hand)
     .OnClicked_Lambda([this,I](){LessonClicked(I);return FReply::Handled();})
     [SNew(SHorizontalBox)
      +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Key(FString::FromInt(I+1))]
      +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(14,0)
       [Fit(SAssignNew(TopicLabels[I],STextBlock).Font(Font(22)).ColorAndOpacity(Ivory))]
      +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SChevron)]]]];
 }
 // The text grows upward. Only the reading area scrolls, never the input or main controls.
 auto Body=SNew(SBox).MaxDesiredHeight_Lambda([this](){
   const bool Topics=TopicList->GetVisibility()==EVisibility::Visible;
   const bool Reply=LessonButton && LessonButton->GetVisibility()==EVisibility::Visible;
   return ForestFieldLayout::DialogueProse(Reading,Topics,Reply);
  })
  [SAssignNew(Scroll,SScrollBox).Style(&ForestField::ReadingScrollStyle()).AllowOverscroll(EAllowOverscroll::No)
   +SScrollBox::Slot()[SAssignNew(LessonLeadIn,STextBlock).Font(Font(21)).ColorAndOpacity(Soft).WrapTextAt_Lambda(ProseWidth).WrappingPolicy(ETextWrappingPolicy::AllowPerCharacterWrapping).Margin(FMargin(0,0,0,5))]
   +SScrollBox::Slot()[SAssignNew(Message,STextBlock).Tag(TEXT("NpcCurrentLine")).Font(Font(25)).ColorAndOpacity(Ivory)
    .LineHeightPercentage(1.12f).ApplyLineHeightToBottomLine(false).WrapTextAt_Lambda(ProseWidth).WrappingPolicy(ETextWrappingPolicy::AllowPerCharacterWrapping)]
   +SScrollBox::Slot()[SAssignNew(LessonHint,STextBlock).Font(Font(20)).ColorAndOpacity(Soft).WrapTextAt_Lambda(ProseWidth).WrappingPolicy(ETextWrappingPolicy::AllowPerCharacterWrapping).Margin(FMargin(0,5,0,0))]
   +SScrollBox::Slot()[SAssignNew(DialogueNote,STextBlock).Font(Font(18)).ColorAndOpacity(Gold).WrapTextAt_Lambda(ProseWidth).WrappingPolicy(ETextWrappingPolicy::AllowPerCharacterWrapping).Margin(FMargin(0,7,0,0))]];

 const auto DarkInk=Color(TEXT("102924"));
 static const FSlateRoundedBoxBrush EnterFrame(FLinearColor::Transparent,3.f,Color(TEXT("554423B3")),1.f);
 InputRow=SNew(SBox).HeightOverride(54)
  [SNew(SHorizontalBox)
   +SHorizontalBox::Slot().FillWidth(1).Padding(0,0,12,0)
    [SAssignNew(Input,SEditableTextBox).Tag(TEXT("NpcDialogueInput")).Style(&Entry()).Font(Font(22))
     .OnTextCommitted_Lambda([this](const FText&,ETextCommit::Type Method){if(Method==ETextCommit::OnEnter)SendClicked();})]
   +SHorizontalBox::Slot().AutoWidth()
    [SAssignNew(Send,SButton).Tag(TEXT("NpcDialogueSend")).ButtonStyle(&SendStyle()).ContentPadding(FMargin(16,5))
     .VAlign(VAlign_Center).Cursor(EMouseCursor::Hand)
     .OnClicked_Lambda([this](){SendClicked();return FReply::Handled();})
     [SNew(SHorizontalBox)
      +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
       [SNew(STextBlock).Font(Font(21)).ColorAndOpacity(DarkInk).Text(LiveText(TEXT("发送"),TEXT("Send")))]
      +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12,0,0,0)
       [SNew(SBorder).BorderImage(&EnterFrame).Padding(FMargin(6,1))
        [SNew(STextBlock).Font(Font(16)).ColorAndOpacity(DarkInk).Text(FText::FromString(TEXT("Enter")))]]]]];
 auto Footer=SNew(SHorizontalBox)
  +SHorizontalBox::Slot().FillWidth(1).HAlign(HAlign_Left).VAlign(VAlign_Center)
   [SAssignNew(Present,SButton).ButtonStyle(&Link()).ContentPadding(FMargin(5,6))
    .ToolTipText(LiveText(TEXT("只展示，不交付物品"),TEXT("Show an item without giving it away.")))
    .IsEnabled_Lambda([this](){return Send.IsValid() && Send->IsEnabled();})
    .OnClicked_Lambda([this](){if(Manager.IsValid())Manager->OpenItemPresentation();return FReply::Handled();})
    [LiveLabel(20,Ivory,TEXT("展示物品"),TEXT("Show item"))]]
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
      [LiveLabel(19,Ivory,TEXT("结束交谈"),TEXT("Leave"))]]];

 auto Content=SNew(SVerticalBox)
  +SVerticalBox::Slot().AutoHeight()[Header]
  +SVerticalBox::Slot().AutoHeight().Padding(0,10,0,6)[Body]
  +SVerticalBox::Slot().AutoHeight()[TopicList.ToSharedRef()]
  +SVerticalBox::Slot().AutoHeight()
   [SAssignNew(LessonButton,SButton).Tag(TEXT("NpcLessonReply")).Visibility(EVisibility::Collapsed).ButtonStyle(&Answer())
    .ContentPadding(FMargin(16,10)).HAlign(HAlign_Fill).VAlign(VAlign_Center).Cursor(EMouseCursor::Hand)
    .OnClicked_Lambda([this](){LessonClicked();return FReply::Handled();})
    [SNew(SHorizontalBox)
     +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
      [SAssignNew(LessonAction,STextBlock).Font(Font(18)).ColorAndOpacity(Gold)]
     +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(16,0)
      [SAssignNew(LessonText,STextBlock).WrapTextAt_Lambda(ReplyWidth).WrappingPolicy(ETextWrappingPolicy::AllowPerCharacterWrapping).Justification(ETextJustify::Left)
       .ApplyLineHeightToBottomLine(false).Font(Font(22)).ColorAndOpacity(Ivory)]
     +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Key(TEXT("Enter"))]]]
  +SVerticalBox::Slot().AutoHeight()[InputRow.ToSharedRef()]
  +SVerticalBox::Slot().AutoHeight().Padding(0,5,0,9)[Rule()]
  +SVerticalBox::Slot().AutoHeight()[Footer];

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
      const float Side=ForestFieldLayout::TalkMargin(Reading,IsReadingHistory());
      const bool Compact=Reading.Height<745.f;
      return FMargin(ForestFieldLayout::TalkLeft(Reading,IsReadingHistory(),HasArt()),Compact?46.f:76.f,Side,Compact?18.f:34.f);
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
#if WITH_EDITOR
 if(PreviewDialogue.IsValid())Dialogue=PreviewDialogue.Get();
#endif
 const auto Lines=Dialogue?Dialogue->ReadbackLines():TConstArrayView<FDialogueMessage>();
 HistoryLines->ClearChildren();
 HistoryText->SetVisibility(Lines.IsEmpty()?EVisibility::HitTestInvisible:EVisibility::Collapsed);
 if(Lines.IsEmpty())
  HistoryText->SetText(FText::FromString(Body.IsEmpty()?ForestLanguage::Pick(TEXT("还没有对话记录。"),TEXT("No messages yet.")):ForestDisplayText::Format(Body,ForestDisplayText::ELayout::Rows)));
 for(const auto& Line:Lines)
 {
  const FString Content=ForestDisplayText::Format(Line.Content);
  if(Content.IsEmpty())continue;
  const FString Label=Line.Role==TEXT("user")?ForestLanguage::Pick(TEXT("你"),TEXT("You")):Name;
  HistoryLines->AddSlot().AutoHeight().Padding(0,0,12,3)[Type(18,Gold,Label)];
  HistoryLines->AddSlot().AutoHeight().Padding(0,0,12,18)
   [SNew(STextBlock).Font(Font(21)).ColorAndOpacity(Ivory).Text(FText::FromString(Content))
    .WrapTextAt_Lambda([this](){return ForestFieldLayout::HistoryWrap(Reading);}).WrappingPolicy(ETextWrappingPolicy::AllowPerCharacterWrapping)];
 }
 if(Opening)HistoryScroll->ScrollToEnd();
}

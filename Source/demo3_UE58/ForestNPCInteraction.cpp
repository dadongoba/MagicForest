#include "ForestNPCInteraction.h"
#include "ForestFrontEnd.h"
#include "ForestLanguage.h"
#include "ForestTutorial.h"
#include "ForestTutorialApproach.h"
#include "ForestOpeningPolicy.h"
#include "ForestFieldStyle.h"
#include "ForestDisplayText.h"
#include "Widgets/Layout/SDPIScaler.h"
#include "Brushes/SlateNoResource.h"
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
}

namespace ForestJourney
{
 using namespace ForestField;

 // The right edge darkens behind the picker. A journey uses a separate, centered
 // veil so the story never has a hard silhouette against the passing woods.
 class SShade final : public SLeafWidget
 {
 public:
  SLATE_BEGIN_ARGS(SShade){} SLATE_ATTRIBUTE(bool, Side) SLATE_END_ARGS()
  void Construct(const FArguments& Args){Side=Args._Side;SetCanTick(false);SetVisibility(EVisibility::HitTestInvisible);}
  FVector2D ComputeDesiredSize(float) const override{return FVector2D::ZeroVector;}
  int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,
                int32 Layer,const FWidgetStyle& Style,bool) const override
  {
   const bool Drawer=Side.Get();
   const FVector2f Size(G.GetLocalSize());
   TArray<FSlateGradientStop> Stops;
   const auto Add=[&](float Q,float A){
    const FVector2f Point=Drawer?FVector2f(Size.X*Q,0):FVector2f(0,Size.Y*Q);
    Stops.Emplace(Point,Color(TEXT("051915")).CopyWithNewOpacity(A)*Style.GetColorAndOpacityTint());
   };
   if(Drawer){Add(0,0);Add(.24f,.83f);Add(1,.95f);}
   else {Add(0,0);Add(.18f,.74f);Add(.5f,.86f);Add(.82f,.74f);Add(1,0);}
   FSlateDrawElement::MakeGradient(Out,Layer,G.ToPaintGeometry(),MoveTemp(Stops),Drawer?Orient_Vertical:Orient_Horizontal);
   return Layer;
  }
 private:
  TAttribute<bool> Side;
 };

 const FButtonStyle& Link(bool Active=false)
 {
  auto Make=[](float Alpha){
   FButtonStyle S;
   S.SetNormal(FSlateRoundedBoxBrush(Gold.CopyWithNewOpacity(Alpha),5.f));
   S.SetHovered(FSlateRoundedBoxBrush(Gold.CopyWithNewOpacity(Alpha+.1f),5.f));
   S.SetPressed(FSlateRoundedBoxBrush(Gold.CopyWithNewOpacity(.3f),5.f));
   S.SetDisabled(FSlateNoResource()).SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0));
   return S;
  };
  static const FButtonStyle Plain=Make(.025f),Confirm=Make(.15f);
  return Active?Confirm:Plain;
 }
 TSharedRef<SWidget> Portrait(TAttribute<FName> Persona,float Size)
 {
  return SNew(SBox).WidthOverride(Size).HeightOverride(Size)
   [SNew(SImage).Image_Lambda([Persona](){
    if(const auto* Art=ForestNPCPortraits::BustFor(Persona.Get()))return Art;
    return ForestNPCPortraits::BrushFor(Persona.Get());
   })];
 }
}

void UForestNPCInteractionWidget::SetPanel(EPanel Mode)
{
 Panel=Mode;bFinderVisible=Mode==EPanel::Selecting || Mode==EPanel::Confirming;
 const bool Talking=Mode==EPanel::Conversation || Mode==EPanel::History;
 AdaptivePanel->SetVisibility(Talking?EVisibility::Collapsed:EVisibility::SelfHitTestInvisible);
 DialogueLayer->SetVisibility(Talking?EVisibility::SelfHitTestInvisible:EVisibility::Collapsed);
 HistoryLayer->SetVisibility(Mode==EPanel::History?EVisibility::Visible:EVisibility::Collapsed);
 if(!Talking)Switcher->SetActiveWidgetIndex(static_cast<int32>(Mode));
 Root->SetVisibility(bFinderVisible || Mode==EPanel::Conversation || Mode==EPanel::History?EVisibility::Visible:EVisibility::HitTestInvisible);
 AdaptivePanel->SetHAlign(bFinderVisible?HAlign_Right:HAlign_Center);
 AdaptivePanel->SetVAlign(Mode==EPanel::Notice?VAlign_Bottom:VAlign_Center);
 Title->SetVisibility(Mode==EPanel::Travelling?EVisibility::Collapsed:EVisibility::HitTestInvisible);
 Subtitle->SetVisibility(bFinderVisible?EVisibility::HitTestInvisible:EVisibility::Collapsed);
 Prompt->SetVisibility(Mode==EPanel::Travelling || Mode==EPanel::History || bFinderVisible?EVisibility::Collapsed:EVisibility::HitTestInvisible);
}
TSharedRef<SWidget> UForestNPCInteractionWidget::RebuildWidget()
{
 using namespace ForestJourney;
 using ForestLanguage::Pick;
 SetIsFocusable(true);
 const auto Cancel=FOnClicked::CreateLambda([this](){FinderCancelClicked();return FReply::Handled();});
 const auto NpcRow=[this](const TCHAR* Role,const TCHAR* English,const TCHAR* Name,FName Persona)->TSharedRef<SWidget>
 {
  return SNew(SButton).ButtonStyle(&Link()).ContentPadding(FMargin(12,6)).HAlign(HAlign_Fill)
   .OnClicked_Lambda([this,Persona](){
    if(Manager.IsValid())Manager->SelectNpcForFinding(Persona);
    return FReply::Handled();
   })
   [SNew(SHorizontalBox)
    +SHorizontalBox::Slot().AutoWidth()[Portrait(Persona,84)]
    +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(18,0)
     [SNew(SVerticalBox)
      +SVerticalBox::Slot().AutoHeight()[Type(27,Ivory,Name)]
      +SVerticalBox::Slot().AutoHeight().Padding(0,4,0,0)[SNew(STextBlock).Font(Font(19)).ColorAndOpacity(Soft)
        .Text_Lambda([Role,English](){return FText::FromString(Pick(Role,English));})]]
    +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Type(32,Gold,TEXT("›"))]];
 };
 auto Selection=SNew(SVerticalBox)
  +SVerticalBox::Slot().FillHeight(1)
   [SNew(SScrollBox).Style(&ForestField::ReadingScrollStyle())
    +SScrollBox::Slot()[NpcRow(TEXT("小说家"),TEXT("Novelist"),TEXT("Morganna"),TEXT("forest_witch"))]
    +SScrollBox::Slot().Padding(0,6)[NpcRow(TEXT("铁匠"),TEXT("Blacksmith"),TEXT("Natta"),TEXT("natta"))]
    +SScrollBox::Slot()[NpcRow(TEXT("传信人"),TEXT("Messenger"),TEXT("Fawnia"),TEXT("fawnia"))]]
  +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(0,12,0,0)
   [SNew(SButton).ButtonStyle(&Link()).ContentPadding(FMargin(12,8)).OnClicked(Cancel)
    [SNew(STextBlock).Font(Font(20)).ColorAndOpacity(Gold).Text_Lambda([](){return FText::FromString(Pick(TEXT("取消   Esc"),TEXT("Cancel   Esc")));})]];

 // Independent scrolling keeps a selected keepsake and the cost visible even
 // when the inventory or its generated description exceeds one screen.
 const auto DetailWidth=[this](){return FMath::Max(1.f,(LayoutWidth-16.f)*.42f-24.f);};
 auto Details=SNew(SVerticalBox)
  +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0,6)
   [SAssignNew(FinderIcon,SBox)]
  +SVerticalBox::Slot().AutoHeight()[SAssignNew(FinderItemName,STextBlock).Font(Font(25)).ColorAndOpacity(Ivory)
    .WrapTextAt_Lambda(DetailWidth).WrappingPolicy(ETextWrappingPolicy::AllowPerCharacterWrapping).Justification(ETextJustify::Center)]
  +SVerticalBox::Slot().AutoHeight().Padding(0,7)[SAssignNew(FinderItemAttribute,STextBlock)
    .Font(Font(20)).ColorAndOpacity(Gold).Justification(ETextJustify::Center)]
  +SVerticalBox::Slot().AutoHeight().Padding(0,10)[SAssignNew(FinderItemDescription,STextBlock)
    .Font(Font(20)).ColorAndOpacity(Soft).LineHeightPercentage(1.13f).WrapTextAt_Lambda(DetailWidth)
    .WrappingPolicy(ETextWrappingPolicy::AllowPerCharacterWrapping)];
 auto Back=SNew(SButton).ButtonStyle(&Link()).OnClicked(Cancel).ContentPadding(FMargin(12,10))
  [SNew(STextBlock).Text_Lambda([this](){return FText::FromString(bPresentingItem?
    Pick(TEXT("返回交谈   Esc"),TEXT("Back to talk   Esc")):Pick(TEXT("返回选人   Esc"),TEXT("Back   Esc")));})
    .Font(Font(19)).ColorAndOpacity(Soft)];
 auto Commit=SAssignNew(FinderConfirm,SButton).Tag(TEXT("NpcFinderConfirm")).ButtonStyle(&Link(true)).ContentPadding(FMargin(20,10))
  .OnClicked_Lambda([this](){FinderConfirmClicked();return FReply::Handled();})
  [SNew(STextBlock).Text_Lambda([this](){return FText::FromString(bPresentingItem?
    Pick(TEXT("展示小物"),TEXT("Show item")):Pick(TEXT("交出小物并启程"),TEXT("Spend item and go")));})
    .Font(Font(20)).ColorAndOpacity(Gold)];
 auto Confirmation=SNew(SVerticalBox)
  +SVerticalBox::Slot().FillHeight(1)
   [SNew(SHorizontalBox)
    +SHorizontalBox::Slot().FillWidth(.58f)
     [SAssignNew(FinderList,SScrollBox).Style(&ForestField::ReadingScrollStyle())+SScrollBox::Slot()
      [SAssignNew(FinderGrid,SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(8,8))]]
    +SHorizontalBox::Slot().FillWidth(.42f).Padding(16,0,0,0)
     [SAssignNew(FinderDetail,SScrollBox).Style(&ForestField::ReadingScrollStyle())+SScrollBox::Slot()[Details]]]
  +SVerticalBox::Slot().AutoHeight().Padding(0,14)[Rule()]
  +SVerticalBox::Slot().AutoHeight()
   [SNew(SHorizontalBox)
    +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Back]
    +SHorizontalBox::Slot().FillWidth(1).Padding(12,0).VAlign(VAlign_Center)
     [SAssignNew(FinderFee,STextBlock).Font(Font(17)).ColorAndOpacity(Ivory)
      .Justification(ETextJustify::Right).OverflowPolicy(ETextOverflowPolicy::Ellipsis)]
    +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Commit]];

 auto Header=SNew(SVerticalBox)
  +SVerticalBox::Slot().AutoHeight()
   [SNew(SHorizontalBox)
    +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
     [SNew(SVerticalBox)
      +SVerticalBox::Slot().AutoHeight()
       [SNew(STextBlock).Font(Font(17)).ColorAndOpacity(Gold).Text_Lambda([this](){
         return FText::FromString(bPresentingItem?Pick(TEXT("背包"),TEXT("Bag")):
          Panel==EPanel::Selecting?Pick(TEXT("寻找同伴    1 / 2"),TEXT("Find someone    1 / 2")):
                                   Pick(TEXT("寻找同伴    2 / 2"),TEXT("Find someone    2 / 2")));
        })]
      +SVerticalBox::Slot().AutoHeight().Padding(0,8,0,0)
       [SAssignNew(Title,STextBlock).Font(Font(33)).ColorAndOpacity(Ivory).AutoWrapText(true)]]
    +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
     [SNew(SBox).Visibility_Lambda([this](){return Panel==EPanel::Confirming?EVisibility::HitTestInvisible:EVisibility::Collapsed;})
      [Portrait(TAttribute<FName>::CreateLambda([this](){return DisplayPortraitPersona;}),76)]]]
  +SVerticalBox::Slot().AutoHeight().Padding(0,9,0,0)
   [SAssignNew(FinderTargetName,STextBlock).Font(Font(20)).ColorAndOpacity(Gold).AutoWrapText(true)
    .Visibility_Lambda([this](){return Panel==EPanel::Confirming && !bPresentingItem?EVisibility::HitTestInvisible:EVisibility::Collapsed;})]
  +SVerticalBox::Slot().AutoHeight().Padding(0,8,0,0)
   [SAssignNew(Subtitle,STextBlock).Font(Font(19)).ColorAndOpacity(Soft).AutoWrapText(true)]
  +SVerticalBox::Slot().AutoHeight().Padding(0,17)[Rule()];

 // Only the story may scale. Keep the destination, fee and movement hint legible.
 auto Travel=SNew(SBox).VAlign(VAlign_Center)
  [SNew(SVerticalBox)
   +SVerticalBox::Slot().AutoHeight()
    [SAssignNew(TravelTarget,STextBlock).Font(Font(21)).ColorAndOpacity(Gold).Justification(ETextJustify::Center)]
   +SVerticalBox::Slot().FillHeight(1).Padding(0,16)
    [SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
     [SAssignNew(TravelStory,STextBlock).Font(Font(26)).ColorAndOpacity(Ivory).LineHeightPercentage(1.14f)
      .WrapTextAt_Lambda([this](){return LayoutWidth-12.f;}).WrappingPolicy(ETextWrappingPolicy::AllowPerCharacterWrapping)
      .Justification(ETextJustify::Center)]]
   +SVerticalBox::Slot().AutoHeight()
    [SAssignNew(TravelFee,STextBlock).Font(Font(17)).ColorAndOpacity(Soft)
      .WrapTextAt_Lambda([this](){return LayoutWidth-12.f;}).Justification(ETextJustify::Center)]
   +SVerticalBox::Slot().AutoHeight().Padding(0,7,0,0)
    [SAssignNew(TravelHint,STextBlock).Font(Font(18)).ColorAndOpacity(Gold).Justification(ETextJustify::Center)]];
 auto Contents=SNew(SVerticalBox)
  +SVerticalBox::Slot().AutoHeight()
   [SNew(SBox).Visibility_Lambda([this](){return bFinderVisible?EVisibility::SelfHitTestInvisible:EVisibility::Collapsed;})[Header]]
  +SVerticalBox::Slot().FillHeight(1)
   [SAssignNew(Switcher,SWidgetSwitcher)
    +SWidgetSwitcher::Slot()[SAssignNew(Prompt,STextBlock).Font(Font(22)).ColorAndOpacity(Ivory)
      .WrapTextAt_Lambda([this](){return LayoutWidth-12.f;}).Justification(ETextJustify::Center)]
    +SWidgetSwitcher::Slot()[SNullWidget::NullWidget]
    +SWidgetSwitcher::Slot()[Selection]
    +SWidgetSwitcher::Slot()[Confirmation]
    +SWidgetSwitcher::Slot()[Travel]];
 auto FinderLayer=SNew(SOverlay)
  +SOverlay::Slot().HAlign(HAlign_Right)
   [SNew(SBox).Visibility_Lambda([this](){return bFinderVisible?EVisibility::HitTestInvisible:EVisibility::Collapsed;})
    .WidthOverride_Lambda([this](){return (LayoutWidth+Reading.Margin)*1.34f;})
    [SNew(SShade).Side(true)]]
  +SOverlay::Slot().VAlign(VAlign_Center)
   [SNew(SBox).Visibility_Lambda([this](){return Panel==EPanel::Travelling?EVisibility::HitTestInvisible:EVisibility::Collapsed;})
    .HeightOverride_Lambda([this](){return FMath::Min(Reading.Height,Reading.Response+240.f);})
    [SNew(SShade).Side(false)]]
  +SOverlay::Slot().VAlign(VAlign_Bottom)
   [SNew(SBox).Visibility_Lambda([this](){return Panel==EPanel::Notice?EVisibility::HitTestInvisible:EVisibility::Collapsed;})
    .HeightOverride(200)[SNew(SWash).Kind(EWash::Hem)]]
  +SOverlay::Slot()
   [SAssignNew(AdaptivePanel,SBox).Padding(TAttribute<FMargin>::CreateLambda([this](){return FMargin(Reading.Margin,32.f);}))
    [SAssignNew(PanelFrame,SBox)[Contents]]];
 DialogueLayer=BuildDialogueLayer();
 Root=SNew(SOverlay)
  +SOverlay::Slot()[SNew(SDPIScaler).DPIScale_Lambda([this](){return Reading.Scale;})
    .Visibility_Lambda([this](){return Panel==EPanel::Conversation || IsReadingHistory()?EVisibility::Collapsed:EVisibility::SelfHitTestInvisible;})
    [FinderLayer]]
  +SOverlay::Slot()[DialogueLayer.ToSharedRef()];
 HidePanel();return Root.ToSharedRef();
}
void UForestNPCInteractionWidget::NativeTick(const FGeometry& Geometry,float DeltaTime)
{
 Super::NativeTick(Geometry,DeltaTime);if(!PanelFrame.IsValid())return;
 const FVector2D Size=Geometry.GetLocalSize();if(Size.X<=0 || Size.Y<=0)return;
 Reading=ForestFieldLayout::Measure(Size.X,Size.Y);
 if(Panel==EPanel::Conversation || IsReadingHistory())return;
 const float Limit=Panel==EPanel::Confirming?980.f:Panel==EPanel::Selecting?564.f:880.f;
 LayoutWidth=FMath::Max(40.f,FMath::Min(Limit,Reading.Width-2*Reading.Margin));
 PanelFrame->SetWidthOverride(LayoutWidth);
 const float Height=Panel==EPanel::Confirming?760.f:Panel==EPanel::Selecting?584.f:Reading.Response+152.f;
 PanelFrame->SetHeightOverride(Panel==EPanel::Notice?FOptionalSize():FOptionalSize(FMath::Min(Height,Reading.Height-64.f)));
}
void UForestNPCInteractionWidget::HidePanel()
{
 // An idle interaction must not draw a paper background or lay out a notice.
 if(!Root.IsValid() || Root->GetVisibility()==EVisibility::Collapsed)return;
 if(Input)Input->SetText(FText::GetEmpty());
 if(HistoryLines)HistoryLines->ClearChildren();
 SpeakingPersona=NAME_None;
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
void UForestNPCInteractionWidget::ShowConversation(const FString& Name,const FString& Body,const FString& Status,bool Waiting,bool KeepHistory)
{
 if(!Speaker.IsValid())return;
 bPresentingItem=false;
 SetPanel(KeepHistory?EPanel::History:EPanel::Conversation);
 auto* Dialogue=GetGameInstance()?GetGameInstance()->GetSubsystem<UForestNPCDialogueSubsystem>():nullptr;
#if WITH_EDITOR
 if(PreviewDialogue.IsValid())Dialogue=PreviewDialogue.Get();
#endif
 const bool Menu=Dialogue && Dialogue->ShowsMessengerTopics();
 const FString Heading=Dialogue?Dialogue->MessengerHeading():FString();
 const FName Persona=ForestNPCPortraits::CanonicalId(FName(*Name));
 const bool ChangedSpeaker=Persona!=SpeakingPersona;
 if(ChangedSpeaker)Input->SetText(FText::GetEmpty());
 SpeakingPersona=Persona;
 Speaker->SetText(FText::FromString(Name));
 Occupation->SetText(FText::FromString(Persona==TEXT("operator")?ForestLanguage::Pick(TEXT("传信人"),TEXT("Messenger")):
    Persona==TEXT("blacksmith")?ForestLanguage::Pick(TEXT("铁匠"),TEXT("Blacksmith")):
    Persona==TEXT("novelist")?ForestLanguage::Pick(TEXT("小说家"),TEXT("Novelist")):FString()));
 TopicHeading->SetText(FText::FromString(Heading));
 TopicList->SetVisibility(Menu?EVisibility::Visible:EVisibility::Collapsed);
 if(Menu)for(int32 I=0;I<ForestMessenger::TopicCount;++I)
  TopicLabels[I]->SetText(FText::FromString(Dialogue->MessengerTopicLabel(I)));
 bool ResetReading=ChangedSpeaker;
 auto ShowText=[&ResetReading](const TSharedPtr<STextBlock>& Field,const FString& Line)
 {
  const FString Trimmed=ForestDisplayText::Format(Line);
  if(Field->GetText().ToString()!=Trimmed)
  {
   ResetReading=true;
   Field->SetText(FText::FromString(Trimmed));
  }
  Field->SetVisibility(Trimmed.IsEmpty()?EVisibility::Collapsed:EVisibility::HitTestInvisible);
 };
 ShowText(LessonLeadIn,Dialogue?Dialogue->MessengerLeadIn():FString());
 ShowText(Message,Body.IsEmpty() && !Menu?FString::Format(*ForestLanguage::Pick(TEXT("你叫住了 {0}。"),TEXT("You call out to {0}.")),{Name}):Body);
 ShowText(LessonHint,Dialogue?Dialogue->MessengerHint():FString());
 FString TaskHint;if(Dialogue)if(auto* A=GetWorld()->GetSubsystem<UForestAlchemy>())TaskHint=A->TaskStatusForNpc(Dialogue->GetActiveNpcId());
 const bool Routine=Status==TEXT("可以交谈") || Status==TEXT("输入内容，按 Enter 发送") || Status==TEXT("Enter 发送 · Esc 结束") || Status.StartsWith(TEXT("Fawnia 找到了你"));
 const FString Note=Routine?TaskHint:Waiting?ForestLanguage::Pick(TEXT("……"),TEXT("…")):ForestLanguage::Display(Status);
 const bool NewSpeech=ResetReading;
 ShowText(DialogueNote,Note);
 const FString Question=Dialogue?ForestDisplayText::Format(Dialogue->MessengerQuestion()):FString();
 const bool Guided=Menu || !Question.IsEmpty();
 LessonAction->SetText(FText::FromString(Dialogue && Dialogue->IsMessengerNavigation()?
  ForestLanguage::Pick(TEXT("点击继续"),TEXT("Continue")):ForestLanguage::Pick(TEXT("点击回应"),TEXT("Reply"))));
 LessonText->SetText(FText::FromString(Question));
 LessonButton->SetVisibility(!Question.IsEmpty()?EVisibility::Visible:EVisibility::Collapsed);
 const EVisibility Free=Guided?EVisibility::Collapsed:EVisibility::Visible;
 InputRow->SetVisibility(Free);Present->SetVisibility(Free);
 Input->SetHintText(FText::FromString(Waiting?
  ForestLanguage::Pick(TEXT("等待回应中…"),TEXT("Waiting for a reply…")):
  ForestLanguage::Pick(TEXT("在这里输入你想说的话…"),TEXT("Type your reply here…"))));
 Input->SetEnabled(!Waiting && !Guided);Send->SetEnabled(!Waiting && !Guided);
 if(Dialogue && !Waiting && !Guided && Input->GetText().IsEmpty())
 {
  const FString Retry=Dialogue->ConsumeRetryQuestion();
  if(!Retry.IsEmpty())Input->SetText(FText::FromString(Retry));
 }
 if(NewSpeech)Scroll->ScrollToStart();
}
void UForestNPCInteractionWidget::ShowFinderSelection()
{
 if(!Title.IsValid())return;
 bPresentingItem=false;SelectedFee.Reset();SetPanel(EPanel::Selecting);
 Title->SetText(FText::FromString(ForestLanguage::Pick(TEXT("想去见谁？"),TEXT("Who are you looking for?"))));
 Subtitle->SetText(FText::FromString(ForestLanguage::Pick(TEXT("选好同伴，再选一件随身小物。启程时，你要交出它来引路。"),
  TEXT("Choose a companion, then a keepsake. You'll spend it when you set out."))));
 SetKeyboardFocus();
}
void UForestNPCInteractionWidget::ShowFinderConfirmation(const FString& CharacterName,const TArray<FString>& Items)
{
 using namespace ForestJourney;
 using ForestLanguage::Pick;
 if(!Title.IsValid())return;
 DisplayPortraitPersona=ForestNPCPortraits::CanonicalId(FName(*CharacterName));
 bPresentingItem=false;SetPanel(EPanel::Confirming);
 FinderGrid->ClearChildren();FinderList->ScrollToStart();
 Title->SetText(FText::FromString(Pick(TEXT("选一件小物为你引路"),TEXT("Choose an item to guide you"))));
 Subtitle->SetText(FText::FromString(Pick(TEXT("确认启程后，这件小物就会从背包里消失。"),TEXT("The item leaves your bag when you set out."))));
 FinderTargetName->SetText(FText::FromString(FString::Format(*Pick(TEXT("去见 {0}"),TEXT("On the way to {0}")),{CharacterName})));
 ShowSelectedFee(TEXT(""));
 const auto CardWidth=[this](){
  const float Width=LayoutWidth*.58f-24.f;
  const int32 Columns=FMath::Clamp(FMath::FloorToInt((Width+8.f)/144.f),2,4);
  return (Width-8.f*(Columns-1))/Columns;
 };
 for(const FString& Key:Items)
 {
  const auto View=ForestUI::ReadItem(GetWorld(),Key);
  const FString Label=ForestDisplayText::Format(ForestLanguage::Display(View.Name));
  FinderGrid->AddSlot()[SNew(SBox).WidthOverride_Lambda(CardWidth)
   [SNew(SButton).ButtonStyle(&Link()).ContentPadding(FMargin(5,7)).HAlign(HAlign_Fill)
    .ToolTipText(FText::FromString(Label))
    .OnClicked_Lambda([this,Key](){if(Manager.IsValid())Manager->SelectFeeItem(Key);return FReply::Handled();})
    [SNew(SVerticalBox)
     +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ForestTheme::ItemIcon(View.Icon,View.Points,66)]
     +SVerticalBox::Slot().AutoHeight().Padding(0,5,0,2)
      [SNew(STextBlock).Text(FText::FromString(Label)).Font(Font(17)).ColorAndOpacity(Ivory)
       .Tag(TEXT("NpcFinderItemName")).WrapTextAt_Lambda([CardWidth](){return FMath::Max(1.f,CardWidth()-14.f);})
       .WrappingPolicy(ETextWrappingPolicy::AllowPerCharacterWrapping).Justification(ETextJustify::Center)]
     +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Type(17,Gold,ForestLanguage::Display(View.Attribute))]
     +SVerticalBox::Slot().AutoHeight().Padding(4,6,4,0)
      [SNew(SBox).HeightOverride(2)[SNew(SImage).Image(FCoreStyle::Get().GetBrush("WhiteBrush"))
        .ColorAndOpacity_Lambda([this,Key](){return FSlateColor(SelectedFee==Key?Gold:FLinearColor::Transparent);})]]]]];
 }
 if(Items.IsEmpty())FinderItemDescription->SetText(FText::FromString(Pick(TEXT("背包空着呢。先去林间采集一些小物吧。"),TEXT("Your bag is empty. Gather a keepsake in the woods first."))));
 SetKeyboardFocus();
}
void UForestNPCInteractionWidget::ShowSelectedFee(const FString& FeeItem)
{
 if(!FinderFee.IsValid())return;
 SelectedFee=FeeItem;FinderConfirm->SetEnabled(!FeeItem.IsEmpty());FinderDetail->ScrollToStart();
 if(FeeItem.IsEmpty())
 {
  FinderIcon->SetContent(SNullWidget::NullWidget);
  FinderItemName->SetText(FText::FromString(ForestLanguage::Pick(TEXT("选择一件小物"),TEXT("Choose an item"))));
  FinderItemAttribute->SetText(FText::GetEmpty());
  FinderItemDescription->SetText(FText::GetEmpty());FinderFee->SetText(FText::GetEmpty());return;
 }
 const auto View=ForestUI::ReadItem(GetWorld(),FeeItem);
 FinderIcon->SetContent(ForestTheme::ItemIcon(View.Icon,View.Points,116));
 const FString DisplayName=ForestDisplayText::Format(ForestLanguage::Display(View.Name));
 FinderItemName->SetText(FText::FromString(DisplayName));
 FinderItemAttribute->SetText(FText::FromString(ForestLanguage::Display(View.Attribute)));
 FinderItemDescription->SetText(FText::FromString(ForestDisplayText::Format(ForestLanguage::Display(View.Description))));
 FinderFee->SetText(FText::FromString(bPresentingItem?FString():DisplayName+TEXT("  ×1")));
}
void UForestNPCInteractionWidget::ShowTravel(const FString& CharacterName,const FString& FeeItem,const FString& Story,bool Arrived)
{
 if(!TravelTarget.IsValid())return;
 if(Panel==EPanel::Travelling && LastTravelTarget==CharacterName && LastTravelFee==FeeItem && LastTravelStory==Story && bLastTravelArrived==Arrived)return;
 bLastTravelArrived=Arrived;
 TravelHint->SetText(FText::FromString(Arrived?ForestLanguage::Pick(TEXT("E  直接交谈     Esc  离开"),TEXT("E  Talk now     Esc  Leave")):
  ForestLanguage::Pick(TEXT("WASD / Esc  停止跟随"),TEXT("WASD / Esc  Stop following"))));
 LastTravelTarget=CharacterName;LastTravelFee=FeeItem;LastTravelStory=Story;DisplayPortraitPersona=ForestNPCPortraits::CanonicalId(FName(*CharacterName));SetPanel(EPanel::Travelling);
 TravelTarget->SetText(FText::FromString(Arrived?CharacterName:FString::Format(*ForestLanguage::Pick(TEXT("前往 {0} 身边"),TEXT("On the way to {0}")),{CharacterName})));
 TravelStory->SetText(FText::FromString(Story.IsEmpty()?
  (Arrived?ForestLanguage::Pick(TEXT("掌心还留着一点引路的魔法……"),TEXT("A trace of the guiding spell lingers in your palm…")):
   ForestLanguage::Pick(TEXT("小物轻轻一颤，正为你辨认林间的方向……"),TEXT("The keepsake stirs, feeling out a path through the trees…"))):ForestDisplayText::Format(Story)));
 const FString ItemName=ForestDisplayText::Format(ForestUI::ReadItem(GetWorld(),FeeItem).Name);
 TravelFee->SetText(FText::FromString(ForestLanguage::Display(FString::Format(ForestLanguage::Translate(TEXT("已交付　{0} ×1")),{*ItemName}))));
}
void UForestNPCInteractionWidget::LessonClicked(int32 Choice)
{
 if(auto* D=GetGameInstance()->GetSubsystem<UForestNPCDialogueSubsystem>())D->AdvanceMessengerLesson(Choice);
}
void UForestNPCInteractionWidget::FocusInput(){if((TopicList && TopicList->GetVisibility()==EVisibility::Visible) || (LessonButton && LessonButton->GetVisibility()==EVisibility::Visible)){SetKeyboardFocus();return;}if(Input.IsValid() && Input->IsEnabled())FSlateApplication::Get().SetKeyboardFocus(Input,EFocusCause::SetDirectly);}
void UForestNPCInteractionWidget::SendClicked()
{
 if(Manager.IsValid() && Input)
 {
  // A synchronous error callback may restore the question inside SubmitDialogueText.
  const FText Draft=Input->GetText();
  Input->SetText(FText::GetEmpty());
  if(!Manager->SubmitDialogueText(Draft.ToString()) && Input->GetText().IsEmpty())Input->SetText(Draft);
 }
 FocusInput();
}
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
 if(auto* Book=GetWorld()->GetSubsystem<UForestElementCodex>();Book && (Book->IsOpen() || Book->IsTaskJournalOpen()))return;
 if(auto* Bag=GetWorld()->GetSubsystem<UForestHarvestMagic>();Bag && (Bag->IsInventoryOpen() || Bag->InWhisper()))return;
 auto* PC=Player.Get();if(!PC || !PC->GetPawn() || Active.IsValid() || FinderStage==EFinderStage::Travelling || !Widget)return;
 if(auto* View=PC->GetPawn()->FindComponentByClass<UForestIsometricPlayer>();View && View->IsOverviewOpen())return;
 if(auto* Messenger=TutorialMessenger.Get())if(auto* AI=Cast<AForestRoadAIController>(Messenger->GetController()))AI->CancelPlayerApproach();
 TutorialMessenger.Reset();NextDoorCheck=0;FinderStage=EFinderStage::Selecting;PendingFinderPersona=NAME_None;PendingFeeItem.Reset();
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
 using ForestTutorialApproach::EIntent;
 const auto* Alchemy=GetWorld()->GetSubsystem<UForestAlchemy>();
 auto* PC=Player.Get();
 const bool Pending=PC && PC->GetPawn() && Dialogue && !Active.IsValid() && Dialogue->IsFirstDayMessengerTutorialPending();
 const auto Intent=ForestTutorialApproach::Choose(Pending,Pending && Alchemy?Alchemy->GetCabinPresence():-1,UForestTutorial::Blocking(this));
 if(Intent==EIntent::Idle)
 {
  if(auto* Messenger=TutorialMessenger.Get())if(auto* AI=Cast<AForestRoadAIController>(Messenger->GetController()))AI->CancelPlayerApproach();
  TutorialMessenger.Reset();NextDoorCheck=0;return;
 }
 if(!TutorialMessenger.IsValid())
 {
  for(TActorIterator<ACharacter> It(GetWorld());It;++It)if(PersonaId(*It)==TEXT("fawnia") && Cast<AForestRoadAIController>(It->GetController())){TutorialMessenger=*It;break;}
 }
 auto* Messenger=TutorialMessenger.Get();auto* AI=Messenger?Cast<AForestRoadAIController>(Messenger->GetController()):nullptr;if(!Messenger || !AI)return;
 if(Intent==EIntent::WaitOutside)
 {
  if(AI->IsWaitingOutsideCabin())return;
  if(AI->IsApproachingPlayer())AI->CancelPlayerApproach();
  const double Now=GetWorld()->GetTimeSeconds();
  if(Now<NextDoorCheck)return;
  NextDoorCheck=Now+1.;
  const auto* Tutorial=GetWorld()->GetSubsystem<UForestTutorial>();
  FVector Threshold,Outside;
  if(Tutorial && Tutorial->CabinEntrance(PC->GetPawn()->GetActorLocation(),Threshold,Outside))
   AI->WaitOutsideCabin(Threshold,Outside);
  return;
 }
 // An indoor path retry must never delay the first confirmed outdoor frame.
 NextDoorCheck=0;
 if(CanReach(Messenger) && OpenInteraction(Messenger,true)){TutorialMessenger.Reset();return;}
 if(!AI->IsApproachingPlayer())AI->BeginPlayerApproach(PC->GetPawn());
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
  Widget->ShowHistory(ForestDialogue::NpcName(Dialogue->GetActiveNpcId()),FString());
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
 const bool Reading=Widget->IsReadingHistory();
 Widget->ShowConversation(Name,Dialogue->CurrentLine(),Dialogue->GetStatus(),Dialogue->IsWaiting(),Reading);
 if(Reading){Widget->ShowHistory(Name,FString());return;}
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
 Subtitle->SetText(FText::FromString(ForestLanguage::Pick(TEXT("挑一件随身小物给她看。看完后，小物仍在你的背包里。"),TEXT("Choose something to show her. You'll keep the item."))));
 if(Items.IsEmpty())Subtitle->SetText(FText::FromString(ForestLanguage::Pick(TEXT("背包是空的。"),TEXT("Your bag is empty."))));
 SetKeyboardFocus();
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

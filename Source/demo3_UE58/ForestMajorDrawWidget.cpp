#include "ForestMajorDrawWidget.h"

#include "ForestAlchemy.h"
#include "ForestElementCodex.h"
#include "Engine/World.h"
#include "ForestMajorArt.h"
#include "ForestLanguage.h"
#include "ForestUITheme.h"
#include "ForestMorningStyle.h"
#include "ForestFortuneMotion.h"
#include "ForestFortuneText.h"
#include "Brushes/SlateNoResource.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "InputCoreTypes.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "ForestFieldStyle.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
 // Paint in print space. Resizing or changing language never changes the selected effect.
 class SArcanaLight final : public SLeafWidget
 {
 public:
  SLATE_BEGIN_ARGS(SArcanaLight){} SLATE_ARGUMENT(int32,Index) SLATE_END_ARGS()
  void Construct(const FArguments& Args){Index=Args._Index;SetCanTick(false);SetVisibility(EVisibility::HitTestInvisible);}
  void SetTime(float Seconds){Time=Seconds;Invalidate(EInvalidateWidgetReason::Paint);}
  FVector2D ComputeDesiredSize(float) const override{return FVector2D::ZeroVector;}
  int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,
   int32 Layer,const FWidgetStyle& Style,bool) const override
  {
   using V=FVector2f;
   const V Size(G.GetLocalSize());
   const float Unit=FMath::Min(Size.X,Size.Y)*.86f/512.f;
   const V Origin=Size*.5f-V(71,256)*Unit;
   static const FLinearColor Colors[]={
    ForestWorkbenchStyle::Color(TEXT("FFE4AB")),ForestWorkbenchStyle::Color(TEXT("AFDEFF")),
    ForestWorkbenchStyle::Color(TEXT("FFAFB8")),ForestWorkbenchStyle::Color(TEXT("AEF7C6")),
    ForestWorkbenchStyle::Color(TEXT("FF9351")),ForestWorkbenchStyle::Color(TEXT("FFF7F1"))};
   const auto Geo=G.ToPaintGeometry();
   TArray<V> Points;
   ForestFortune::Paint(Index,Time,[&](float X,float Y,float U,float W,ForestFortune::Tone Color,float Alpha,float Weight)
   {
    if(Alpha<.008f)return;
    Points.Reset(2);
    Points.Add(Origin+V(X,Y)*Unit);
    Points.Add(Origin+V(U,W)*Unit);
    FSlateDrawElement::MakeLines(Out,Layer,Geo,Points,ESlateDrawEffect::None,
      Colors[Color].CopyWithNewOpacity(Alpha)*Style.GetColorAndOpacityTint(),true,FMath::Max(1.f,Weight*Unit));
   });
   return Layer;
  }
 private:
  int32 Index=-1;
  float Time=0;
 };

 TSharedRef<SWidget> DrawAction(const FString& Key,const FString& Name,FOnClicked Click,FName Tag)
 {
  // Use the same key outline as the conversation bar without depending on
  // the editor's application style. Only the lettering responds to hover.
  static const FButtonStyle Plain=[](){
   FButtonStyle S;
   S.SetNormal(FSlateNoResource()).SetHovered(FSlateNoResource())
    .SetPressed(FSlateNoResource()).SetDisabled(FSlateNoResource())
    .SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0));
   return S;
  }();
  static const FSlateRoundedBoxBrush KeyLine(FLinearColor::Transparent,4.f,ForestMorning::Gold.CopyWithNewOpacity(.68f),1.f);
  const auto Caption=ForestMorning::Label(Name,19);
  return SNew(SButton).Tag(Tag).ButtonStyle(&Plain).ButtonColorAndOpacity(FLinearColor::Transparent)
   .ContentPadding(FMargin(8,9)).OnClicked(Click).Cursor(EMouseCursor::Hand)
   .OnHovered_Lambda([Caption](){Caption->SetColorAndOpacity(ForestMorning::Gold);})
   .OnUnhovered_Lambda([Caption](){Caption->SetColorAndOpacity(ForestMorning::Cream);})
   [SNew(SHorizontalBox)
    +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,10,0)
     [SNew(SBorder).BorderImage(&KeyLine).Padding(FMargin(8,2))[ForestMorning::Label(Key,17,ForestMorning::Gold)]]
    +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Caption]];
 }
}

void UForestMajorDrawWidget::Configure(FName CardId, const FString& Name,
    int32 Drawn, int32 Limit,
    bool bFirstDraw)
{
    ShownCardId = CardId;
    ShownName = Name;
    ShownDrawn = Drawn;
    ShownLimit = Limit;
    bShowFirstDrawGuide = bFirstDraw;
    RevealAge = 0.0f;
    Refresh();
}

TSharedRef<SWidget> UForestMajorDrawWidget::RebuildWidget()
{
    SetIsFocusable(true);
    TSharedRef<SWidget> Root=SNew(SOverlay)
        + SOverlay::Slot()[SNew(ForestMorning::SMark).Art(ForestMorning::EArt::Veil)]
        + SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Center)
        [SAssignNew(Frame,SBox).WidthOverride(1080).HeightOverride(750)
         [SAssignNew(Body,SVerticalBox)]];
    Refresh();
    return Root;
}

void UForestMajorDrawWidget::Refresh()
{
    if (!Body.IsValid()) return;
    Body->ClearChildren();
    CardMotion.Reset();


    using namespace ForestMorning;
    const float Side = bCompact ? 330.f : 554.f;
    const float CardHeight=Side*.86f;
    const float CardWidth=CardHeight*ForestMajorArt::AspectRatio;
    const FSlateBrush* Brush=ForestMajorArt::BrushFor(ShownCardId);
    TSharedRef<SWidget> Face=Brush
        ? StaticCastSharedRef<SWidget>(SNew(SImage).Image(Brush))
        : StaticCastSharedRef<SWidget>(Label(ShownName,24));
    auto Print=SNew(SOverlay)
       +SOverlay::Slot()[SNew(SMark).Art(EArt::Orbit)]
       +SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
        [SNew(SBorder).Padding(1).BorderImage(ForestTheme::Fill()).BorderBackgroundColor(Gold)
         [SNew(SBox).WidthOverride(CardWidth).HeightOverride(CardHeight)[Face]]];
    Spark.Reset();
    if(Brush)for(int32 Index=0;Index<static_cast<int32>(UE_ARRAY_COUNT(ForestFortune::Ids));++Index)
    {
        if(ShownCardId!=FName(ForestFortune::Ids[Index]))continue;
        auto Light=SNew(SArcanaLight).Index(Index);
        Light->SetTime(RevealAge);
        Spark=Light;
        Print->AddSlot()[Light];
        break;
    }
    TSharedRef<SWidget> Art=SAssignNew(CardMotion,SBox).WidthOverride(Side).HeightOverride(Side)[Print];
    CardMotion->SetRenderOpacity(FMath::Clamp(RevealAge/.6f,0.f,1.f));

    const FString Caption=ShownLimit>0 ?
        FString::Format(*ForestLanguage::Pick(TEXT("今日日运    {0} / {1}"),TEXT("FORTUNE    {0} / {1}")),{ShownDrawn,ShownLimit}):
        FString::Format(*ForestLanguage::Pick(TEXT("今天已抽 {0} 张"),TEXT("Drawn today  {0}")),{ShownDrawn});
    TSharedRef<SVerticalBox> Details=SNew(SVerticalBox);
    Details->AddSlot().AutoHeight().Padding(0,0,0,14)[Sunrise(Caption)];
    Details->AddSlot().AutoHeight().Padding(0,0,0,20)
     [SNew(SHorizontalBox)
      +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom)
       [SNew(SBox).MaxDesiredWidth(bCompact?238.f:305.f)[Label(ShownName,bCompact?31:42)]]
      +SHorizontalBox::Slot().AutoWidth().Padding(14,0,0,6).VAlign(VAlign_Bottom)[Label(ShownCardId.ToString(),20,Gold)]];
    Details->AddSlot().AutoHeight().Padding(0,0,0,18)
        [Label(ForestFortuneText::Verse(ShownCardId),21,Gold)];
    if(bShowFirstDrawGuide)
    {
        Details->AddSlot().AutoHeight().Padding(0,0,0,16)
            [Label(ForestLanguage::Pick(
                TEXT("瓶口的微光在你掌心化作一张塔罗牌。这就是女巫今天的第一张「日运」。牌已收进背包。先翻开魔法书，认一认这张牌吧。等到夜里调药时，再来查它的用法。"),
                TEXT("The glow settles into your palm as a tarot card, your first fortune of the day. It's safe in your bag. Open your spellbook to get to know this card. You can look up how to use it tonight, when you brew.")),19)];
    }
    if(!bShowFirstDrawGuide || (ShownLimit>0 && ShownDrawn>=ShownLimit))
    {
        const FString Status=ForestFortuneText::DrawStatus(ShownDrawn,ShownLimit);
        if(!Status.IsEmpty())Details->AddSlot().AutoHeight().Padding(0,0,0,16)[Label(Status,19)];
    }
    TSharedRef<SWidget> Main=bCompact
      ? StaticCastSharedRef<SWidget>(SNew(SVerticalBox)
        +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Art]
        +SVerticalBox::Slot().AutoHeight().Padding(24,14)[Details])
      : StaticCastSharedRef<SWidget>(SNew(SHorizontalBox)
        +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Art]
        +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(46,0,64,0)[Details]);

    Body->AddSlot().FillHeight(1.f).Padding(0,bCompact?4.f:56.f,0,0)
      [SNew(SScrollBox).Style(&ForestField::ReadingScrollStyle()).ScrollBarAlwaysVisible(false)
       +SScrollBox::Slot()[SNew(SBox).MinDesiredHeight(bCompact?0.f:590.f).VAlign(VAlign_Center)[Main]]];
    auto Actions=SNew(SWrapBox).UseAllottedSize(true).HAlign(HAlign_Right).InnerSlotPadding(FVector2D(12,4));
    Actions->AddSlot()[DrawAction(TEXT("J"),ForestLanguage::Pick(TEXT("查看日运图鉴"),TEXT("Open fortune guide")),
      FOnClicked::CreateLambda([this](){OpenGuide();return FReply::Handled();}),TEXT("FirstFortuneGuide"))];
    Actions->AddSlot()[DrawAction(TEXT("Esc"),ForestLanguage::Pick(TEXT("收起"),TEXT("Close")),
      FOnClicked::CreateLambda([this](){CloseReveal();return FReply::Handled();}),TEXT("CloseFortune"))];
    Body->AddSlot().AutoHeight().Padding(16,8,bCompact?16.f:56.f,28)[Actions];
}

void UForestMajorDrawWidget::NativeTick(const FGeometry& Geometry, float DeltaTime)
{
    Super::NativeTick(Geometry, DeltaTime);
    const FVector2D Available = Geometry.GetLocalSize();
    if (Frame.IsValid() && Available.X > 0.0 && Available.Y > 0.0)
    {
        // Keep the art at its printed ratio. Narrow screens stack it above the scrollable prose.
        const bool bShouldCompact=Available.X<760 || Available.X<Available.Y*.95;
        const float Scale=bShouldCompact?FMath::Min(1.f,float(Available.X)/360.f):
            FMath::Clamp(FMath::Min(float(Available.X)/1080.f,float(Available.Y)/750.f),.68f,1.4f);
        const float Width=FMath::Min(bShouldCompact?570.f:1080.f,float(Available.X)/Scale);
        const float Height=FMath::Min(bShouldCompact?1080.f:750.f,float(Available.Y)/Scale);
        Frame->SetWidthOverride(Width);
        Frame->SetHeightOverride(Height);
        Frame->SetRenderTransformPivot(FVector2D(1,.5));
        Frame->SetRenderTransform(FSlateRenderTransform(Scale));
        if (bCompact != bShouldCompact)
        {
            bCompact = bShouldCompact;
            Refresh();
        }
    }

    const float End=Spark.IsValid()?ForestFortune::Duration:.6f;
    if(RevealAge>=End)return;
    RevealAge = FMath::Min(End, RevealAge + FMath::Max(0.0f, DeltaTime));
    if(Spark)StaticCastSharedPtr<SArcanaLight>(Spark)->SetTime(RevealAge);
    if (CardMotion.IsValid())
    {
        const float Phase = FMath::Clamp(RevealAge / 0.6f, 0.0f, 1.0f);
        const float Eased = Phase * Phase * (3.0f - 2.0f * Phase);
        CardMotion->SetRenderOpacity(Eased);
        CardMotion->SetRenderTransform(FSlateRenderTransform(FVector2D(0.0f, 26.0f * (1.0f - Eased))));
    }
}

FReply UForestMajorDrawWidget::NativeOnPreviewKeyDown(const FGeometry& Geometry,
    const FKeyEvent& Event)
{
    if (Event.GetKey() == EKeys::J){OpenGuide();return FReply::Handled();}
    if (Event.GetKey() == EKeys::Escape)
    {
        CloseReveal();
        return FReply::Handled();
    }
    return Super::NativeOnPreviewKeyDown(Geometry, Event);
}

void UForestMajorDrawWidget::CloseReveal()
{
    if (Owner.IsValid()) Owner->CloseMajorDrawReveal();
    else RemoveFromParent();
}

void UForestMajorDrawWidget::OpenGuide()
{
 auto* Book=GetWorld()?GetWorld()->GetSubsystem<UForestElementCodex>():nullptr;
 if(!Book||!Owner.IsValid())return;const FName Card=ShownCardId;auto* Alchemy=Owner.Get();
 Alchemy->CloseMajorDrawReveal();Book->SelectMajor(Card);Book->OpenTodayMajors();
}

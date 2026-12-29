#pragma once

#include "ForestFieldStyle.h"
#include "ForestFieldLayout.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SDPIScaler.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SScrollBox.h"

// Auxiliary pages use the same ink wash, type and scale as the field dialogue.
// The header and actions stay outside the scrollable text in both languages.
namespace ForestMenuStyle
{
 inline TSharedRef<STextBlock> Copy(const FString& Value,int32 Px=20,const FLinearColor& Tint=ForestField::Ivory)
 {
  auto Line=ForestField::Type(Px,Tint,Value);
  Line->SetAutoWrapText(true);
  return Line;
 }

 inline TSharedRef<SWidget> Fit(TSharedRef<SWidget> Child)
 {
  return SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
   .HAlign(HAlign_Left).VAlign(VAlign_Center)[Child];
 }

 inline const FButtonStyle& ActionStyle(bool Primary)
 {
  using namespace ForestField;
  static const auto MakeStyle=[](bool Bright)
  {
   FButtonStyle S;
   S.SetNormal(FSlateRoundedBoxBrush(Gold.CopyWithNewOpacity(Bright ? .14f : .035f),3.f,
     Gold.CopyWithNewOpacity(Bright ? .74f : .29f),1.f));
   S.SetHovered(FSlateRoundedBoxBrush(Gold.CopyWithNewOpacity(.20f),3.f,Gold,1.f));
   S.SetPressed(FSlateRoundedBoxBrush(Gold.CopyWithNewOpacity(.28f),3.f,Gold,1.f));
   S.SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0));
   return S;
  };
  static const FButtonStyle Plain=MakeStyle(false),Accent=MakeStyle(true);
  return Primary?Accent:Plain;
 }

 inline TSharedRef<SButton> Action(const FString& Label,FOnClicked Click,bool Primary=false)
 {
  return SNew(SButton).ButtonStyle(&ActionStyle(Primary)).ContentPadding(FMargin(13,9))
   .HAlign(HAlign_Center).VAlign(VAlign_Center).OnClicked(Click)
   [Fit(ForestField::Type(20,Primary?ForestField::Gold:ForestField::Ivory,Label))];
 }

 inline TSharedRef<SWidget> Languages(TAttribute<FString> Current,TFunction<void(const FString&)> Select)
 {
  auto Choices=SNew(SHorizontalBox);
  for(const FString& Locale:{FString(TEXT("zh-Hans")),FString(TEXT("en"))})
  {
   const bool English=Locale==TEXT("en");
   Choices->AddSlot().FillWidth(1).Padding(English?6:0,0,English?0:6,0)
    [SNew(SButton).ButtonStyle(&ActionStyle(false)).ContentPadding(0).HAlign(HAlign_Fill)
     .OnClicked_Lambda([Select,Locale](){Select(Locale);return FReply::Handled();})
     [SNew(SVerticalBox)
      +SVerticalBox::Slot().AutoHeight().Padding(8,14).HAlign(HAlign_Center)
       [Fit(ForestField::Type(23,ForestField::Ivory,English?TEXT("English"):TEXT("中文")))]
      +SVerticalBox::Slot().AutoHeight()
       [SNew(SBox).HeightOverride(3)[SNew(SImage).Image(ForestTheme::Fill())
        .ColorAndOpacity_Lambda([Current,Locale](){
         return FSlateColor(Current.Get()==Locale?ForestField::Gold:FLinearColor::Transparent);
        })]]]];
  }
  return Choices;
 }

 // This widget is allotted the viewport. Only its inner panel is width-limited.
 // Resize in place, so a resize cannot clear an unfinished endpoint or password.
 class SDockedPane final : public SCompoundWidget
 {
 public:
  SLATE_BEGIN_ARGS(SDockedPane) : _Width(500.f), _Height(280.f), _BottomRight(false) {}
   SLATE_ARGUMENT(float,Width)
   SLATE_ARGUMENT(float,Height)
   SLATE_ARGUMENT(bool,BottomRight)
   SLATE_DEFAULT_SLOT(FArguments,Content)
  SLATE_END_ARGS()
  void Construct(const FArguments& Args)
  {
   SetCanTick(true);
   MaxWidth=Args._Width;
   MaxHeight=Args._Height;
   ChildSlot
   [SNew(SDPIScaler).DPIScale_Lambda([this](){return Scale;})
    [SNew(SOverlay)
     +SOverlay::Slot().Padding(24).HAlign(Args._BottomRight?HAlign_Right:HAlign_Left)
      .VAlign(Args._BottomRight?VAlign_Bottom:VAlign_Center)
      [SAssignNew(Bounds,SBox).WidthOverride(MaxWidth).HeightOverride(MaxHeight)
       [SNew(SOverlay)
        +SOverlay::Slot()[SNew(ForestField::SWash).Kind(ForestField::EWash::Sidebar)]
        +SOverlay::Slot().Padding(26,20)[Args._Content.Widget]]]]];
  }
  virtual void Tick(const FGeometry& Geometry,const double Time,const float Delta) override
  {
   SCompoundWidget::Tick(Geometry,Time,Delta);
   const FVector2D Size=Geometry.GetLocalSize();
   if(Size.X<=0 || Size.Y<=0)return;
   const auto Layout=ForestFieldLayout::Measure(Size.X,Size.Y);
   Scale=Layout.Scale;
   Bounds->SetWidthOverride(FMath::Clamp(Layout.Width-48.f,1.f,MaxWidth));
   Bounds->SetHeightOverride(FMath::Clamp(Layout.Height-48.f,1.f,MaxHeight));
  }
 private:
  float MaxWidth=0,MaxHeight=0,Scale=1;
  TSharedPtr<SBox> Bounds;
 };

 inline TSharedRef<SWidget> PageBody(const FString& Title,TSharedRef<SWidget> Body,TSharedRef<SWidget> Actions)
 {
  return SNew(SVerticalBox)
   +SVerticalBox::Slot().AutoHeight()[Fit(ForestField::Type(32,ForestField::Gold,Title))]
   +SVerticalBox::Slot().AutoHeight().Padding(0,12,0,16)[ForestField::Rule()]
   +SVerticalBox::Slot().FillHeight(1)[SNew(SScrollBox)+SScrollBox::Slot().Padding(0,0,8,0)[Body]]
   +SVerticalBox::Slot().AutoHeight().Padding(0,14,0,0)[Actions];
 }
}

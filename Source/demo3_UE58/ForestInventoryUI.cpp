#include "ForestHarvestMagic.h"
#include "ForestAlchemy.h"
#include "ForestElementCodex.h"
#include "ForestLanguage.h"
#include "ForestFieldStyle.h"
#include "ForestDisplayText.h"
#include "ForestMorningStyle.h"
#include "ForestMajorArt.h"
#include "ForestFortuneText.h"
#include "ForestItemNarrativePolicy.h"
#include "ForestAlchemyGuide.h"
#include "AlchemyGameplaySubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Fonts/FontMeasure.h"
#include "Brushes/SlateNoResource.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Widgets/Layout/SDPIScaler.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"

namespace ForestBag
{
 using namespace ForestField;
 using ForestLanguage::Pick;
 int32 Index(EAlchemyElement E){return E==EAlchemyElement::Fire?0:E==EAlchemyElement::Wind?1:2;}
 FLinearColor Tint(int32 E)
 {
  return E==0?Color(TEXT("FFAE86")):E==1?Color(TEXT("C7E6BB")):E==2?Color(TEXT("A5DDFA")):Gold;
 }
 FString Element(int32 E)
 {
  switch(E)
  {
   case 0:return Pick(TEXT("火"),TEXT("Fire"));
   case 1:return Pick(TEXT("风"),TEXT("Wind"));
   case 2:return Pick(TEXT("水"),TEXT("Water"));
   default:return Pick(TEXT("其他"),TEXT("Other"));
  }
 }
 TSharedRef<STextBlock> Copy(const FString& Text,int32 Size=20,FLinearColor Ink=Ivory,bool Center=false)
 {
  auto L=Type(Size,Ink,Text);
  L->SetAutoWrapText(true);
  if(Center)L->SetJustification(ETextJustify::Center);
  return L;
 }
 const FButtonStyle& Link()
 {
  static const FButtonStyle S=[]{
   FButtonStyle B;
   B.SetNormal(FSlateNoResource()).SetDisabled(FSlateNoResource());
   B.SetHovered(FSlateRoundedBoxBrush(Gold.CopyWithNewOpacity(.10f),5.f));
   B.SetPressed(FSlateRoundedBoxBrush(Gold.CopyWithNewOpacity(.18f),5.f));
   B.SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0));
   return B;
  }();
  return S;
 }
 const FSlateBrush* Selection(bool Active)
 {
  static const FSlateNoResource Blank;
  static const FSlateRoundedBoxBrush Highlight(Gold.CopyWithNewOpacity(.07f),8.f,Gold.CopyWithNewOpacity(.82f),1.f);
  if(Active)return &Highlight;
  return &Blank;
 }
 TSharedRef<SWidget> Command(const FString& Caption,FOnClicked Handler)
 {
  return SNew(SButton).ButtonStyle(&Link()).ContentPadding(FMargin(10,8)).Cursor(EMouseCursor::Hand)
   .OnClicked(Handler)[Type(20,Gold,Caption)];
 }
 TSharedRef<SWidget> Ring(TSharedRef<SWidget> Object,float Side)
 {
  return SNew(SBox).WidthOverride(Side).HeightOverride(Side)
   [SNew(SOverlay)
    +SOverlay::Slot()[SNew(ForestMorning::SMark).Art(ForestMorning::EArt::Orbit)]
    +SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)[Object]];
 }
 TSharedRef<SWidget> Card(FName Id,float H)
 {
  if(const FSlateBrush* Art=ForestMajorArt::BrushFor(Id))
   return SNew(SBox).WidthOverride(H*ForestMajorArt::AspectRatio).HeightOverride(H)[SNew(SImage).Image(Art)];
  return Type(25,Gold,Id.ToString());
 }
}

// A result stays attached to the bottom of the world. A late name/translation
// only updates the existing result if its immutable item id still matches.
TSharedRef<SWidget> UForestHarvestNoticeWidget::RebuildWidget()
{
 using namespace ForestBag;
 auto Prompt=LiveLabel(20,Gold,TEXT("已收入背包"),TEXT("Added to your bag"));
 const auto IconSize=[this](){return FMath::Clamp(Layout.Width*.16f,108.f,242.f);};
 const auto Gap=[this](){return Layout.Width<900.f?14.f:46.f;};
 const auto ReceiptWidth=[this](){return FMath::Min(1536.f,Layout.Width-Layout.Margin*2.f);};
 // Derive wrapping from the stable panel, not the previous desired width of
 // an item that may have been only one word before its name arrived.
 const auto ProseWidth=[this,ReceiptWidth,IconSize,Gap](){
  const float Commands=Layout.Width<1100.f?0.f:260.f;
  return FMath::Max(360.f,ReceiptWidth()-IconSize()-Gap()-Commands-26.f);
 };
 ItemName=Type(44,Ivory);Attribute=Type(24,Gold);Text=Type(23,Ivory);
 ItemName->SetWrapTextAt(TAttribute<float>::CreateLambda([ProseWidth](){return ProseWidth()-184.f;}));
 Text->SetWrapTextAt(TAttribute<float>::CreateLambda(ProseWidth));
 for(const auto& Line:{ItemName,Text})
 {
  Line->SetAutoWrapText(false);
  Line->SetWrappingPolicy(ETextWrappingPolicy::AllowPerCharacterWrapping);
  Line->SetApplyLineHeightToBottomLine(false);
 }
 auto Title=SNew(SHorizontalBox);
 Title->AddSlot().AutoWidth().VAlign(VAlign_Center)[ItemName.ToSharedRef()];
 Title->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(18,0,0,0)
  [SNew(SHorizontalBox)
   +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
    [SNew(SBox).WidthOverride(20).HeightOverride(24)
     [SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
      [SNew(SBox).WidthOverride(32).HeightOverride(42)
       [SNew(ForestMorning::SMark).Art(ForestMorning::EArt::Pointer)]]]]
   +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12,0,0,0)[Attribute.ToSharedRef()]];
 auto CopyColumn=SNew(SVerticalBox)
  +SVerticalBox::Slot().AutoHeight()[Prompt]
  +SVerticalBox::Slot().AutoHeight().Padding(0,5)[Title]
  +SVerticalBox::Slot().AutoHeight().Padding(0,8,0,0)[Text.ToSharedRef()];
 auto Shortcut=[](bool Bag)->TSharedRef<SWidget>
 {
  static const FSlateRoundedBoxBrush Outline(FLinearColor::Transparent,4.f,Gold.CopyWithNewOpacity(.65f),1.f);
  return SNew(SHorizontalBox)
   +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
    [SNew(SBorder).BorderImage(&Outline).Padding(FMargin(7,2))[Type(17,Ivory,Bag?TEXT("B"):TEXT("Esc"))]]
   +SHorizontalBox::Slot().AutoWidth().Padding(10,0,0,0).VAlign(VAlign_Center)
    [LiveLabel(19,Ivory,Bag?TEXT("查看背包"):TEXT("继续采集"),Bag?TEXT("Open bag"):TEXT("Keep gathering"))];
 };
 return SNew(SDPIScaler).DPIScale_Lambda([this](){return Layout.Scale;})
  [SNew(SOverlay)
   +SOverlay::Slot().VAlign(VAlign_Bottom)
    [SNew(SOverlay)
     +SOverlay::Slot()[SNew(SWash).Kind(EWash::Dialogue)]
     +SOverlay::Slot().HAlign(HAlign_Center).Padding(18,64,18,40)
      [SAssignNew(Frame,SBox).Tag(TEXT("ForestHarvestReceipt"))
       .WidthOverride_Lambda(ReceiptWidth)
       [SNew(SVerticalBox)
        +SVerticalBox::Slot().AutoHeight()
         [SNew(SHorizontalBox)
          +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
           .Padding(TAttribute<FMargin>::CreateLambda([Gap](){return FMargin(0,0,Gap(),0);}))
           [SNew(SBox).WidthOverride_Lambda(IconSize).HeightOverride_Lambda(IconSize)
            [SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
             [Ring(SAssignNew(ElementImage,SBox),242)]]]
          +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
           [SNew(SBox).MaxDesiredHeight_Lambda([this](){return Layout.Height*.56f;})
            [SNew(SScrollBox).Style(&ForestField::ReadingScrollStyle())+SScrollBox::Slot()[CopyColumn]]]
          +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
           [SNew(SVerticalBox).Visibility_Lambda([this](){return Layout.Width<1100?EVisibility::Collapsed:EVisibility::SelfHitTestInvisible;})
            +SVerticalBox::Slot().AutoHeight().Padding(30,0,0,20)[Shortcut(true)]
            +SVerticalBox::Slot().AutoHeight().Padding(30,0,0,0)[Shortcut(false)]]]
        +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)
         [SNew(SHorizontalBox).Visibility_Lambda([this](){return Layout.Width<1100?EVisibility::SelfHitTestInvisible:EVisibility::Collapsed;})
          +SHorizontalBox::Slot().AutoWidth().Padding(0,12,20,0)[Shortcut(true)]
          +SHorizontalBox::Slot().AutoWidth().Padding(0,12,0,0)[Shortcut(false)]]]]]];
}
void UForestHarvestNoticeWidget::ShowItem(const FForestMagicItem& RawItem)
{
 using namespace ForestBag;
 if(!Text || !ElementImage)return;
 FForestMagicItem Item=RawItem;
 ForestItemNarrativePolicy::LocalizeDisplay(Item,ForestLanguage::IsEnglish());
 const int32 E=Index(Item.Element);
 ElementImage->SetContent(ForestTheme::ItemIcon(E,Item.PipValue,137));
 ItemName->SetText(FText::FromString(ForestDisplayText::Format(ForestLanguage::Display(Item.Name))));
 Attribute->SetColorAndOpacity(Gold);
 Attribute->SetText(FText::FromString(Element(E)+TEXT("  ")+FString::FromInt(Item.PipValue)));
 const bool Shell=Item.SourceMushroom==TEXT("Region_Water_Shell");
 const FString Source=Shell?Pick(TEXT("贝壳"),TEXT("shell")):Pick(TEXT("蘑菇"),TEXT("mushroom"));
 const FString Origin=FString::Format(*Pick(TEXT("{0}化作星尘，魔法书从中提炼出{1}。"),TEXT("The {0} crumbles into stardust. Your spellbook draws out {1}.")),{Source,Element(E)});
 const FString Description=ForestDisplayText::Format(Item.Description);
 Text->SetText(FText::FromString(Item.bNamingPending || Description.IsEmpty()?Origin:Description));
}
void UForestHarvestNoticeWidget::NativeTick(const FGeometry& G,float DT)
{
 Super::NativeTick(G,DT);
 const auto S=G.GetLocalSize();
 if(S.X>0 && S.Y>0)Layout=ForestFieldLayout::Measure(S.X,S.Y);
}

TSharedRef<SWidget> UForestMagicInventoryWidget::RebuildWidget()
{
 using namespace ForestBag;
 SetIsFocusable(true);
 auto Tab=[this](bool Major,const FString& Label)
 {
  return SNew(SButton).ButtonStyle(&Link()).ContentPadding(FMargin(10,7)).Cursor(EMouseCursor::Hand)
   .OnClicked_Lambda([this,Major](){SwitchTab(Major);return FReply::Handled();})
   [SNew(STextBlock).Font(Font(22)).Text(FText::FromString(Label))
    .ColorAndOpacity_Lambda([this,Major](){return FSlateColor(Major==bMajorsTab?Gold:Ivory);})];
 };
 auto Header=SNew(SHorizontalBox)
  +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
   [SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly).HAlign(HAlign_Left)
    [SAssignNew(CapacityLabel,STextBlock).Font(Font(32)).ColorAndOpacity(Ivory)]]
  +SHorizontalBox::Slot().AutoWidth()[Tab(false,Pick(TEXT("元素小物"),TEXT("Items")))]
  +SHorizontalBox::Slot().AutoWidth().Padding(8,0,0,0)[Tab(true,Pick(TEXT("今日日运"),TEXT("Fortunes")))];
 auto Footer=SNew(SHorizontalBox)
  +SHorizontalBox::Slot().AutoWidth()[Command(TEXT("‹"),FOnClicked::CreateLambda([this](){StepSelection(-1);return FReply::Handled();}))]
  +SHorizontalBox::Slot().AutoWidth()[Command(TEXT("›"),FOnClicked::CreateLambda([this](){StepSelection(1);return FReply::Handled();}))]
  +SHorizontalBox::Slot().FillWidth(1).HAlign(HAlign_Left).Padding(12,0)
   [Command(Pick(TEXT("J   翻开魔法书"),TEXT("J   Spellbook")),FOnClicked::CreateLambda([this](){ReadGuide();return FReply::Handled();}))]
  +SHorizontalBox::Slot().AutoWidth()
   [Command(Pick(TEXT("B / Esc   合上背包"),TEXT("B / Esc   Close bag")),FOnClicked::CreateLambda([this](){Close();return FReply::Handled();}))];
 return SNew(SDPIScaler).DPIScale_Lambda([this](){return Layout.Scale;})
  [SNew(SOverlay)
   +SOverlay::Slot()[SNew(SWash).Kind(EWash::Sidebar)]
   +SOverlay::Slot().HAlign(HAlign_Center)
    [SNew(SBox).WidthOverride_Lambda([this](){return FMath::Min(1640.f,Layout.Width-Layout.Margin*2);})
     [SNew(SVerticalBox)
      +SVerticalBox::Slot().AutoHeight().Padding(0,28,0,15)[Header]
      +SVerticalBox::Slot().AutoHeight()[Rule()]
      +SVerticalBox::Slot().FillHeight(1).Padding(0,18)[SAssignNew(BagBody,SBox)]
      +SVerticalBox::Slot().AutoHeight()[Rule()]
      +SVerticalBox::Slot().AutoHeight().Padding(0,12,0,24)[Footer]]]
   +SOverlay::Slot()
    [SAssignNew(Zoom,SBox).Visibility_Lambda([this](){return bMajorArtExpanded?EVisibility::Visible:EVisibility::Collapsed;})]];
}
void UForestMagicInventoryWidget::NativeTick(const FGeometry& G,float DT)
{
 Super::NativeTick(G,DT);
 const auto S=G.GetLocalSize();if(S.X<=0 || S.Y<=0)return;
 Layout=ForestFieldLayout::Measure(S.X,S.Y);
 const bool Narrow=Layout.Width<1040;
 if(Narrow!=bCompact){bCompact=Narrow;Refresh();}
}
void UForestMagicInventoryWidget::OpenGatheredItem(const FString& Key)
{
 if(!Key.IsEmpty()){bMajorsTab=false;Selected=Key;}
 bMajorArtExpanded=false;
 Refresh();
}
void UForestMagicInventoryWidget::SwitchTab(bool Major)
{
 if(Major==bMajorsTab)return;
 bMajorsTab=Major;bMajorArtExpanded=false;Refresh();
}
void UForestMagicInventoryWidget::Refresh()
{
 using namespace ForestBag;
 if(!Owner.IsValid() || !BagBody)return;
 const auto* Alchemy=GetWorld()->GetSubsystem<UForestAlchemy>();
 const auto Cards=Alchemy?Alchemy->GetTodayMajors():TArray<FForestDailyMajor>();
 const FString Count=bMajorsTab?FString::FromInt(Cards.Num()):FString::Printf(TEXT("%d / %d"),Owner->ElementCount(),Owner->Capacity());
 CapacityLabel->SetText(FText::FromString((bMajorsTab?Pick(TEXT("今日日运"),TEXT("Daily fortunes")):Pick(TEXT("背包"),TEXT("Inventory")))+TEXT("     ")+Count));
 DisplayOrder.Reset();
 auto Shelf=SNew(SVerticalBox);
 auto DetailHost=SAssignNew(Details,SBox);
 auto DetailScroll=SNew(SScrollBox).Style(&ForestField::ReadingScrollStyle());
 if(!bMajorsTab || !bCompact)DetailScroll->AddSlot()[DetailHost];
 if(bMajorsTab)
 {
  auto CardsRow=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(12,10));
  for(const auto& C:Cards)
  {
   const FString Key=C.InstanceId;
   DisplayOrder.Add(Key);
   CardsRow->AddSlot()
    [SNew(SButton).ButtonStyle(&Link()).ContentPadding(0).Cursor(EMouseCursor::Hand)
     .OnClicked_Lambda([this,Key](){SelectMajor(Key);return FReply::Handled();})
     [SNew(SBorder).Padding(6).BorderImage_Lambda([this,Key](){return Selection(SelectedMajor==Key);})
      [Card(C.CardId,bCompact?122.f:172.f)]]];
  }
  Shelf->AddSlot().AutoHeight()[CardsRow];
  if(bCompact)Shelf->AddSlot().AutoHeight().Padding(0,12,0,0)[DetailHost];
  if(!Cards.IsEmpty())
  {
   Shelf->AddSlot().AutoHeight().Padding(0,12)[Copy(Pick(TEXT("每张限用一次，次日失效。"),TEXT("Single use. Expires at dawn.")),18,Soft)];
   Shelf->AddSlot().AutoHeight()[Rule()];
  }
  Shelf->AddSlot().AutoHeight().Padding(0,14,0,0)[SAssignNew(Instructions,SBox)];
  auto Art=SAssignNew(LargeArt,SBox);
  if(Cards.IsEmpty())
  {
   SelectedMajor.Reset();bMajorArtExpanded=false;
   const bool Spent=Alchemy && Alchemy->GetTodayDrawCount()>0;
   BagBody->SetContent(SNew(SBox).VAlign(VAlign_Center)
    [Copy(Spent?Pick(TEXT("今天抽到的日运都已用于调药。"),TEXT("You've used all the fortunes you drew today.")):
     Pick(TEXT("今天还没有抽取日运。"),TEXT("You haven't drawn a fortune today.")),24,Soft,true)]);
   return;
  }
  if(bCompact)
  {
   BagBody->SetContent(SNew(SVerticalBox)
    +SVerticalBox::Slot().FillHeight(.48f)[Art]
    +SVerticalBox::Slot().FillHeight(.52f)[SNew(SScrollBox).Style(&ForestField::ReadingScrollStyle())+SScrollBox::Slot().Padding(0,12)[Shelf]]);
  }
  else
  {
   BagBody->SetContent(SNew(SHorizontalBox)
    +SHorizontalBox::Slot().FillWidth(.325f)[SNew(SScrollBox).Style(&ForestField::ReadingScrollStyle())+SScrollBox::Slot()[Shelf]]
    +SHorizontalBox::Slot().FillWidth(.42f).Padding(12,0)[Art]
    +SHorizontalBox::Slot().FillWidth(.255f).VAlign(VAlign_Center)[DetailScroll]);
  }
  SelectMajor(DisplayOrder.Contains(SelectedMajor)?SelectedMajor:DisplayOrder[0]);
  return;
 }
 bMajorArtExpanded=false;
 struct FItemRow { FString Key,Name;int32 Group=3,Value=0; };
 TArray<FItemRow> Items;
 for(const auto& Pair:Owner->ReadBag())
 {
  if(Pair.Value<=0)continue;
  if(ForestLanguage::IsEnglish())Owner->EnsureEnglishItem(Pair.Key);
  FForestMagicItem I;
  const bool Known=Owner->FindItem(Pair.Key,I);
  Items.Add(FItemRow{Pair.Key,ForestDisplayText::Format(Known?I.Name:ForestLanguage::Display(Pair.Key)),Known?Index(I.Element):3,Known?I.PipValue:0});
 }
 Items.Sort([](const FItemRow& A,const FItemRow& B){
  if(A.Group!=B.Group)return A.Group<B.Group;
  if(A.Value!=B.Value)return A.Value<B.Value;
  return A.Key<B.Key;
 });
 // Keep the grid aligned across elements. Reserve room for the widest localized
 // name up to a reasonable column width, then wrap at the existing font size.
 const auto ItemFont=Font(17);
 const auto Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
 float CellWidth=bCompact?100.f:126.f;
 for(const auto& Item:Items)
  CellWidth=FMath::Max(CellWidth,float(Measure->Measure(Item.Name,ItemFont).X)+8.f);
 CellWidth=FMath::Min(CellWidth,bCompact?164.f:184.f);
 for(int32 Group=0;Group<=3;++Group)
 {
  auto Row=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(8,8));
  int32 N=0;
  for(const auto& Item:Items)
  {
   if(Item.Group!=Group)continue;
   ++N;
   const FString Key=Item.Key;
   DisplayOrder.Add(Key);
   const auto Ink=Tint(Group);
   const float Side=bCompact?68.f:92.f;
   TSharedRef<SWidget> Icon=Group<3?ForestTheme::ItemIcon(Group,Item.Value,Side):StaticCastSharedRef<SWidget>(Type(26,Ink,TEXT("◇")));
   Row->AddSlot()
    [SNew(SButton).ButtonStyle(&Link()).ContentPadding(0).Cursor(EMouseCursor::Hand)
     .OnClicked_Lambda([this,Key](){Select(Key);return FReply::Handled();})
     .ToolTipText(FText::FromString(Item.Name))
     [SNew(SBorder).BorderImage_Lambda([this,Key](){return Selection(Selected==Key);}).Padding(FMargin(8,6))
      [SNew(SBox).WidthOverride(CellWidth)[SNew(SVerticalBox)
       +SVerticalBox::Slot().AutoHeight()[SNew(SOverlay)
        +SOverlay::Slot().HAlign(HAlign_Center)[Icon]
        +SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom)
         [Type(22,Ink,Group<3?FString::FromInt(Item.Value):FString())]]
       +SVerticalBox::Slot().AutoHeight().Padding(0,4,0,0)
        [SNew(STextBlock).Font(ItemFont).ColorAndOpacity(Ivory).Justification(ETextJustify::Center)
         .WrapTextAt(CellWidth-4.f).WrappingPolicy(ETextWrappingPolicy::AllowPerCharacterWrapping)
         .Text(FText::FromString(Item.Name))]]]]];
  }
  if(Group==3 && !N)continue;
  Shelf->AddSlot().AutoHeight().Padding(0,8,8,9)
   [SNew(SHorizontalBox)
    +SHorizontalBox::Slot().AutoWidth().Padding(0,0,16,0)[Type(20,Tint(Group),Element(Group)+TEXT("    ")+FString::FromInt(N))]
    +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[Rule()]];
  Shelf->AddSlot().AutoHeight().Padding(0,0,0,8)[Row];
 }
 auto Shelves=SNew(SScrollBox).Style(&ForestField::ReadingScrollStyle())+SScrollBox::Slot()[Shelf];
 if(bCompact)
  BagBody->SetContent(SNew(SVerticalBox)
   +SVerticalBox::Slot().FillHeight(1)[Shelves]
   +SVerticalBox::Slot().AutoHeight().Padding(0,8)[Rule()]
   +SVerticalBox::Slot().FillHeight(1)[DetailScroll]);
 else
  BagBody->SetContent(SNew(SHorizontalBox)
   +SHorizontalBox::Slot().FillWidth(.60f)[Shelves]
   +SHorizontalBox::Slot().FillWidth(.40f).Padding(36,0,0,0).VAlign(VAlign_Center)[DetailScroll]);
 if(DisplayOrder.IsEmpty())
 {
  Selected.Reset();
  Details->SetContent(Copy(Pick(TEXT("背包是空的。"),TEXT("Your bag is empty.")),24,Soft,true));
 }
 else Select(DisplayOrder.Contains(Selected)?Selected:DisplayOrder[0]);
}

void UForestMagicInventoryWidget::SelectMajor(const FString& Id)
{
 using namespace ForestBag;
 auto* A=GetWorld()->GetSubsystem<UForestAlchemy>();
 if(!A || !LargeArt || !Details || !Instructions || !Zoom)return;
 for(const auto& C:A->GetTodayMajors())if(C.InstanceId==Id)
 {
  FAlchemyCardDefinition D;if(!A->GetMajorDefinition(C.CardId,D))return;
  SelectedMajor=Id;
  const auto Name=ForestAlchemyGuide::Name(D.Id,D.Name);
  auto* GI=GetWorld()->GetGameInstance();
  auto* Gameplay=GI?GI->GetSubsystem<UAlchemyGameplaySubsystem>():nullptr;
  FForestMajorGuide Guide;
  auto How=SNew(SVerticalBox);
  auto Section=[&How](const FString& Heading,const FString& Paragraph)
  {
   if(Paragraph.IsEmpty())return;
   How->AddSlot().AutoHeight().Padding(0,0,0,6)[Copy(Heading,20,Gold)];
   How->AddSlot().AutoHeight().Padding(0,0,0,18)[Copy(ForestLanguage::Display(Paragraph),19)];
  };
  if(ForestAlchemyGuide::Major(Gameplay,D.Id,Guide))
  {
   Section(Pick(TEXT("怎么使用"),TEXT("How to use")),Guide.HowToUse);
   Section(Pick(TEXT("示例"),TEXT("Worked example")),Guide.Example);
   Section(Pick(TEXT("前面接「恶魔」时"),TEXT("After the Devil")),Guide.Reverse);
   Section(Pick(TEXT("放置提醒"),TEXT("Placement notes")),Guide.Caution);
  }
  else Section(Pick(TEXT("炼药用法"),TEXT("Brewing instructions")),D.Description);
  How->AddSlot().AutoHeight()[Copy(Pick(TEXT("占 1 个槽位"),TEXT("Uses 1 slot")),18,Soft)];
  Instructions->SetContent(How);
  LargeArt->SetContent(SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
   [Ring(SNew(SButton).ButtonStyle(&Link()).ContentPadding(0).Cursor(EMouseCursor::Hand)
    .ToolTipText(FText::FromString(Pick(TEXT("放大牌面"),TEXT("Enlarge card"))))
    .OnClicked_Lambda([this](){bMajorArtExpanded=true;return FReply::Handled();})
    [Card(D.Id,656)],760)]);
  Details->SetContent(SNew(SVerticalBox)
   +SVerticalBox::Slot().AutoHeight()[Copy(D.Id.ToString(),23,Gold,bCompact)]
   +SVerticalBox::Slot().AutoHeight().Padding(0,6,0,16)[Copy(Name,38,Ivory,bCompact)]
   +SVerticalBox::Slot().AutoHeight()[Rule()]
   +SVerticalBox::Slot().AutoHeight().Padding(0,16)[Copy(ForestFortuneText::Verse(D.Id),23,Gold,bCompact)]);
  Zoom->SetContent(SNew(SButton).ButtonStyle(&Link()).HAlign(HAlign_Fill).VAlign(VAlign_Fill).ContentPadding(0)
   .OnClicked_Lambda([this](){bMajorArtExpanded=false;return FReply::Handled();})
   [SNew(SOverlay)
    +SOverlay::Slot()[SNew(SWash).Kind(EWash::Sidebar)]
    +SOverlay::Slot().Padding(20,32,20,68)[SNew(SScaleBox).Stretch(EStretch::ScaleToFit)[Card(D.Id,840)]]
    +SOverlay::Slot().VAlign(VAlign_Bottom).HAlign(HAlign_Center).Padding(0,0,0,24)
     [Type(18,Gold,Pick(TEXT("Esc   收起牌面"),TEXT("Esc   Close card")))]]);
  return;
 }
}
void UForestMagicInventoryWidget::Select(const FString& Key)
{
 using namespace ForestBag;
 if(!Owner.IsValid() || !Details)return;
 Selected=Key;FForestMagicItem Item;
 if(!Owner->FindItem(Key,Item))
 {
  Details->SetContent(SNew(SVerticalBox)
   +SVerticalBox::Slot().AutoHeight()[Copy(ForestLanguage::Display(Key),30,Gold,true)]
   +SVerticalBox::Slot().AutoHeight().Padding(0,14)[Copy(Pick(TEXT("魔法书里还没有这件物品的记载。"),
    TEXT("Your spellbook has no entry for this item yet.")),19,Soft,true)]);
  return;
 }
 const int32 E=Index(Item.Element);
 const auto Accent=Tint(E);
 const float Side=bCompact?148.f:360.f;
 auto Art=Ring(ForestTheme::ItemIcon(E,Item.PipValue,Side*.68f),Side);
 const auto Label=Element(E)+TEXT("  ")+FString::FromInt(Item.PipValue);
 auto Facts=SNew(SVerticalBox)
  +SVerticalBox::Slot().AutoHeight()[Copy(ForestDisplayText::Format(Item.Name),bCompact?26:34,Ivory,!bCompact)]
  +SVerticalBox::Slot().AutoHeight().Padding(0,8)[Copy(Label,23,Accent,!bCompact)]
  +SVerticalBox::Slot().AutoHeight().Padding(0,6)[Copy(ForestDisplayText::Format(Item.Description),21,Ivory,!bCompact)]
  +SVerticalBox::Slot().AutoHeight().Padding(0,10,0,0)
   [Copy(FString::Format(*Pick(TEXT("采集于第 {0} 天"),TEXT("Gathered on day {0}")),{Item.HarvestDay}),17,Soft,!bCompact)];
 if(bCompact)
  Details->SetContent(SNew(SHorizontalBox)
   +SHorizontalBox::Slot().AutoWidth().Padding(0,0,18,0)[Art]
   +SHorizontalBox::Slot().FillWidth(1)[Facts]);
 else
  Details->SetContent(SNew(SVerticalBox)
   +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0,0,0,12)[Art]
   +SVerticalBox::Slot().AutoHeight()[Facts]);
}
void UForestMagicInventoryWidget::StepSelection(int32 Direction)
{
 if(DisplayOrder.IsEmpty())return;
 const int32 N=DisplayOrder.Num();
 const int32 Current=DisplayOrder.IndexOfByKey(bMajorsTab?SelectedMajor:Selected);
 const FString& Id=DisplayOrder[(FMath::Max(0,Current)+Direction+N)%N];
 if(bMajorsTab)SelectMajor(Id);else Select(Id);
}
void UForestMagicInventoryWidget::ReadGuide()
{
 auto* Book=GetWorld()->GetSubsystem<UForestElementCodex>();
 if(!Book || !Owner.IsValid())return;
 if(bMajorsTab)
 {
  FName CardId=NAME_None;
  if(auto* A=GetWorld()->GetSubsystem<UForestAlchemy>())
   for(const auto& C:A->GetTodayMajors())if(C.InstanceId==SelectedMajor){CardId=C.CardId;break;}
  Close();
  if(!CardId.IsNone())Book->SelectMajor(CardId);
  Book->OpenTodayMajors();
  return;
 }
 FForestMagicItem Item;const bool Known=Owner->FindItem(Selected,Item);
 Close();
 if(Known)Book->Select(ForestBag::Index(Item.Element),Item.PipValue);
 else Book->ShowDailyMajors(false);
 Book->Open();
}
void UForestMagicInventoryWidget::Close()
{
 if(Owner.IsValid())Owner->ToggleInventory();
}
FReply UForestMagicInventoryWidget::NativeOnPreviewKeyDown(const FGeometry& G,const FKeyEvent& E)
{
 const auto K=E.GetKey();
 if(K==EKeys::Escape || K==EKeys::B)
 {
  if(!E.IsRepeat()){if(bMajorArtExpanded)bMajorArtExpanded=false;else Close();}
 }
 else if(K==EKeys::J){if(!E.IsRepeat())ReadGuide();}
 else if(K==EKeys::Left || K==EKeys::Right)StepSelection(K==EKeys::Left?-1:1);
 else if(K==EKeys::Tab){if(!E.IsRepeat())SwitchTab(!bMajorsTab);}
 else return Super::NativeOnPreviewKeyDown(G,E);
 return FReply::Handled();
}

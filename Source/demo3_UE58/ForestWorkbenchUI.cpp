#include "Widgets/SOverlay.h"
#include "Widgets/Layout/SScaleBox.h"
#include "ForestNPCPortraits.h"
#include "Framework/Application/SlateApplication.h"
#include "ForestAlchemy.h"
#include "ForestFirstBrew.h"
#include "ForestLanguage.h"
#include "ForestBrewGraph.h"
#include "ForestBrewDecor.h"
#include "ForestDeliveryProgress.h"
#include "ForestDeliveryVial.h"
#include "ForestNPCDialogueSubsystem.h"
#include "ForestDawnJournal.h"
#include "Engine/GameInstance.h"
#include "ForestUITheme.h"
#include "ForestWorkbenchStyle.h"
#include "ForestDisplayText.h"
#include "Fonts/FontMeasure.h"
#include "Rendering/SlateRenderer.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "ForestMajorArt.h"
#include "ForestAlchemyGuide.h"
#include "AlchemyGameplaySubsystem.h"
#include "Brushes/SlateDynamicImageBrush.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/SToolTip.h"
namespace WorkbenchUI
{
 FString L(const TCHAR* Z,const TCHAR* E){return ForestLanguage::Pick(Z,E);}
 const FLinearColor Light=ForestWorkbenchStyle::Color(TEXT("EFE4C9")),Muted=ForestWorkbenchStyle::Color(TEXT("C3C6A8"));
 using ForestBrewDecor::EShape;
 using ForestBrewDecor::Paint;
 const FButtonStyle& TileStyle()
 {
  static const FButtonStyle Style=[](){
   FButtonStyle B=FCoreStyle::Get().GetWidgetStyle<FButtonStyle>(TEXT("NoBorder"));
   B.SetHovered(FSlateRoundedBoxBrush(ForestWorkbenchStyle::Color(TEXT("DDBF8220")),2.f,
    ForestWorkbenchStyle::Color(TEXT("DDBF82A0")),1.f));
   B.SetPressed(B.Hovered);B.SetNormalPadding(FMargin(0));B.SetPressedPadding(FMargin(0));
   return B;
  }();
  return Style;
 }

 // Notes, names and rules are individual paragraphs. A model or a translation
 // can supply line breaks. Keep word boundaries but never generate spacer rows.
 FString Paragraph(const FString& Source)
 {
  return ForestDisplayText::Format(ForestLanguage::Display(Source));
 }
 TSharedRef<STextBlock> Text(const FString& S,int32 Size=16,FLinearColor Color=Light,float WrapWidth=0)
 {
  auto Line=SNew(STextBlock).Text(FText::FromString(Paragraph(S)))
   .Font(ForestWorkbenchStyle::Font(Size)).ColorAndOpacity(Color)
   .WrapTextAt(WrapWidth).AutoWrapText(false).LineHeightPercentage(1.0f)
   .WrappingPolicy(ETextWrappingPolicy::AllowPerCharacterWrapping);
  Line->SetApplyLineHeightToBottomLine(false);
  if(WrapWidth<=0)
  {
   Line->SetClipping(EWidgetClipping::ClipToBounds);
   Line->SetOverflowPolicy(ETextOverflowPolicy::Ellipsis);
  }
  return Line;
 }
 TSharedRef<SWidget> Centered(const FString& S,int32 Size,FLinearColor Color,float Width)
 {
  auto T=Text(S,Size,Color,Width);T->SetJustification(ETextJustify::Center);
  return SNew(SBox).WidthOverride(Width).HAlign(HAlign_Center)[T];
 }
 TSharedRef<SWidget> Rule()
 {
  return SNew(SBox).HeightOverride(1).Visibility(EVisibility::HitTestInvisible)
   [SNew(SImage).Image(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"))).ColorAndOpacity(ForestWorkbenchStyle::Color(TEXT("DDBF824F")))];
 }
 TSharedRef<SWidget> Gilt(const FString& Label,FOnClicked Click,bool Enabled=true)
 {
  TSharedPtr<SButton> Control;
  auto Surface=SNew(SOverlay)
   +SOverlay::Slot()[Paint(EShape::GoldButton)]
   +SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
    [Text(Label,22,ForestWorkbenchStyle::Color(TEXT("2E1C12")))];
  SAssignNew(Control,SButton).IsEnabled(Enabled).ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>(TEXT("NoBorder")))
   .ContentPadding(0).HAlign(HAlign_Fill).VAlign(VAlign_Fill).OnClicked(Click)[Surface];
  Surface->SetRenderOpacity(Enabled?.92f:.46f);
  Control->SetOnHovered(FSimpleDelegate::CreateLambda([Surface](){Surface->SetRenderOpacity(1.f);}));
  Control->SetOnUnhovered(FSimpleDelegate::CreateLambda([Surface](){Surface->SetRenderOpacity(.92f);}));
  return Control.ToSharedRef();
 }
 const FSlateBrush* Art(const TCHAR* File)
 {
  static TMap<FString,TSharedPtr<FSlateDynamicImageBrush>> Cache;
  const FString Key=FString(File);
  if(!Cache.Contains(Key)){
   const FString Path=FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()/TEXT("UI/Textures/Workbench")/File);
   if(!IFileManager::Get().FileExists(*Path)){UE_LOG(LogTemp,Warning,TEXT("Workbench art missing: %s"),*Path);return ForestTheme::Fill();}
   auto B=MakeShared<FSlateDynamicImageBrush>(FName(*Path),FString(File)==TEXT("BrewPot.png")?FVector2D(640,530):FVector2D(1440,810));
   Cache.Add(Key,B);
  }return Cache[Key].Get();
 }
 const FScrollBoxStyle& ScrollStyle(){static const FScrollBoxStyle S=[](){FScrollBoxStyle V=FCoreStyle::Get().GetWidgetStyle<FScrollBoxStyle>(TEXT("ScrollBox"));const auto& None=*FCoreStyle::Get().GetBrush(TEXT("NoBrush"));V.SetTopShadowBrush(None);V.SetBottomShadowBrush(None);V.SetLeftShadowBrush(None);V.SetRightShadowBrush(None);return V;}();return S;}
 const FSlateBrush* SlotBorder(bool Selected){static const FSlateRoundedBoxBrush Normal(ForestWorkbenchStyle::Color(TEXT("25221944")),1.f,ForestWorkbenchStyle::Color(TEXT("A38C6044")),1.f),Active(ForestWorkbenchStyle::Color(TEXT("C1A66C18")),1.f,ForestWorkbenchStyle::Color(TEXT("DDC786FF")),2.f);return Selected?&Active:&Normal;}
 int32 Element(const FForestBrewChoice& C){return C.Card.Element==EAlchemyElement::Fire?0:C.Card.Element==EAlchemyElement::Wind?1:2;}
 TSharedRef<SWidget> Picture(const FForestBrewChoice& C,float CardHeight=190,float IconSize=72)
 {
  if(C.Card.Type==EAlchemyCardType::Pip)return ForestTheme::ItemIcon(Element(C),C.Card.PipValue,IconSize);
  if(const auto* B=ForestMajorArt::BrushFor(C.Card.CardId))return SNew(SBox).WidthOverride(CardHeight*142.f/512.f).HeightOverride(CardHeight)[SNew(SImage).Image(B)];
  return Text(C.Name,18);
 }
 FString Vector(const FAlchemyVector& V){return ForestLanguage::IsEnglish()?FString::Printf(TEXT("Fire %d · Wind %d · Water %d"),V.Fire,V.Wind,V.Water):ForestAlchemyGuide::VectorText(V.Fire,V.Wind,V.Water);}
 bool Same(const FAlchemyVector& A,const FAlchemyVector& B){return A.Fire==B.Fire&&A.Wind==B.Wind&&A.Water==B.Water;}
 FString Reaction(const FForestBrewChoice& C,const FAlchemyBrewStep& S)
 {
  if(S.bIgnored)return L(ForestLanguage::Translate(TEXT("这口锅已封蜡，本项没有生效。调整顺序可让它在封蜡前参与反应。")),TEXT("This cauldron is sealed with wax, so this step had no effect. Move it before the seal to let it take effect."));
  FString Out;
  if(C.Card.Type==EAlchemyCardType::Pip)Out=C.Name+L(ForestLanguage::Translate(TEXT("加入")),TEXT(" is added to the "))+(S.bSubBefore?L(ForestLanguage::Translate(TEXT("副锅。")),TEXT("side cauldron.")):L(ForestLanguage::Translate(TEXT("主锅。")),TEXT("main cauldron.")));
  else Out=C.Description;
  if(C.Card.Type==EAlchemyCardType::Prefix || C.Card.Type==EAlchemyCardType::Court)Out+=L(ForestLanguage::Translate(TEXT("\n这是给下一项的修饰，本步不直接代表最终变化。")),TEXT("\nThis modifies the next item; this step alone does not show the final effect."));
  if(C.Card.Type==EAlchemyCardType::Bracket)Out+=L(ForestLanguage::Translate(TEXT("\n已开启独立副锅；主锅暂时保留原药性。")),TEXT("\nA separate side cauldron is open. The main cauldron keeps its current properties."));
  if(S.bSubAfter)Out+=L(ForestLanguage::Translate(TEXT("\n副锅：")),TEXT("\nSide cauldron: "))+Vector(S.ActiveBefore)+TEXT(" → ")+Vector(S.ActiveAfter);
  if(S.bMerged)Out+=L(ForestLanguage::Translate(TEXT("\n副锅本步算得：")),TEXT("\nSide cauldron result: "))+Vector(S.SubResult)+L(ForestLanguage::Translate(TEXT("，已并回主锅。")),TEXT("; merged into the main cauldron."));
  if(S.bFinalMerge)Out+=L(ForestLanguage::Translate(TEXT("\n排列已结束，尚未满的副锅结果也会并回主锅。")),TEXT("\nAt the end of the sequence, an unfinished side cauldron also merges into the main one."));
  if(Same(S.MainBefore,S.MainAfter) && !S.bSubAfter && C.Card.Type==EAlchemyCardType::Transform)Out+=L(ForestLanguage::Translate(TEXT("\n本步主锅数值没有变化，请结合前置修饰、锁定与当前药性检查。")),TEXT("\nThe main cauldron did not change this step. Check earlier modifiers, locks and current properties."));
  return Out;
 }
}
void UForestBrewWidget::BuildWorkbench()
{
 using namespace WorkbenchUI;
 auto* A=Owner.Get();if(!A)return;
 StaticCastSharedPtr<SForestPaperBorder>(Paper)->SetArtworkVisible(false);Paper->SetPadding(FMargin(0));Paper->SetBorderImage(ForestTheme::Fill());Paper->SetBorderBackgroundColor(ForestWorkbenchStyle::Color(TEXT("10151E")));
 bool Preview=false;
#if WITH_EDITOR
 Preview=bWorkbenchPreview;
#endif
 auto* Instance=Preview?nullptr:A->GetWorld()->GetGameInstance();
 auto* G=Instance?Instance->GetSubsystem<UAlchemyGameplaySubsystem>():nullptr;
 FAlchemyCommissionDefinition Comm;const bool Has=Preview?true:A->CurrentCommission(Comm);if(Preview){Comm.SlotCount=6;Comm.CharacterId=TEXT("blacksmith");Comm.OrderIndex=1;Comm.Wish=L(ForestLanguage::Translate(TEXT("正在为 Natta 试配 · 烘干新炉壁")),TEXT("Brewing for Natta · Drying the New Furnace Walls"));}const int32 SlotCount=Has?Comm.SlotCount:0;
 TArray<FAlchemyCardSequenceItem> Sequence;for(const auto& C:A->Sequence)Sequence.Add(C.Card);
 FAlchemyVector Final;int32 Cost=0;TArray<FAlchemyBrewStep> Trace;if(Has && G)G->TraceAlchemySequence(Sequence,Final,Cost,Trace);
#if WITH_EDITOR
 if(Preview){const int32 Values[6][3]={{5,0,0},{10,0,0},{10,3,0},{11,3,0},{11,3,6},{11,5,6}};FAlchemyVector Before;
 for(int32 I=0;I<6;++I){FAlchemyBrewStep Step;Step.MainBefore=Before;Step.MainAfter.Fire=Values[I][0];Step.MainAfter.Wind=Values[I][1];Step.MainAfter.Water=Values[I][2];Step.ActiveBefore=Before;Step.ActiveAfter=Step.MainAfter;Before=Step.MainAfter;Trace.Add(Step);}Final=Before;}
#endif
 if(!BrewGraph.IsValid())BrewGraph=SNew(SForestBrewGraph);
 BrewGraph->SetTrace(Trace,Final,A->SelectedSlot);
 auto All=(!Has || Preview)?TArray<FForestBrewChoice>():A->Choices();
#if WITH_EDITOR
 if(Preview)All=PreviewChoices;
#endif
 TArray<FForestBrewChoice> Available;
 for(const auto& C:All)if(C.Key.StartsWith(TEXT("court:")) || !A->Sequence.ContainsByPredicate([&](const auto& S){return S.Key==C.Key;}))Available.Add(C);
 Available.Sort([](const auto& L,const auto& R){const int LE=Element(L),RE=Element(R);if(LE!=RE)return LE<RE;if(L.Card.PipValue!=R.Card.PipValue)return L.Card.PipValue<R.Card.PipValue;return L.Key<R.Key;});
 auto Board=SNew(SOverlay);
 Board->AddSlot()[SNew(SImage).Image(Art(TEXT("BrewDusk.png"))).Visibility(EVisibility::HitTestInvisible)];
 // On tall screens put the two shelves below the order row. The pot, trace,
 // slot strip and actions keep their original scale relative to one another.
 constexpr float Rail=418.f, BenchHeight=810.f;
 const bool Stacked=bStackWorkbench;
 const auto ShelfPointer=Stacked?EShape::CalloutDown:EShape::CalloutLeft;
 const float CanvasWidth=Stacked?1440.f-Rail:1440.f;
 const float CanvasHeight=Stacked?(Has?1260.f:1370.f):BenchHeight;
 auto Place=[&](float X,float Y,float W,float H,TSharedRef<SWidget> Widget){
  if(Stacked)
  {
   if(X>=Rail) X-=Rail; // main work surface
   else if(X==0 && Y==0 && W==Rail)
   {
    Y=BenchHeight;W=CanvasWidth;H=CanvasHeight-BenchHeight;
   }
   else if(!Has)
   {
    // Stack the request list below the introduction or delivery receipt.
    X+=137.f;Y+=BenchHeight-14.f;W+=330.f;
   }
   else if(Y>=432.f)
   {
    // Fortunes, their guide, and the two footer links form the lower right shelf.
    X+=547.f;Y+=BenchHeight-408.f;
   }
   else {X+=45.f;Y+=BenchHeight;}
  }
  Board->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(X,Y,0,0)
   [SNew(SBox).Visibility(EVisibility::SelfHitTestInvisible).WidthOverride(W).HeightOverride(H).Clipping(EWidgetClipping::ClipToBounds)[Widget]];
 };
 auto Link=[](const FString& Label,FOnClicked Action){
  return SNew(SButton).ButtonStyle(&TileStyle())
   .ContentPadding(FMargin(5,4)).HAlign(HAlign_Center).VAlign(VAlign_Center).OnClicked(Action)
   [Text(Label,18,ForestWorkbenchStyle::Color(TEXT("FFE1AD")))];
 };
 auto Scroll=[](TSharedRef<SWidget> W){
  return SNew(SScrollBox).Style(&ScrollStyle())+SScrollBox::Slot()[W];
 };
 const FLinearColor Gold=ForestWorkbenchStyle::Color(TEXT("F3D49A"));
 const auto Name=[](FName Id){return ForestDialogue::NpcName(Id);};
 const auto Portrait=[](FName Id,float Size){
  const FSlateBrush* Bust=ForestNPCPortraits::BustFor(Id);
  // The three transparent portraits are shared with dialogue. Never mix in
  // framed renders from the retired UI when an installation is incomplete.
  auto Box=SNew(SBox).WidthOverride(Size).HeightOverride(Size);
  if(Bust)Box->SetContent(SNew(SImage).Image(Bust));
  return Box;
 };
 auto* Dialogue=Instance?Instance->GetSubsystem<UForestNPCDialogueSubsystem>():nullptr;
 const auto RequestTitle=[&](int32 Id){
  if(Preview || A->IsCommissionResolved(Id) || (Dialogue && Dialogue->CanShowFieldTitle(Id)))
   return SForestDawnJournal::TaskLabel(Id);
  return L(TEXT("今日委托"),TEXT("Today's request"));
 };
 const auto LessonText=[](ForestFirstBrew::Hint Hint){return FString(ForestFirstBrew::Copy(Hint,ForestLanguage::IsEnglish()));};
 Place(0,0,418,810,SNew(SBorder).BorderImage(ForestTheme::Fill()).BorderBackgroundColor(ForestWorkbenchStyle::Color(TEXT("121B24F5"))));
 if(!Has)bGuideExpanded=false;
 using CoachStep=ForestBrewCoach::Step;
 const auto* Receipt=A->PendingResult();
 const bool Sealing=Receipt!=nullptr;
 const bool FirstNight=!Preview && !Sealing && A->GetDay()==1;
 if(FirstNight)Coach.Observe(Has?Comm.OrderIndex:0,Sequence.Num(),
  A->Sequence.ContainsByPredicate([](const auto& Entry){return Entry.Key.StartsWith(TEXT("major:"));}),A->bConfirming);
 const bool Teaching=FirstNight && !Coach.Skipped && !bLanguageSettingsOpen;
 const bool Intro=Teaching && Coach.At==CoachStep::Intro;
 const bool Tutorial=Teaching && !Intro;
 const auto Glow=[&](float X,float Y,float W,float H){Place(X,Y,W,H,Paint(EShape::Focus));};
 auto Skip=[this](){Coach.Skip();bHideBrewTips=true;Refresh();return FReply::Handled();};
 auto Begin=[this](){Coach.Begin();Refresh();return FReply::Handled();};
 auto Mount=[&](){
  auto Stack=SNew(SOverlay);
  Stack->AddSlot()[Board];
  if(Intro || bLanguageSettingsOpen)
  {
   Board->SetVisibility(EVisibility::HitTestInvisible);
   Board->SetEnabled(false);
   Stack->AddSlot()[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
    .BorderBackgroundColor(FLinearColor(.002f,.003f,.008f,.74f))];
   auto Sheet=SNew(SVerticalBox);
   const float Width=Intro?680.f:478.f;
   if(Intro)
   {
    Sheet->AddSlot().AutoHeight()[Centered(L(TEXT("第一夜 · 炼药"),TEXT("First night  ·  Brewing")),18,Gold,584)];
    Sheet->AddSlot().AutoHeight().Padding(0,8,0,18)[Centered(L(TEXT("调第一瓶药"),TEXT("Your first potion")),36,Gold,584)];
    Sheet->AddSlot().AutoHeight()[Centered(L(
     TEXT("读一读委托，她希望这瓶药起什么作用？"),
     TEXT("Read the request. What should the potion do?")),21,Light,584)];
    Sheet->AddSlot().AutoHeight().Padding(0,1,0,19)[Centered(L(
     TEXT("按 J 查看元素图鉴，找出需要的元素和分量。"),
     TEXT("Press J to match her clues to an element and its strength.")),20,Light,584)];
    Sheet->AddSlot().AutoHeight()[Rule()];
    auto Example=SNew(SHorizontalBox);
    for(int Value:{2,3,5})
    {
     if(Value!=2)Example->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(18,0)
      [Text(Value==3?TEXT("+"):TEXT("→"),26,Gold)];
     Example->AddSlot().AutoWidth().VAlign(VAlign_Center)[ForestTheme::ItemIcon(0,Value,48)];
     Example->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(7,0,0,0)
      [Text(L(TEXT("火 "),TEXT("Fire "))+FString::FromInt(Value),23,FLinearColor(1,.49f,.26f))];
    }
    Sheet->AddSlot().AutoHeight().Padding(0,17).HAlign(HAlign_Center)[Example];
    Sheet->AddSlot().AutoHeight()[Rule()];
    Sheet->AddSlot().AutoHeight().Padding(0,17,0,3)[Centered(
     L(TEXT("同种元素的分量会相加。"),TEXT("Items with the same element add together.")),21,Light,584)];
    Sheet->AddSlot().AutoHeight()[Centered(L(
     TEXT("日运能让火翻倍，也能调换风和水。改变入锅顺序，试着把药性调得更准。"),
     TEXT("Fortunes can double Fire or swap Wind and Water. Change the order to fine-tune your potion.")),20,Gold,584)];
    Sheet->AddSlot().AutoHeight().Padding(0,23,0,0).HAlign(HAlign_Center)
     [SNew(SHorizontalBox)
      +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,22,0)
       [Link(L(TEXT("跳过引导"),TEXT("Skip guide")),FOnClicked::CreateLambda(Skip))]
      +SHorizontalBox::Slot().AutoWidth()[SNew(SBox).Tag(TEXT("BrewGuideBegin")).WidthOverride(244).HeightOverride(58)
       [Gilt(Has?L(TEXT("开始调药"),TEXT("Start brewing")):L(TEXT("选择委托  ›"),TEXT("Choose a request  ›")),FOnClicked::CreateLambda(Begin))]]];
   }
   else
   {
    const bool English=PendingLanguage.Pending==TEXT("en");
    Sheet->AddSlot().AutoHeight()[Centered(L(TEXT("切换语言"),TEXT("Language")),29,Gold,388)];
    auto Options=SNew(SHorizontalBox);
    auto Option=[this,Options,Gold](const FString& Label,const FString& Locale){
     const bool Active=PendingLanguage.Pending==Locale;
     auto Content=SNew(SOverlay);
     if(Active)Content->AddSlot()[Paint(EShape::Focus)];
     Content->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center)[Text(Label,22,Active?Gold:Light)];
     Options->AddSlot().FillWidth(1).Padding(5,0)[SNew(SBox).HeightOverride(62)
      [SNew(SButton).ButtonStyle(&TileStyle()).ContentPadding(0)
       .OnClicked_Lambda([this,Locale](){PendingLanguage.Select(Locale);LanguageError.Reset();Refresh();return FReply::Handled();})[Content]]];
    };
    Option(TEXT("简体中文"),TEXT("zh-Hans"));Option(TEXT("English"),TEXT("en"));
    Sheet->AddSlot().AutoHeight().Padding(0,24,0,18)[Options];
    if(!LanguageError.IsEmpty())Sheet->AddSlot().AutoHeight().Padding(0,0,0,15)[Centered(LanguageError,18,Light,386)];
    Sheet->AddSlot().AutoHeight()[Rule()];
    Sheet->AddSlot().AutoHeight().Padding(0,18,0,0)[SNew(SHorizontalBox)
     +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
      [Link(English?TEXT("Cancel"):TEXT("取消"),FOnClicked::CreateLambda([this](){DismissBrewOptions();Refresh();return FReply::Handled();}))]
     +SHorizontalBox::Slot().FillWidth(1)[SNew(SBox).HeightOverride(53)
      [Gilt(English?TEXT("Apply"):TEXT("确认切换"),FOnClicked::CreateLambda([this](){
       if(ForestLanguage::Confirm(PendingLanguage.Pending))DismissBrewOptions();
       else LanguageError=L(TEXT("未能保存语言设置，请重试。"),TEXT("Could not save the language. Please try again."));
       Refresh();return FReply::Handled();}))]]];
   }
   Stack->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center)
    [SNew(SBox).Tag(Intro?TEXT("BrewGuideIntro"):TEXT("BrewLanguage")).WidthOverride(Width)
     [SNew(SOverlay)+SOverlay::Slot()[Paint(EShape::Intro)]
      +SOverlay::Slot().Padding(42,32,42,30)[Sheet]]];
  }
  Body->AddSlot().FillHeight(1)[SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::Both)
   [SNew(SBox).WidthOverride(CanvasWidth).HeightOverride(CanvasHeight)[Stack]]];
 };
 // One compact language tab. It opens an overlay instead of adding a row
 // above the canvas and shrinking the controls below it.
 if(!Sealing)Place(1045,10,89,43,Link(L(TEXT("中 / EN"),TEXT("EN / 中")),FOnClicked::CreateLambda([this](){
  PendingLanguage.Select(ForestLanguage::Current());LanguageError.Reset();bGuideExpanded=false;bLanguageSettingsOpen=true;Refresh();return FReply::Handled();})));
 if(!Sealing)Place(1295,10,126,43,Link(L(TEXT("关闭  Esc"),TEXT("Close  Esc")),FOnClicked::CreateLambda([this](){
  if(Owner.IsValid()){Owner->CloseWorkbench();}return FReply::Handled();})));
 if(FirstNight)
  Place(1137,10,154,43,Link(Coach.Skipped?L(TEXT("回看引导"),TEXT("Replay guide")):L(TEXT("跳过引导"),TEXT("Skip guide")),
   FOnClicked::CreateLambda([this](){
    if(Coach.Skipped){Coach.Replay();bGuideExpanded=false;bHideBrewTips=false;}
    else {Coach.Skip();bHideBrewTips=true;}
    Refresh();return FReply::Handled();})));
 if(!Has)
 {
  const int Day=A->GetDay();
  const auto Required=A->RequiredCommissions(Day);
  const FString Phase=Day==1?L(TEXT("第一夜"),TEXT("First Night")):Day==2?L(TEXT("第二夜"),TEXT("Second Night")):L(TEXT("第三夜"),TEXT("Third Night"));
  const FString ReceiptId=Receipt?Receipt->ReceiptId:FString();
  const bool Waiting=Sealing && A->bNarrativePending;
  // Recheck the receipt on click, then archive it exactly once before opening
  // another draft. A failed save keeps this page and its retry controls.
  auto Continue=[Weak=Owner,ReceiptId](int Id){
   return FOnClicked::CreateLambda([Weak,ReceiptId,Id](){
    auto* System=Weak.Get();
    if(!System || !System->IsWorkbenchOpen() || System->bNarrativePending)return FReply::Handled();
    if(!ReceiptId.IsEmpty())
    {
     const auto* R=System->PendingResult();
     if(!R || R->ReceiptId!=ReceiptId || System->IsDayResolved(R->Day))return FReply::Handled();
     System->FinishResult();
    }
    if(!System->PendingResult() && System->IsWorkbenchOpen())
    {
     if(Id>0)System->ChooseCommission(Id);
     else System->CloseWorkbench();
    }
    return FReply::Handled();
   });
  };
  ForestDelivery::Progress Progress;
  TArray<FString> Awaiting;
  int Rows=0;
  Place(27,37,370,58,Text(L(TEXT("今晚的委托"),TEXT("Requests")),29,Gold));
  for(int Id:Required)
  {
   using State=ForestDelivery::State;
   const State Stage=Progress.Add(Id,Receipt?Receipt->CommissionId:0,A->IsCommissionAccepted(Id),A->IsCommissionResolved(Id));
   const FName Persona=ForestOutcome::PersonaForCommission(Id);
   const bool Ask=Stage==State::Ask;
   const bool Current=Stage==State::Latest;
   const bool Done=Current || Stage==State::Sealed;
   const bool Ready=Stage==State::Ready && !Waiting;
   if(Ask)
   {
    Awaiting.Add(Name(Persona));
    if(!Sealing)continue;
   }
   const float Y=116.f+Rows*141.f;
   auto Row=SNew(SHorizontalBox);
   Row->AddSlot().AutoWidth().VAlign(VAlign_Center)[Portrait(Persona,96)];
   auto Details=SNew(SVerticalBox);
   Details->AddSlot().AutoHeight()[Text(Name(Persona),23,Gold)];
   // Unaccepted requests never reveal an assignment, even in a delivery view.
   const FString Label=Ask?L(TEXT("还没接到委托"),TEXT("Ask her in the forest")):RequestTitle(Id);
   Details->AddSlot().AutoHeight().Padding(0,4,0,0)[Text(Label,18,Light,Done?154:215)];
   Row->AddSlot().FillWidth(1).VAlign(VAlign_Center).Padding(12,0,3,0)[Details];
   if(Done)
    Row->AddSlot().AutoWidth().VAlign(VAlign_Center)
     [Text(Current?L(TEXT("刚封瓶"),TEXT("Just sealed")):L(TEXT("已交付"),TEXT("Delivered")),16,Current?Light:Gold)];
   else if(Ready)
    Row->AddSlot().AutoWidth().VAlign(VAlign_Center)[Text(TEXT("›"),26,Gold)];
   Place(24,Y,368,1,Rule());
   if(Ready)
   {
    Place(23,Y+1,370,139,SNew(SButton).ButtonStyle(&TileStyle()).ContentPadding(FMargin(8,8)).OnClicked(Continue(Id))[Row]);
    if(Sealing)Glow(18,Y+3,381,135);
   }
   else
   {
    if(Current)Place(24,Y+1,368,139,SNew(SImage).Image(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
     .ColorAndOpacity(ForestWorkbenchStyle::Color(TEXT("D4AE7116"))).Visibility(EVisibility::HitTestInvisible));
    Row->SetRenderOpacity(Current?1.f:Ask?.74f:Done?.57f:.88f);
    Place(31,Y+17,355,106,Row);
   }
   ++Rows;
  }
  Place(24,116+141*Rows,368,1,Rule());
  const int Delivered=Progress.Delivered;
  const int Left=Progress.Left();
  const int Missed=Progress.Missing();
  if(Sealing)
  {
   const FString Customer=Name(ForestOutcome::PersonaForCommission(Receipt->CommissionId));
   Place(500,91,820,43,Text(Phase+L(TEXT("  ·  林间小屋"),TEXT("  ·  The Cottage")),21,Gold));
   Place(498,139,880,78,Text(FString::Format(*L(TEXT("给 {0} 的药已封好"),TEXT("{0}'s potion is sealed")),{Customer}),44,Light));
   Place(500,233,668,1,Rule());
   auto Bottles=SNew(SHorizontalBox).Tag(TEXT("BrewDeliveryProgress"));
   for(int Index=0;Index<Progress.Total;++Index)
   {
    Bottles->AddSlot().AutoWidth().Padding(0,0,14,0)
     [SNew(SBox).WidthOverride(58).HeightOverride(76)[ForestBrewDecor::Vial(Progress.Filled(Index),Progress.Fresh(Index))]];
   }
   Bottles->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(14,0,0,0)
    [Text(FString::Format(*L(TEXT("已交付   {0} / {1}"),TEXT("Delivered   {0} / {1}")),{Delivered,Progress.Total}),23,Gold)];
   Place(500,253,620,83,Bottles);
   Place(967,331,400,331,SNew(SImage).Image(Art(TEXT("BrewPot.png"))).Visibility(EVisibility::HitTestInvisible));
   const FString Remaining=Left==1?L(TEXT("还差一瓶"),TEXT("One potion left")):
    FString::Format(*L(TEXT("还差 {0} 瓶药"),TEXT("{0} potions left")),{Left});
   Place(500,365,457,58,Text(Remaining,32,Gold));
   Place(500,426,447,80,Text(L(TEXT("等今晚的药都交齐，破晓时就能翻开手札，看看药效如何。"),
    TEXT("Deliver them all to see how each potion worked at dawn.")),20,Light,438));
   if(Waiting)
   {
    Place(498,538,428,76,SNew(SOverlay)
     +SOverlay::Slot()[Paint(EShape::Callout)]
     +SOverlay::Slot().VAlign(VAlign_Center).Padding(21,0)[Text(L(TEXT("正在封存这份委托……"),TEXT("Recording this delivery…")),19,Gold)]);
   }
   else
   {
    if(Progress.Ready)
    {
     Place(438,528,470,98,SNew(SOverlay).Tag(TEXT("BrewNextRequest"))
      +SOverlay::Slot()[Paint(ShelfPointer)]
      +SOverlay::Slot().VAlign(VAlign_Center).Padding(Stacked?22.f:36.f,10,14,Stacked?23.f:10.f)[Text(L(
       TEXT("点一下亮起的名字，接着调下一瓶。"),TEXT("Choose a highlighted name to brew the next potion.")),20,Gold,408)]);
     Place(1242,40,160,45,Link(L(TEXT("离开  Esc"),TEXT("Leave  Esc")),Continue(0)));
    }
    else
    {
     Place(500,540,270,61,SNew(SBox).Tag(TEXT("BrewLeaveToAsk"))
      [Gilt(L(TEXT("离开合成台"),TEXT("Leave workbench")),Continue(0))]);
    }
    if(!A->Status.IsEmpty())Place(498,727,840,65,Scroll(Text(A->Status,18,Light,801)));
   }
   if(!Awaiting.IsEmpty())
   {
    const FString People=FString::Join(Awaiting,ForestLanguage::IsEnglish()?TEXT(" and "):TEXT(" 和 "));
    Place(500,655,818,65,Text(FString::Format(*L(TEXT("还有委托没接，去林中找 {0} 聊聊。"),
     TEXT("Still to ask in the forest: {0}.")),{People}),20,Light,791));
   }
   Mount();return;
  }
  Place(505,142,700,41,Text(Phase+L(TEXT("  ·  林间小屋"),TEXT("  ·  The Cottage")),21,Gold));
  const FString Heading=Left==1?L(TEXT("今晚还要调一瓶药"),TEXT("One potion left")):
   FString::Format(*L(TEXT("今晚还要调 {0} 瓶药"),TEXT("{0} potions left")),{Left});
  Place(504,182,840,79,Text(!Delivered && Left==3?L(TEXT("今晚要调三瓶药"),TEXT("Three potions tonight")):Heading,46,Gold));
  Place(505,270,222,45,Text(FString::Format(*L(TEXT("已交付     {0} / {1}"),TEXT("Delivered    {0} / {1}")),{Delivered,Required.Num()}),21,Gold));
  for(int Index=0;Index<Required.Num();++Index)
   Place(730+Index*72,285,62,6,SNew(SImage).Image(ForestTheme::Fill()).ColorAndOpacity(
    Index<Delivered?Gold:ForestWorkbenchStyle::Color(TEXT("DBC29844"))));
  Place(948,389,320,265,SNew(SImage).Image(Art(TEXT("BrewPot.png"))));
  Place(504,334,785,46,Text(L(TEXT("每位委托人各调一瓶。"),TEXT("Brew one potion for each person.")),22,Light));
  Place(504,373,779,54,Text(L(TEXT("全部交付后，破晓时翻开手札，就能看到每个人的故事。"),
   TEXT("Deliver them all to read everyone's story at dawn.")),21,Gold,756));
  if(!Tutorial)Place(504,434,475,55,Text(Delivered?L(TEXT("选择下一份委托。"),TEXT("Choose the next request.")):
   L(TEXT("点一下名字，看看她需要什么。"),TEXT("Choose a name to begin.")),19,Muted,456));
  if(Tutorial && Rows>Delivered)
  {
   Glow(17,109,382,14+Rows*141);
   Place(442,451,411,128,SNew(SOverlay).Tag(TEXT("BrewGuideChoose"))
    +SOverlay::Slot()[Paint(ShelfPointer)]
    +SOverlay::Slot().Padding(Stacked?20.f:33.f,14,18,Stacked?27.f:14.f)[SNew(SVerticalBox)
     +SVerticalBox::Slot().AutoHeight()[Text(L(TEXT("选择一份委托"),TEXT("Choose a request")),21,Gold)]
     +SVerticalBox::Slot().AutoHeight().Padding(0,3,0,0)[Text(L(TEXT("封瓶前可以换一份委托，材料会回到背包。"),
      TEXT("You can switch requests until you seal the potion.")),18,Light,349)]]);
  }
  if(Missed>0)Place(505,648,680,104,Text(FString::Format(*L(
   TEXT("还有 {0} 份委托没接到，先去林中问问。"),TEXT("Requests still to hear in the forest: {0}.")),{Missed}),19,Muted,650));
  Mount();return;
 }
 Place(574,266,320,265,SNew(SImage).Tag(TEXT("BrewLayoutPot")).Image(Art(TEXT("BrewPot.png"))));
 const auto Visuals=[](const TArray<FForestBrewChoice>& Items){
  TArray<FForestBrewVisual> Result;
  for(const auto& Item:Items)
  {
   const bool Card=Item.Card.Type!=EAlchemyCardType::Pip;
   const int32 E=Element(Item);
   const FSlateBrush* Brush=Card?ForestMajorArt::BrushFor(Item.Card.CardId):ForestTheme::ItemBrush(E,Item.Card.PipValue);
   Result.Add(FForestBrewVisual{Brush,Card,Card?FLinearColor(.94f,.7f,1):E==0?FLinearColor(1,.51f,.22f):E==1?FLinearColor(.51f,1,.83f):FLinearColor(.32f,.72f,1)});
  }
  return Result;
 };
 auto Drop=[this,Visuals,Stacked](FForestBrewChoice Choice){
  return FOnClicked::CreateLambda([this,Visuals,Choice,Stacked](){
   if(auto* System=Owner.Get())
   {
    const int32 Before=System->Sequence.Num();
    FVector2D Source=BrewGraph->GetCachedGeometry().AbsoluteToLocal(FSlateApplication::Get().GetCursorPos());
    // The overlay uses the graph's own coordinate system even after reflow.
    if(Stacked)
    {
     if(Source.X<418||Source.X>1440||Source.Y<810||Source.Y>1260)Source=FVector2D(660,1010);
    }
    else if(Source.X<0||Source.X>418||Source.Y<0||Source.Y>810)Source=FVector2D(214,310);
    bGuideExpanded=false;
    System->AddChoice(Choice);
    if(System->Sequence.Num()==Before+1)BrewGraph->Play(Visuals(System->Sequence),false,Source);
   }
   return FReply::Handled();
  });
 };
 Place(30,30,171,50,Text(L(TEXT("背包"),TEXT("Inventory")),28,Gold));
 Place(203,30,195,46,Link(L(TEXT("元素图鉴  J"),TEXT("Elements  J")),FOnClicked::CreateLambda([this](){
  bGuideExpanded=false;if(Owner.IsValid())Owner->OpenMajorGuide(false);return FReply::Handled();})));
 auto Bag=SNew(SVerticalBox);
 const FLinearColor Tints[]={FLinearColor(1,.49f,.25f),FLinearColor(.56f,.89f,.65f),FLinearColor(.42f,.76f,1)};
 const FString Names[]={L(TEXT("火"),TEXT("Fire")),L(TEXT("风"),TEXT("Wind")),L(TEXT("水"),TEXT("Water"))};
 auto Tip=[&](const FForestBrewChoice& C){
  FString Caption=Paragraph(C.Name);
  if(C.Card.Type==EAlchemyCardType::Pip)Caption+=TEXT("  ")+Names[Element(C)]+TEXT(" ")+FString::FromInt(C.Card.PipValue);
  auto Lines=SNew(SVerticalBox);
  Lines->AddSlot().AutoHeight()[Text(Caption,19,Gold,300)];
  if(!C.Description.IsEmpty())Lines->AddSlot().AutoHeight().Padding(0,5,0,0)[Text(C.Description,17,Light,300)];
  return SNew(SToolTip).BorderImage(FCoreStyle::Get().GetBrush(TEXT("NoBrush"))).TextMargin(FMargin(0))
    [SNew(SOverlay)+SOverlay::Slot()[Paint(EShape::Callout)]
     +SOverlay::Slot().Padding(18,15)[SNew(SBox).WidthOverride(304)[Lines]]];
 };
 // Four fixed columns per row. Generated names cannot change row heights.
 int32 ItemCount=0;
 for(int32 E=0;E<3;++E)
 {
  TSharedPtr<SHorizontalBox> Grid;
  int32 Count=0;
  for(const auto& C:Available)if(C.Card.Type==EAlchemyCardType::Pip&&Element(C)==E)
  {
   if(Count%4==0)
   {
    Grid=SNew(SHorizontalBox);
    Bag->AddSlot().AutoHeight().Padding(0,3)[Grid.ToSharedRef()];
   }
   ++Count;++ItemCount;
   auto Icon=SNew(SOverlay);
   Icon->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center)[Picture(C,180,55)];
   Icon->AddSlot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0,0,6,0)[Text(FString::FromInt(C.Card.PipValue),19,Gold)];
   auto Tile=SNew(SVerticalBox)
    +SVerticalBox::Slot().FillHeight(1)[Icon]
    +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
     [SNew(SBox).MaxDesiredWidth(87).HeightOverride(25)[Text(C.Name,16,Light)]];
   Grid->AddSlot().AutoWidth()[SNew(SBox).WidthOverride(91).HeightOverride(98)
     [SNew(SButton).ButtonStyle(&TileStyle()).IsEnabled(!A->bConfirming)
      .ContentPadding(2).ToolTip(Tip(C)).OnClicked(Drop(C))[Tile]]];
  }
  if(Count)Bag->AddSlot().AutoHeight().Padding(2,0,9,0)[Rule()];
 }
 if(!ItemCount)Bag->AddSlot().AutoHeight()[Text(L(TEXT("背包里没有可用的小物。"),TEXT("No keepsakes left in the bag.")),18,Muted,355)];
 Place(25,94,388,329,SNew(SBox).Tag(TEXT("BrewLayoutItems"))[Scroll(Bag)]);
 Place(26,432,177,45,Text(L(TEXT("今日日运"),TEXT("Fortunes")),26,Gold));
 Place(219,432,184,48,Link(L(TEXT("查看牌效 ›"),TEXT("Card effects ›")),FOnClicked::CreateLambda([this](){
  bGuideExpanded=false;if(Owner.IsValid())Owner->OpenMajorGuide();return FReply::Handled();})));
 auto Majors=SNew(SHorizontalBox);
 for(const auto& C:Available)if(C.Key.StartsWith(TEXT("major:")))
 {
  auto Tile=SNew(SVerticalBox);
  Tile->AddSlot().AutoHeight().HAlign(HAlign_Center)[Picture(C,193)];
  Tile->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0,8,0,0)
   [SNew(SBox).MaxDesiredWidth(114)[Text(C.Name,16,Light)]];
  Majors->AddSlot().AutoWidth()[SNew(SBox).WidthOverride(121)[SNew(SButton).ButtonStyle(&TileStyle())
   .IsEnabled(!A->bConfirming).ContentPadding(3).ToolTip(Tip(C)).OnClicked(Drop(C))[Tile]]];
 }
 if(Majors->NumSlots()==0)Majors->AddSlot().AutoWidth()[Text(L(TEXT("暂无日运"),TEXT("No fortunes available")),17,Muted)];
 Place(25,490,388,246,Scroll(Majors));
 if(!A->bConfirming)Place(20,750,185,44,Link(L(TEXT("‹ 换一份委托"),TEXT("‹ Requests")),FOnClicked::CreateLambda([this](){
  if(Owner.IsValid()){Owner->ReturnToRequests();}return FReply::Handled();})));
 if(!Teaching && !A->bConfirming)Place(231,750,159,44,Link(bHideBrewTips?L(TEXT("显示提示"),TEXT("Show tips")):L(TEXT("隐藏提示"),TEXT("Hide tips")),
  FOnClicked::CreateLambda([this](){bHideBrewTips=!bHideBrewTips;Refresh();return FReply::Handled();})));
 Place(1047,69,87,87,Portrait(Comm.CharacterId,87));
 Place(1146,72,267,36,Text(Name(Comm.CharacterId),21,Gold));
 Place(1146,109,267,64,Text(RequestTitle(Comm.OrderIndex),21,Light,262));
 const FString Note=Preview?ForestLanguage::Display(Comm.Wish):A->CommissionNote(Comm.OrderIndex);
 Place(1049,176,364,151,Scroll(Text(Note,19,Light,339)));
 Place(1049,334,353,1,Rule());
 auto Copy=SNew(SVerticalBox);
 const int64 Total=FMath::Abs(int64(Final.Fire))+FMath::Abs(int64(Final.Wind))+FMath::Abs(int64(Final.Water));
  ForestFirstBrew::State State;
  State.HasRequest=true;State.Count=Sequence.Num();State.Slots=SlotCount;State.Confirming=A->bConfirming;
  State.HasItem=Available.ContainsByPredicate([](const auto& C){return C.Card.Type==EAlchemyCardType::Pip;});
  State.Total=int32(FMath::Min<int64>(25,FMath::Abs(int64(Final.Fire))+FMath::Abs(int64(Final.Wind))+FMath::Abs(int64(Final.Water))));
  const int32 At=A->SelectedSlot;
  FString Change;
  if(Sequence.IsValidIndex(At) && Trace.IsValidIndex(At))
  {
   const auto& Card=Sequence[At];const auto& Step=Trace[At];
   State.Selected=true;State.Ignored=Step.bIgnored;State.Merged=Step.bMerged || Step.bFinalMerge;
   State.Side=Step.bSubAfter;State.Item=Card.Type==EAlchemyCardType::Pip;
   State.Next=Card.Type==EAlchemyCardType::Prefix || Card.Type==EAlchemyCardType::Court;
   State.Seal=Card.Type==EAlchemyCardType::Seal;
   State.Changed=!Same(Step.MainBefore,Step.MainAfter);
   State.StarWithoutWind=Card.CardId==TEXT("XVII") && !Step.ActiveBefore.Wind && !State.Changed;
   auto Difference=[&](const TCHAR* Label,int32 Before,int32 After)
   {
    if(Before==After)return;
    if(!Change.IsEmpty())Change+=TEXT("  ·  ");
    Change+=FString::Printf(TEXT("%s %d → %d"),Label,Before,After);
   };
   Difference(*L(TEXT("火"),TEXT("Fire")),Step.MainBefore.Fire,Step.MainAfter.Fire);
   Difference(*L(TEXT("风"),TEXT("Wind")),Step.MainBefore.Wind,Step.MainAfter.Wind);
   Difference(*L(TEXT("水"),TEXT("Water")),Step.MainBefore.Water,Step.MainAfter.Water);
  }
  const auto Hint=ForestFirstBrew::Select(State);
 const bool Warn=A->bConfirming||Total>24||State.Ignored;
 const bool Coaching=Tutorial && !bGuideExpanded && !Warn;
 const bool Tips=!Coaching && !bHideBrewTips;
 const bool OfferFortune=Available.ContainsByPredicate([](const auto& C){return C.Key.StartsWith(TEXT("major:"));}) && State.Count<SlotCount;
 bool NextTip=false;
 FString CoachTitle,CoachHelp;
 if(Coaching)
 {
  FString& Title=CoachTitle; FString& Help=CoachHelp;
  switch(Coach.At)
  {
   case CoachStep::Clues:
    if(State.HasItem){Glow(1038,65,379,265);Glow(202,27,201,55);}else Glow(1293,9,130,46);
    Title=L(TEXT("对照白天的线索"),TEXT("Follow her clues"));
    Help=L(TEXT("按 J 查阅元素图鉴，找找哪一档的效果最像她描述的情形。已有想法就直接选小物。"),TEXT("Press J to match her clues to an effect. Already have a strength in mind? Pick an item."));
    if(!State.HasItem){Title=L(TEXT("背包里没有小物"),TEXT("No ingredients"));Help=LessonText(ForestFirstBrew::Hint::Gather);}
    break;
   case CoachStep::Bag:
    Glow(13,85,395,343);
    Title=L(TEXT("放入第一件小物"),TEXT("Pick an ingredient"));
    Help=State.HasItem?L(TEXT("背包里图标旁的数字是它的分量。点一下就能入锅，封瓶前都可以取回。"),TEXT("The number beside each item is its strength. Click to add it. Take it back any time before sealing.")):LessonText(ForestFirstBrew::Hint::Gather);
    break;
   case CoachStep::Strength:
    Glow(525,518,423,55);Glow(439,616,759,133);
    Title=L(TEXT("亮点就是现在的药性"),TEXT("Follow the bright point"));
    Help=L(TEXT("火、风、水分别相加。看锅下方的数值，再对照委托。"),TEXT("Fire, Wind and Water add up separately. Compare the totals under the pot with her clues."));
    NextTip=true;break;
   case CoachStep::Fortune:
    Glow(14,432,392,306);
    Title=L(TEXT("用日运调准药性"),TEXT("Fine-tune with a Fortune"));
    Help=L(TEXT("点「查看牌效」先读一读。牌会按入锅顺序生效，试试把它放在不同的位置。"),TEXT("Open Card effects. A Fortune acts when its turn comes. Try it in different slots."));
    NextTip=true;break;
   case CoachStep::Order:
    Glow(439,615,758,187);
    Title=L(TEXT("调整入锅顺序"),TEXT("Change the order"));
    Help=State.Count>=SlotCount?LessonText(ForestFirstBrew::Hint::Full):L(TEXT("点下方槽位，用箭头前移或后移。看锅下的数值变了多少，也可以取回重放。"),TEXT("Select a slot. Move it with the arrows, or take it back. Watch the totals under the pot."));
    NextTip=true;break;
   case CoachStep::Seal:
    Glow(1040,543,368,53);Glow(1206,625,214,84);
    Title=L(TEXT("再核对一次委托"),TEXT("Check her request"));
    Help=L(TEXT("可以留空槽。药性总量别超过 24。调好后点「封瓶交付」，再确认才会用掉材料。"),TEXT("Slots may stay empty. Keep total strength at 24 or less. Seal the potion, then confirm to spend the ingredients."));
    break;
   default:break;
  }
  if(State.Selected && Coach.At==CoachStep::Order &&
     (State.Merged || State.Side || State.Next || State.Seal || !State.Changed))
   Help=LessonText(Hint);
 }
 if(Tutorial && A->bConfirming)Glow(1207,623,212,140);
 auto Display=[&](int32 I){
  auto Choice=A->Sequence[I];
  if(const auto* Current=All.FindByPredicate([&](const auto& V){return V.Key==Choice.Key;}))
  {Choice.Name=Current->Name;Choice.Description=Current->Description;}
  return Choice;
 };
 const bool Prompt=Tutorial && !bGuideExpanded;
 const float ParagraphWidth=Prompt?320.f:339.f;
 const auto AddLine=[&](const FString& Content,int32 Size,FLinearColor Color){
  if(Content.IsEmpty())return;
  const float Gap=Copy->NumSlots()?4.f:0.f;
  Copy->AddSlot().AutoHeight().Padding(0,Gap,0,0)[Text(Content,Size,Color,ParagraphWidth)];
 };
 if(A->bConfirming)
 {
  AddLine(FString::Format(*L(TEXT("把这瓶药交给 {0}？"),TEXT("Deliver this potion to {0}?")),{Name(Comm.CharacterId)}),23,Gold);
  if(Hint!=ForestFirstBrew::Hint::Confirm)AddLine(LessonText(Hint),18,Light);
 }
 else if(Warn)AddLine(LessonText(Hint),19,Gold);
 else if(Coaching)
 {
  if(State.StarWithoutWind){CoachTitle=L(TEXT("锅里还没有风"),TEXT("No Wind to double"));CoachHelp=LessonText(Hint);}
  else if(!Change.IsEmpty() && (Coach.At==CoachStep::Strength || Coach.At==CoachStep::Order))
  {
   CoachTitle=Change;
   if(State.Selected && !State.Item && !State.Merged && !State.Side)CoachHelp=Reaction(Display(At),Trace[At]);
  }
  AddLine(CoachTitle,21,Gold);
  AddLine(CoachHelp,18,Light);
 }
 else if(State.Selected)
 {
  const auto C=Display(At);
  AddLine(C.Name,23,Gold);
  AddLine(Change.IsEmpty()?L(TEXT("主锅药性未变"),TEXT("Main brew unchanged")):Change,22,Light);
  if(State.StarWithoutWind)AddLine(LessonText(Hint),18,Light);
  else if(!State.Item||State.Side||State.Merged)AddLine(Reaction(C,Trace[At]),18,Light);
  else if(Tips)AddLine(LessonText(Hint),18,Muted);
 }
 else AddLine(Tips?LessonText(Hint):L(TEXT("从背包选取材料，点下方的槽位查看变化。"),TEXT("Choose from the bag. Select a slot below to see its effect.")),19,Light);
 if(Prompt)
 {
  const bool Down=Stacked || A->bConfirming || Coach.At==CoachStep::Order || Coach.At==CoachStep::Strength || Coach.At==CoachStep::Seal;
  Place(1032,342,391,202,SNew(SBox).VAlign(VAlign_Top)
   [SNew(SBox).MaxDesiredHeight(202)[SNew(SOverlay).Tag(TEXT("BrewGuideStep"))
   +SOverlay::Slot()[Paint(Down?EShape::CalloutDown:EShape::CalloutLeft)]
   +SOverlay::Slot().Padding(Down?20.f:31.f,15,14,Down?28.f:15.f)[Scroll(Copy)]]]);
 }
 else Place(1049,353,368,190,Scroll(Copy));
 if(NextTip)
 {
  const FString More=Coach.At==CoachStep::Order?L(TEXT("核对药性 ›"),TEXT("Check brew ›")):
   Coach.At==CoachStep::Strength && OfferFortune?L(TEXT("了解日运 ›"),TEXT("Fortunes ›")):L(TEXT("调整顺序 ›"),TEXT("Order ›"));
  Place(1229,550,191,42,Link(More,FOnClicked::CreateLambda([this,OfferFortune](){Coach.Advance(OfferFortune);Refresh();return FReply::Handled();})));
 }
 Place(1047,552,NextTip?179:358,40,Text(FString::Format(*L(TEXT("药性 {0} / 24"),TEXT("Strength {0} / 24")),{Total}),17,Total>24?Gold:Muted));
 Place(444,568,219,48,Text(L(TEXT("入锅顺序"),TEXT("Brewing order")),20,Gold));
 if(!A->bConfirming)Place(663,567,260,42,Link(bGuideExpanded?L(TEXT("收起说明"),TEXT("Hide guide")):L(TEXT("说明与修饰牌"),TEXT("Guide & modifiers")),
  FOnClicked::CreateLambda([this](){bGuideExpanded=!bGuideExpanded;Refresh();return FReply::Handled();})));
 if(bGuideExpanded)
 {
  auto Guide=SNew(SVerticalBox);
  Guide->AddSlot().AutoHeight()[Text(L(TEXT("亮点表示当前药性，紫线记录入锅顺序。青色虚线是副锅，合并时才会影响主锅。"),TEXT("The bright point marks the brew. Purple tracks each step. Blue tracks a side brew until it merges.")),18,Light,335)];
  Guide->AddSlot().AutoHeight().Padding(0,10)[Rule()];
  for(const auto& C:All)if(C.Key.StartsWith(TEXT("court:")))
   Guide->AddSlot().AutoHeight()[SNew(SButton).ButtonStyle(&TileStyle()).HAlign(HAlign_Left).ContentPadding(FMargin(6,5))
    .ToolTip(Tip(C)).OnClicked(Drop(C))[Text(C.Name,18,Gold,312)]];
  Place(1033,61,391,269,SNew(SOverlay)
   +SOverlay::Slot()[SNew(SImage).Image(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"))).ColorAndOpacity(ForestWorkbenchStyle::Color(TEXT("131A21")))]
   +SOverlay::Slot()[Paint(EShape::Callout)]
   +SOverlay::Slot().Padding(18,16)[Scroll(Guide)]);
 }
 if(!A->bConfirming && !Sequence.IsEmpty())Place(927,567,112,42,Link(L(TEXT("重放"),TEXT("Replay")),
  FOnClicked::CreateLambda([this,Visuals](){if(Owner.IsValid())BrewGraph->Play(Visuals(Owner->Sequence),true);return FReply::Handled();})));
 auto Slots=SNew(SHorizontalBox);
 for(int32 I=0;I<SlotCount;++I)
 {
  const bool Taken=A->Sequence.IsValidIndex(I);
  auto Tile=SNew(SVerticalBox);
  TSharedPtr<IToolTip> Detail;
  if(Taken)
  {
   const auto C=Display(I);
   Detail=Tip(C);
   const bool Pip=C.Card.Type==EAlchemyCardType::Pip;
   auto Visual=SNew(SOverlay);
   Visual->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center)[Picture(C,87,58)];
   if(Pip)Visual->AddSlot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0,0,5,0)
    [Text(FString::FromInt(C.Card.PipValue),18,Tints[Element(C)])];
   Tile->AddSlot().FillHeight(1)[Visual];
   // Give the caption a left origin when it overflows. Centering an
   // over-wide text run cuts off both ends before Slate can add the ellipsis.
   auto Caption=Text(C.Name,16,Light);
   const float CaptionRoom=(754.f-(SlotCount-1)*(SlotCount>4?16.f:26.f))/FMath::Max(1,SlotCount)-16.f;
   if(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(
      Paragraph(C.Name),ForestWorkbenchStyle::Font(16)).X<=CaptionRoom)
    Caption->SetJustification(ETextJustify::Center);
   Tile->AddSlot().AutoHeight()[SNew(SBox).HeightOverride(24)[Caption]];
  }
  else Tile->AddSlot().FillHeight(1).HAlign(HAlign_Center).VAlign(VAlign_Center)[Text(FString::FromInt(I+1),24,Muted)];
  if(I>0)Slots->AddSlot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(SlotCount>4?16:26).HAlign(HAlign_Center)[Text(TEXT("›"),20,Gold)]];
  Slots->AddSlot().FillWidth(1).Padding(2,0)[SNew(SBox).Tag(FName(*FString::Printf(TEXT("SlotTools%d"),I)))
   [SNew(SBorder).BorderImage(SlotBorder(Taken&&I==At)).Padding(4)
    [SNew(SButton).IsEnabled(Taken && !A->bConfirming).ButtonStyle(&TileStyle())
     .ToolTip(Detail).ContentPadding(0).OnClicked_Lambda([this,I](){
      if(Owner.IsValid()){Owner->SelectedSlot=I;Refresh();}return FReply::Handled();})[Tile]]]];
 }
 Place(442,618,754,129,Slots);
 auto Tools=SNew(SHorizontalBox);
 auto Control=[&](FString Label,bool Enabled,FOnClicked Action){
  Tools->AddSlot().FillWidth(1)[SNew(SBox).IsEnabled(Enabled)[Link(Label,Action)]];
 };
 const bool Valid=Sequence.IsValidIndex(At);
 Control(L(TEXT("← 前移"),TEXT("← Earlier")),Valid&&At>0,FOnClicked::CreateLambda([this](){if(Owner.IsValid())Owner->MoveSlot(-1);return FReply::Handled();}));
 Control(L(TEXT("取回"),TEXT("Return")),Valid,FOnClicked::CreateLambda([this](){if(Owner.IsValid())Owner->RemoveSlot();return FReply::Handled();}));
 Control(L(TEXT("后移 →"),TEXT("Later →")),Valid&&At+1<Sequence.Num(),FOnClicked::CreateLambda([this](){if(Owner.IsValid())Owner->MoveSlot(1);return FReply::Handled();}));
 Control(L(TEXT("全部取回"),TEXT("Return all")),!Sequence.IsEmpty(),FOnClicked::CreateLambda([this](){if(Owner.IsValid())Owner->ClearSequence();return FReply::Handled();}));
 if(!A->bConfirming)Place(448,754,741,44,Tools);
 Place(1218,641,184,60,SNew(SBox).Tag(TEXT("WorkbenchActions"))
  [Gilt(A->bConfirming?L(TEXT("确认交付"),TEXT("Deliver")):L(TEXT("封瓶交付"),TEXT("Seal potion")),
   FOnClicked::CreateLambda([this](){bGuideExpanded=false;if(Owner.IsValid()){Owner->ConfirmBrew();}return FReply::Handled();}),!Sequence.IsEmpty())]);
 if(A->bConfirming)Place(1214,711,199,45,Link(L(TEXT("再改改"),TEXT("Go back")),FOnClicked::CreateLambda([this](){
  if(Owner.IsValid()){Owner->bConfirming=false;Owner->Status.Reset();Refresh();}return FReply::Handled();})));
 else if(!A->Status.IsEmpty()&&!A->Status.StartsWith(TEXT("已放入调配槽"))&&!A->Status.StartsWith(TEXT("点击素材或大牌")))
  Place(1212,706,209,90,Scroll(Text(A->Status,15,Light,185)));
 Board->AddSlot().Padding(Stacked?-Rail:0.f,0.f,0.f,0.f)[BrewGraph.ToSharedRef()];
 Mount();
}

#if WITH_EDITOR
void UForestBrewWidget::SetWorkbenchLayoutPreview(FVector2D Size,bool Stress)
{
 bWorkbenchPreview=true;PreviewChoices.Reset();auto* A=Owner.Get();if(!A)return;A->Sequence.Reset();A->SelectedSlot=5;
 struct Item{const TCHAR* Z;const TCHAR* E;int Element;int Value;const TCHAR* Card;};
 const Item Items[]={
 {ForestLanguage::Translate(TEXT("温热的蜡结")),TEXT("Warm Wax Knot"),0,2,TEXT("")},{ForestLanguage::Translate(TEXT("暖光的柴核")),TEXT("Glowing Wood Kernel"),0,3,TEXT("")},{ForestLanguage::Translate(TEXT("留火的木片")),TEXT("Emberwood Chip"),0,4,TEXT("")},
 {ForestLanguage::Translate(TEXT("轻响的纸角")),TEXT("Whispering Paper Corner"),1,1,TEXT("")},{ForestLanguage::Translate(TEXT("打旋的叶片")),TEXT("Whirling Leaf"),1,4,TEXT("")},{ForestLanguage::Translate(TEXT("折起的风帆")),TEXT("Folded Windsail"),1,5,TEXT("")},
 {ForestLanguage::Translate(TEXT("含露的石子")),TEXT("Dew-filled Pebble"),2,1,TEXT("")},{ForestLanguage::Translate(TEXT("落雨的贝壳")),TEXT("Raining Shell"),2,2,TEXT("")},{ForestLanguage::Translate(TEXT("潮湿的丝带")),TEXT("Damp Ribbon"),2,3,TEXT("")},{ForestLanguage::Translate(TEXT("不干的墨滴")),TEXT("Never-drying Inkdrop"),2,4,TEXT("")},
 {ForestLanguage::Translate(TEXT("星")),TEXT("The Star"),0,0,TEXT("XVII")},{ForestLanguage::Translate(TEXT("女祭司")),TEXT("The Priestess"),0,0,TEXT("II")},
 {ForestLanguage::Translate(TEXT("炉火纽扣")),TEXT("Hearthfire Button"),0,5,TEXT("")},{ForestLanguage::Translate(TEXT("皇帝")),TEXT("The Emperor"),0,0,TEXT("IV")},
 {ForestLanguage::Translate(TEXT("没有舌头的铜铃")),TEXT("Clapperless Copper Bell"),1,3,TEXT("")},{ForestLanguage::Translate(TEXT("烫金的线轴")),TEXT("Gilded Spool"),0,1,TEXT("")},{ForestLanguage::Translate(TEXT("装着小雨的瓶子")),TEXT("Bottled Drizzle"),2,6,TEXT("")},{ForestLanguage::Translate(TEXT("空心羽管")),TEXT("Hollow Quill"),1,2,TEXT("")}};
 for(int32 I=0;I<static_cast<int32>(UE_ARRAY_COUNT(Items));++I){const auto& S=Items[I];FForestBrewChoice C;C.Key=FString(S.Card).IsEmpty()?FString::Printf(TEXT("fixture:%d"),I):FString(TEXT("major:"))+S.Card;
 C.Card.Type=FString(S.Card).IsEmpty()?EAlchemyCardType::Pip:EAlchemyCardType::Transform;C.Card.CardId=FName(S.Card);C.Card.Element=S.Element==0?EAlchemyElement::Fire:S.Element==1?EAlchemyElement::Wind:EAlchemyElement::Water;C.Card.PipValue=S.Value;C.Name=ForestLanguage::Pick(S.Z,S.E);
 if(Stress)C.Name=ForestLanguage::Pick(ForestLanguage::Translate(TEXT("这是一件名称非常长而且仍然必须完整保留但绝对不能推动取回与换序按钮移动的测试物品")),TEXT("A Very Long Item Name That Must Wrap Inside Its Own Scroll Area Without Moving Any Return Or Reorder Button"));
 C.Description=ForestLanguage::Pick(ForestLanguage::Translate(TEXT("排版示例，不写入背包或存档。")),TEXT("Layout sample; never saved or added to inventory."));PreviewChoices.Add(C);if(I>=12)A->Sequence.Add(C);}
 A->Status=ForestLanguage::Pick(ForestLanguage::Translate(TEXT("真实 Slate · 示例物品，非实际游玩记录")),TEXT("Real Slate · sample items, not a gameplay record"));NativeTick(FGeometry::MakeRoot(Size,FSlateLayoutTransform()),0);Refresh();
}
#endif

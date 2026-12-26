#include "Widgets/SOverlay.h"
#include "Widgets/Layout/SScaleBox.h"
#include "ForestNPCPortraits.h"
#include "Framework/Application/SlateApplication.h"
#include "ForestAlchemy.h"
#include "ForestFirstBrew.h"
#include "ForestLanguage.h"
#include "ForestBrewGraph.h"
#include "ForestUITheme.h"
#include "ForestWorkbenchStyle.h"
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
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/SNullWidget.h"
namespace WorkbenchUI
{
 FString L(const TCHAR* Z,const TCHAR* E){return ForestLanguage::Pick(Z,E);}
 const FLinearColor Light=ForestWorkbenchStyle::Color(TEXT("EFE4C9")),Muted=ForestWorkbenchStyle::Color(TEXT("C3C6A8"));
 const FButtonStyle& Style(bool Item=false,bool Tool=false){
  static const auto Make=[](bool I,bool T){FButtonStyle B;B.SetNormal(FSlateRoundedBoxBrush(ForestWorkbenchStyle::Color(I?TEXT("28372B55"):T?TEXT("88724EFF"):TEXT("536642FF")),I?4.f:T?2.f:3.f,ForestWorkbenchStyle::Color(I?TEXT("A3A78433"):T?TEXT("88724EFF"):TEXT("A5A16DFF")),I?1.f:T?0.f:1.f));B.SetHovered(FSlateRoundedBoxBrush(ForestWorkbenchStyle::Color(I?TEXT("B8B48922"):TEXT("687851FF")),4.f,ForestWorkbenchStyle::Color(TEXT("DDC689FF")),1.f));B.SetPressed(B.Hovered);B.SetDisabled(FSlateRoundedBoxBrush(ForestWorkbenchStyle::Color(TEXT("3C4736FF")),3.f));B.SetNormalPadding(FMargin(0));B.SetPressedPadding(FMargin(0));return B;};
  static const FButtonStyle Normal=Make(false,false),Inventory=Make(true,false),Tools=Make(false,true);return Item?Inventory:Tool?Tools:Normal;
 }
 TSharedRef<STextBlock> Text(const FString& S,int32 Size=16,FLinearColor Color=Light,float WrapWidth=0)
 {return SNew(STextBlock).Text(FText::FromString(ForestLanguage::Display(S))).Font(ForestWorkbenchStyle::Font(Size)).ColorAndOpacity(Color).WrapTextAt(WrapWidth).AutoWrapText(WrapWidth<=0).WrappingPolicy(ETextWrappingPolicy::AllowPerCharacterWrapping);}
 TSharedRef<SWidget> Button(const FString& S,FOnClicked Click,bool Tool=false)
 {return SNew(SButton).ButtonStyle(&Style(false,Tool)).ContentPadding(Tool?FMargin(4,3):FMargin(14,9)).OnClicked(Click)[Text(S,Tool?12:15)];}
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
 auto* G=Preview?nullptr:A->GetWorld()->GetGameInstance()->GetSubsystem<UAlchemyGameplaySubsystem>();
 FAlchemyCommissionDefinition Comm;const bool Has=Preview?true:A->CurrentCommission(Comm);if(Preview){Comm.SlotCount=6;Comm.Wish=L(ForestLanguage::Translate(TEXT("正在为 Natta 试配 · 烘干新炉壁")),TEXT("Brewing for Natta · Drying the New Furnace Walls"));}const int32 SlotCount=Has?Comm.SlotCount:0;
 TArray<FAlchemyCardSequenceItem> Sequence;for(const auto& C:A->Sequence)Sequence.Add(C.Card);
 FAlchemyVector Final;int32 Cost=0;TArray<FAlchemyBrewStep> Trace;if(G)G->TraceAlchemySequence(Sequence,Final,Cost,Trace);
#if WITH_EDITOR
 if(Preview){const int32 Values[6][3]={{5,0,0},{10,0,0},{10,3,0},{11,3,0},{11,3,6},{11,5,6}};FAlchemyVector Before;
 for(int32 I=0;I<6;++I){FAlchemyBrewStep Step;Step.MainBefore=Before;Step.MainAfter.Fire=Values[I][0];Step.MainAfter.Wind=Values[I][1];Step.MainAfter.Water=Values[I][2];Step.ActiveBefore=Before;Step.ActiveAfter=Step.MainAfter;Before=Step.MainAfter;Trace.Add(Step);}Final=Before;}
#endif
 if(!BrewGraph.IsValid())BrewGraph=SNew(SForestBrewGraph);
 BrewGraph->SetTrace(Trace,Final,A->SelectedSlot);
 auto All=Preview?TArray<FForestBrewChoice>():A->Choices();
#if WITH_EDITOR
 if(Preview)All=PreviewChoices;
#endif
 TArray<FForestBrewChoice> Available;
 for(const auto& C:All)if(C.Key.StartsWith(TEXT("court:")) || !A->Sequence.ContainsByPredicate([&](const auto& S){return S.Key==C.Key;}))Available.Add(C);
 Available.Sort([](const auto& L,const auto& R){const int LE=Element(L),RE=Element(R);if(LE!=RE)return LE<RE;if(L.Card.PipValue!=R.Card.PipValue)return L.Card.PipValue<R.Card.PipValue;return L.Key<R.Key;});
 auto Board=SNew(SOverlay);
 Board->AddSlot()[SNew(SImage).Image(Art(TEXT("BrewDusk.png"))).Visibility(EVisibility::HitTestInvisible)];
 // One authored canvas in Slate units. Text scrolls within its own area, never below the controls.
 auto Place=[&](float X,float Y,float W,float H,TSharedRef<SWidget> Widget){
  Board->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(X,Y,0,0)
   [SNew(SBox).Visibility(EVisibility::SelfHitTestInvisible).WidthOverride(W).HeightOverride(H).Clipping(EWidgetClipping::ClipToBounds)[Widget]];
 };
 auto Link=[](const FString& Label,FOnClicked Action){
  return SNew(SButton).ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>(TEXT("NoBorder")))
   .ContentPadding(FMargin(5,4)).HAlign(HAlign_Center).VAlign(VAlign_Center).OnClicked(Action)
   [Text(Label,18,ForestWorkbenchStyle::Color(TEXT("FFE1AD")))];
 };
 auto Scroll=[](TSharedRef<SWidget> W){
  return SNew(SScrollBox).Style(&ScrollStyle())+SScrollBox::Slot()[W];
 };
 const FLinearColor Gold=ForestWorkbenchStyle::Color(TEXT("FFDCA2"));
 const auto Name=[](FName Id){return FString(Id==TEXT("blacksmith")?TEXT("Natta"):Id==TEXT("operator")?TEXT("Fawnia"):TEXT("Morganna"));};
 const auto Portrait=[](FName Id){
  return SNew(SBox).WidthOverride(80).HeightOverride(90)[SNew(SImage).Image(ForestNPCPortraits::BrushFor(Id))];
 };
 const auto Choices=Preview?TArray<FAlchemyCommissionDefinition>():A->Commissions();
 const auto LessonText=[](ForestFirstBrew::Hint Hint){return FString(ForestFirstBrew::Copy(Hint,ForestLanguage::IsEnglish()));};
 Place(0,0,418,810,SNew(SBorder).BorderImage(ForestTheme::Fill()).BorderBackgroundColor(ForestWorkbenchStyle::Color(TEXT("121B24F5"))));
 Place(574,266,320,265,SNew(SImage).Image(Art(TEXT("BrewPot.png"))));
 Place(1050,12,224,42,Link(L(TEXT("切换语言"),TEXT("Language")),FOnClicked::CreateLambda([this](){
  bLanguageSettingsOpen=!bLanguageSettingsOpen;PendingLanguage.Cancel();Refresh();return FReply::Handled();})));
 Place(1278,12,145,42,Link(L(TEXT("关闭  Esc"),TEXT("Close  Esc")),FOnClicked::CreateLambda([this](){
  if(Owner.IsValid())Owner->CloseWorkbench();return FReply::Handled();})));
 if(bLanguageSettingsOpen)
 {
 auto Language=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(8,5));
 Language->AddSlot()[Text(ForestLanguage::Translate(TEXT("界面语言 / Interface Language")),14)];
 Language->AddSlot()[Button(PendingLanguage.Pending==TEXT("zh-Hans")?ForestLanguage::Translate(TEXT("中文 ✓")):ForestLanguage::Translate(TEXT("中文")),FOnClicked::CreateLambda([this](){PendingLanguage.Select(TEXT("zh-Hans"));LanguageError.Reset();Refresh();return FReply::Handled();}))];
 Language->AddSlot()[Button(PendingLanguage.Pending==TEXT("en")?TEXT("English ✓"):TEXT("English"),FOnClicked::CreateLambda([this](){PendingLanguage.Select(TEXT("en"));LanguageError.Reset();Refresh();return FReply::Handled();}))];
 Language->AddSlot()[SNew(SBox).IsEnabled(!PendingLanguage.Pending.IsEmpty())[Button(ForestLanguage::Translate(TEXT("确认切换 / Apply")),FOnClicked::CreateLambda([this](){if(ForestLanguage::Confirm(PendingLanguage.Pending)){PendingLanguage.Cancel();LanguageError.Reset();}else LanguageError=ForestLanguage::Translate(TEXT("语言设置保存失败，原语言不变。 / Could not save the language setting; the current language is unchanged."));Refresh();return FReply::Handled();}))]];
 Language->AddSlot()[Button(ForestLanguage::Translate(TEXT("取消 / Cancel")),FOnClicked::CreateLambda([this](){PendingLanguage.Cancel();LanguageError.Reset();Refresh();return FReply::Handled();}))];
 Body->AddSlot().AutoHeight().Padding(0,0,0,8)[Language];
 if(!LanguageError.IsEmpty())Body->AddSlot().AutoHeight()[Text(LanguageError,13)];
 }
 using CoachStep=ForestBrewCoach::Step;
 const bool FirstNight=!Preview && A->GetDay()==1;
 if(FirstNight)Coach.Observe(Has?Comm.OrderIndex:0,Sequence.Num(),
  A->Sequence.ContainsByPredicate([](const auto& Entry){return Entry.Key.StartsWith(TEXT("major:"));}),A->bConfirming);
 const bool Teaching=FirstNight && !Coach.Skipped && !bLanguageSettingsOpen;
 const bool Intro=Teaching && Has && Coach.At==CoachStep::Intro;
 auto Glow=[&](float X,float Y,float W,float H)
 {
  static const FSlateRoundedBoxBrush Rim(FLinearColor(1,.82f,.41f,.025f),3.f,ForestWorkbenchStyle::Color(TEXT("FBD590")),2.f);
  Place(X,Y,W,H,SNew(SImage).Image(&Rim).Visibility(EVisibility::HitTestInvisible));
 };
 auto Skip=[this](){Coach.Skip();Refresh();return FReply::Handled();};
 auto Mount=[&](){
  auto Stack=SNew(SOverlay);
  Stack->AddSlot()[Board];
  if(Intro)
  {
   Board->SetEnabled(false);
   Stack->AddSlot()[SNew(SBorder).BorderImage(ForestTheme::Fill()).BorderBackgroundColor(FLinearColor(0,0,0,.62f))];
   static const FSlateRoundedBoxBrush Panel(ForestWorkbenchStyle::Color(TEXT("172732")),4.f,ForestWorkbenchStyle::Color(TEXT("B29765")),1.5f);
   auto Begin=FOnClicked::CreateLambda([this](){Coach.Begin();Refresh();return FReply::Handled();});
   Stack->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center)
   [SNew(SBox).WidthOverride(690)[SNew(SBorder).BorderImage(&Panel).Padding(FMargin(40,31))
    [SNew(SVerticalBox)
     +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Text(L(TEXT("第一夜 · 调第一瓶药"),TEXT("First night · Your first potion")),30,Gold)]
     +SVerticalBox::Slot().AutoHeight().Padding(0,20)[Text(L(TEXT("先读右边的委托。她希望药起什么作用？按 J 翻开元素图鉴，找出最贴近她描述的效果。"),TEXT("Read her request on the right. What must the potion do? Press J to find a matching effect in the element guide.")),22,Light,600)]
     +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Text(L(TEXT("火 2   +   火 3    →    火 5"),TEXT("Fire 2   +   Fire 3    →    Fire 5")),29,Gold)]
     +SVerticalBox::Slot().AutoHeight().Padding(0,18)[Text(L(TEXT("同种元素的分量会相加。日运能改变药性，换一换入锅顺序，试着调得更准。封瓶前可以取回材料。"),TEXT("Like elements add up. Use a Fortune and try different orders to fine-tune the brew. You can take items back until you seal the bottle.")),21,Light,600)]
     +SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox)
      +SHorizontalBox::Slot().VAlign(VAlign_Center)[Link(L(TEXT("跳过引导"),TEXT("Skip guide")),FOnClicked::CreateLambda(Skip))]
      +SHorizontalBox::Slot().VAlign(VAlign_Center)[SNew(SButton).ButtonStyle(&Style(false,true)).HAlign(HAlign_Center).ContentPadding(12).OnClicked(Begin)
       [Text(L(TEXT("开始调药"),TEXT("Start brewing")),22,ForestTheme::Ink)]]]
    ]]];
  }
  Body->AddSlot().FillHeight(1)[SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::Both)
   [SNew(SBox).WidthOverride(1440).HeightOverride(810)[Stack]]];
 };
 if(FirstNight && !Intro && !bLanguageSettingsOpen)
 {
  Place(828,12,201,42,Link(Coach.Skipped?L(TEXT("回看引导"),TEXT("Replay guide")):L(TEXT("跳过引导"),TEXT("Skip guide")),
    FOnClicked::CreateLambda([this](){if(Coach.Skipped){Coach.Replay();bHideBrewTips=false;}else Coach.Skip();Refresh();return FReply::Handled();})));
 }
 if(!Has)
 {
  Place(29,42,355,65,Text(L(TEXT("今晚的委托"),TEXT("Tonight’s requests")),29,Gold));
  auto Requests=SNew(SVerticalBox);
  for(const auto& Request:Choices)
  {
   auto Entry=SNew(SHorizontalBox);
   Entry->AddSlot().AutoWidth().VAlign(VAlign_Center)[Portrait(Request.CharacterId)];
   auto Details=SNew(SVerticalBox);
   Details->AddSlot().AutoHeight()[Text(Name(Request.CharacterId),24,Gold)];
   Details->AddSlot().AutoHeight().Padding(0,8)[Text(A->CommissionNote(Request.OrderIndex),18,Light,220)];
   Entry->AddSlot().FillWidth(1).Padding(16,0,0,0)[Details];
   Requests->AddSlot().AutoHeight().Padding(0,8)[SNew(SButton).ButtonStyle(&Style(true)).ContentPadding(10)
    .OnClicked_Lambda([this,Request](){if(Owner.IsValid())Owner->ChooseCommission(Request.OrderIndex);return FReply::Handled();})[Entry]];
  }
  Place(22,110,374,666,Scroll(Requests));
  Place(470,77,750,70,Text(FString::Format(*L(TEXT("第 {0} 天 · 夜间调配"),TEXT("Day {0} · Evening brewing")),{A->GetDay()}),32,Gold));
  Place(470,154,760,128,Text(Choices.IsEmpty()?L(TEXT("没有待调配的委托。合上工作台，按 K 查看手札。"),TEXT("No open requests. Close the workbench and press K to check your journal.")):LessonText(ForestFirstBrew::Hint::Choose),22,Light,730));
  if(FirstNight && !Choices.IsEmpty())
  {
   int32 Left=0;
   for(int32 Id:A->RequiredCommissions(A->GetDay()))if(!A->IsCommissionResolved(Id))++Left;
   const FString Progress=FString::Format(*L(TEXT("今晚还要调 {0} 瓶药。每份委托各一瓶，全部交付后，破晓时就能翻阅每个人的故事。"),TEXT("Potions left tonight: {0}. Brew one for each request. Deliver them all to read everyone’s story at dawn.")),{Left});
   Place(462,539,548,165,Text(Progress,21,Gold,540));
   if(Teaching)Glow(15,98,388,694);
  }
  Mount();return;
 }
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
 auto Drop=[this,Visuals](FForestBrewChoice Choice){
  return FOnClicked::CreateLambda([this,Visuals,Choice](){
   if(auto* System=Owner.Get())
   {
    const int32 Before=System->Sequence.Num();
    FVector2D Source=BrewGraph->GetCachedGeometry().AbsoluteToLocal(FSlateApplication::Get().GetCursorPos());
    if(Source.X<0||Source.X>418||Source.Y<0||Source.Y>810)Source=FVector2D(214,310);
    System->AddChoice(Choice);
    if(System->Sequence.Num()==Before+1)BrewGraph->Play(Visuals(System->Sequence),false,Source);
   }
   return FReply::Handled();
  });
 };
 Place(30,30,171,50,Text(L(TEXT("背包"),TEXT("Inventory")),28,Gold));
 Place(203,30,195,46,Link(L(TEXT("元素图鉴  J"),TEXT("Elements  J")),FOnClicked::CreateLambda([this](){
  if(Owner.IsValid())Owner->OpenMajorGuide(false);return FReply::Handled();})));
 auto Bag=SNew(SVerticalBox);
 const FLinearColor Tints[]={FLinearColor(1,.49f,.25f),FLinearColor(.56f,.89f,.65f),FLinearColor(.42f,.76f,1)};
 const FString Names[]={L(TEXT("火"),TEXT("Fire")),L(TEXT("风"),TEXT("Wind")),L(TEXT("水"),TEXT("Water"))};
 int32 ItemCount=0;
 for(int32 E=0;E<3;++E)
 {
  auto Grid=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(3,5));
  int32 Count=0;
  for(const auto& C:Available)if(C.Card.Type==EAlchemyCardType::Pip&&Element(C)==E)
  {
   ++Count;++ItemCount;
   auto Tile=SNew(SVerticalBox);
   auto Icon=SNew(SOverlay);
   Icon->AddSlot().HAlign(HAlign_Center)[Picture(C,180,53)];
   Icon->AddSlot().HAlign(HAlign_Right)[Text(FString::FromInt(C.Card.PipValue),20,Tints[E])];
   Tile->AddSlot().AutoHeight()[Icon];
   Tile->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0,6,0,0)[Text(C.Name,16,Light,82)];
   Grid->AddSlot()[SNew(SBox).WidthOverride(88).MinDesiredHeight(92)[SNew(SButton).ButtonStyle(&Style(true))
    .ContentPadding(3).ToolTipText(FText::FromString(ForestLanguage::Display(C.Description))).OnClicked(Drop(C))[Tile]]];
  }
  if(Count)Bag->AddSlot().AutoHeight().Padding(0,4)[Grid];
 }
 if(!ItemCount)Bag->AddSlot().AutoHeight()[Text(L(TEXT("背包里没有可用的小物。"),TEXT("No keepsakes left in the bag.")),17,Muted)];
 Place(20,90,390,337,Scroll(Bag));
 Place(30,438,180,45,Text(L(TEXT("今日日运"),TEXT("Fortunes")),25,Gold));
 Place(206,432,194,48,Link(L(TEXT("查看牌效 ›"),TEXT("Card effects ›")),FOnClicked::CreateLambda([this](){
  if(Owner.IsValid())Owner->OpenMajorGuide();return FReply::Handled();})));
 auto Majors=SNew(SHorizontalBox);
 for(const auto& C:Available)if(C.Key.StartsWith(TEXT("major:")))
 {
  auto Tile=SNew(SVerticalBox);
  Tile->AddSlot().AutoHeight().HAlign(HAlign_Center)[Picture(C,190)];
  Tile->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0,8)[Text(C.Name,16,Gold,109)];
  Majors->AddSlot().AutoWidth().Padding(3,0)[SNew(SBox).WidthOverride(117)[SNew(SButton).ButtonStyle(&Style(true))
   .ContentPadding(3).ToolTipText(FText::FromString(ForestLanguage::Display(C.Description))).OnClicked(Drop(C))[Tile]]];
 }
 if(Majors->NumSlots()==0)Majors->AddSlot().AutoWidth()[Text(L(TEXT("暂无日运"),TEXT("No fortunes available")),17,Muted)];
 Place(20,490,392,246,Scroll(Majors));
 Place(20,750,202,44,Link(L(TEXT("‹ 换一份委托"),TEXT("‹ Requests")),FOnClicked::CreateLambda([this](){
  if(Owner.IsValid())Owner->ReturnToRequests();return FReply::Handled();})));
 Place(231,750,159,44,Link(bHideBrewTips?L(TEXT("显示提示"),TEXT("Show tips")):L(TEXT("隐藏提示"),TEXT("Hide tips")),
  FOnClicked::CreateLambda([this](){bHideBrewTips=!bHideBrewTips;if(bHideBrewTips)Coach.Skip();Refresh();return FReply::Handled();})));
 Place(1047,70,80,90,Portrait(Comm.CharacterId));
 Place(1144,93,271,54,Text(Name(Comm.CharacterId),28,Gold));
 const FString Note=Preview?ForestLanguage::Display(Comm.Wish):A->CommissionNote(Comm.OrderIndex);
 Place(1047,171,358,150,Scroll(Text(Note,20,Light,335)));
 Place(1047,329,349,1,SNew(SImage).Image(ForestTheme::Fill()).ColorAndOpacity(FLinearColor(.86f,.7f,.41f,.5f)));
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
 const bool Coaching=Teaching && !Intro && !bGuideExpanded && !Warn;
 const bool Tips=!Coaching && !bHideBrewTips && (A->GetDay()==1||bGuideExpanded);
 const bool OfferFortune=Available.ContainsByPredicate([](const auto& C){return C.Key.StartsWith(TEXT("major:"));}) && State.Count<SlotCount;
 bool NextTip=false;
 FString CoachTitle,CoachHelp;
 if(Coaching)
 {
  FString& Title=CoachTitle; FString& Help=CoachHelp;
  switch(Coach.At)
  {
   case CoachStep::Clues:
    if(State.HasItem){Glow(1038,65,379,260);Glow(202,27,201,55);}else Glow(1277,10,149,47);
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
    Glow(553,518,404,49);Glow(439,616,759,133);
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
 if(Teaching && A->bConfirming)Glow(1207,623,212,140);
 auto Display=[&](int32 I){
  auto Choice=A->Sequence[I];
  if(const auto* Current=All.FindByPredicate([&](const auto& V){return V.Key==Choice.Key;}))
  {Choice.Name=Current->Name;Choice.Description=Current->Description;}
  return Choice;
 };
 if(Warn)Copy->AddSlot().AutoHeight().Padding(0,0,0,10)[Text(LessonText(Hint),19,Gold,333)];
 if(State.Selected)
 {
  const auto C=Display(At);
  Copy->AddSlot().AutoHeight()[Text(C.Name,23,Gold,333)];
  Copy->AddSlot().AutoHeight().Padding(0,6)[Text(Change.IsEmpty()?L(TEXT("主锅药性未变"),TEXT("Main brew unchanged")):Change,24,Light,333)];
 }
 if(!CoachTitle.IsEmpty())Copy->AddSlot().AutoHeight()[Text(CoachTitle,20,Gold,333)];
 if(!CoachHelp.IsEmpty())Copy->AddSlot().AutoHeight().Padding(0,5)[Text(CoachHelp,18,Light,333)];
 if(State.Selected)
 {
  if(Tips&&!Warn)Copy->AddSlot().AutoHeight().Padding(0,4)[Text(LessonText(Hint),18,Light,333)];
  if(!State.Item||State.Side||State.Merged)Copy->AddSlot().AutoHeight().Padding(0,5)[Text(Reaction(Display(At),Trace[At]),17,Muted,333)];
 }
 else if(!Warn&&!Coaching)Copy->AddSlot().AutoHeight()[Text(Tips?LessonText(Hint):L(TEXT("从背包选取材料，点下方的槽位查看变化。"),TEXT("Choose from the bag. Select a slot below to see its effect.")),19,Light,333)];
 Place(1047,348,363,194,Scroll(Copy));
 if(NextTip)
 {
  const FString More=Coach.At==CoachStep::Order?L(TEXT("核对药性 ›"),TEXT("Check brew ›")):
   Coach.At==CoachStep::Strength && OfferFortune?L(TEXT("了解日运 ›"),TEXT("Fortunes ›")):L(TEXT("调整顺序 ›"),TEXT("Order ›"));
  Place(1229,550,191,42,Link(More,FOnClicked::CreateLambda([this,OfferFortune](){Coach.Advance(OfferFortune);Refresh();return FReply::Handled();})));
 }
 Place(1047,552,NextTip?179:358,40,Text(FString::Format(*L(TEXT("药性 {0} / 24"),TEXT("Strength {0} / 24")),{Total}),17,Total>24?Gold:Muted));
 Place(444,568,219,48,Text(L(TEXT("入锅顺序"),TEXT("Brewing order")),20,Gold));
 Place(663,567,260,42,Link(bGuideExpanded?L(TEXT("收起说明"),TEXT("Hide guide")):L(TEXT("说明与修饰牌"),TEXT("Guide & modifiers")),
  FOnClicked::CreateLambda([this](){bGuideExpanded=!bGuideExpanded;Refresh();return FReply::Handled();})));
 if(bGuideExpanded)
 {
  auto Guide=SNew(SVerticalBox);
  Guide->AddSlot().AutoHeight()[Text(L(TEXT("亮点表示当前药性，紫线记录入锅顺序。青色虚线是副锅，合并时才会影响主锅。"),TEXT("The bright point marks the brew. Purple tracks each step. Blue tracks a side brew until it merges.")),18,Light,335)];
  auto Courts=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(6,6));
  for(const auto& C:All)if(C.Key.StartsWith(TEXT("court:")))Courts->AddSlot()[Button(C.Name,Drop(C),true)];
  Guide->AddSlot().AutoHeight().Padding(0,10)[Courts];
  Place(1042,62,377,261,SNew(SBorder).BorderBackgroundColor(ForestWorkbenchStyle::Color(TEXT("171B23"))).BorderImage(ForestTheme::Fill()).Padding(10)[Scroll(Guide)]);
 }
 if(!Sequence.IsEmpty())Place(927,567,112,42,Link(L(TEXT("↻ 重放"),TEXT("Replay")),
  FOnClicked::CreateLambda([this,Visuals](){if(Owner.IsValid())BrewGraph->Play(Visuals(Owner->Sequence),true);return FReply::Handled();})));
 auto Slots=SNew(SHorizontalBox);
 for(int32 I=0;I<SlotCount;++I)
 {
  const bool Taken=A->Sequence.IsValidIndex(I);
  auto Tile=SNew(SVerticalBox);
  FString Tooltip;
  if(Taken)
  {
   const auto C=Display(I);
   Tooltip=C.Name+TEXT("\n")+C.Description;
   const bool Pip=C.Card.Type==EAlchemyCardType::Pip;
   Tile->AddSlot().FillHeight(1).HAlign(HAlign_Center).VAlign(VAlign_Center)[Picture(C,89,62)];
   const FString Caption=Pip?C.Name+TEXT("  ")+Names[Element(C)]+TEXT(" ")+FString::FromInt(C.Card.PipValue):C.Name;
   Tile->AddSlot().AutoHeight()[SNew(SBox).HeightOverride(26)[SNew(STextBlock).Text(FText::FromString(Caption))
    .Justification(ETextJustify::Center).OverflowPolicy(ETextOverflowPolicy::Ellipsis).Font(ForestWorkbenchStyle::Font(16)).ColorAndOpacity(Pip?Tints[Element(C)]:Light)]];
  }
  else Tile->AddSlot().FillHeight(1).HAlign(HAlign_Center).VAlign(VAlign_Center)[Text(FString::FromInt(I+1),24,Muted)];
  Slots->AddSlot().FillWidth(1).Padding(3,0)[SNew(SBox).Tag(FName(*FString::Printf(TEXT("SlotTools%d"),I)))
   [SNew(SBorder).BorderImage(SlotBorder(Taken&&I==At)).Padding(4)
    [SNew(SButton).IsEnabled(Taken).ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>(TEXT("NoBorder")))
     .ToolTipText(FText::FromString(Tooltip)).ContentPadding(0).OnClicked_Lambda([this,I](){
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
 Place(448,754,741,44,Tools);
 static const auto Seal=[](){
  FButtonStyle B;B.SetNormal(FSlateRoundedBoxBrush(ForestWorkbenchStyle::Color(TEXT("F6D09B")),5.f));
  B.SetHovered(FSlateRoundedBoxBrush(ForestWorkbenchStyle::Color(TEXT("FFE1AD")),5.f));B.SetPressed(B.Hovered);return B;
 }();
 Place(1214,633,199,67,SNew(SBox).Tag(TEXT("WorkbenchActions"))[SNew(SButton).ButtonStyle(&Seal).HAlign(HAlign_Center).VAlign(VAlign_Center)
  .IsEnabled(!Sequence.IsEmpty()).OnClicked_Lambda([this](){if(Owner.IsValid())Owner->ConfirmBrew();return FReply::Handled();})
  [Text(A->bConfirming?L(TEXT("确认封瓶"),TEXT("Confirm sealing")):L(TEXT("封瓶交付"),TEXT("Seal potion")),21,ForestTheme::Ink)]]);
 if(A->bConfirming)Place(1214,711,199,45,Link(L(TEXT("再改改"),TEXT("Go back")),FOnClicked::CreateLambda([this](){
  if(Owner.IsValid()){Owner->bConfirming=false;Owner->Status.Reset();Refresh();}return FReply::Handled();})));
 else if(!A->Status.IsEmpty()&&!A->Status.StartsWith(TEXT("已放入调配槽"))&&!A->Status.StartsWith(TEXT("点击素材或大牌")))
  Place(1212,706,209,90,Scroll(Text(A->Status,15,Light,185)));
 Board->AddSlot()[BrewGraph.ToSharedRef()];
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
 for(int32 I=0;I<UE_ARRAY_COUNT(Items);++I){const auto& S=Items[I];FForestBrewChoice C;C.Key=FString(S.Card).IsEmpty()?FString::Printf(TEXT("fixture:%d"),I):FString(TEXT("major:"))+S.Card;
 C.Card.Type=FString(S.Card).IsEmpty()?EAlchemyCardType::Pip:EAlchemyCardType::Transform;C.Card.CardId=FName(S.Card);C.Card.Element=S.Element==0?EAlchemyElement::Fire:S.Element==1?EAlchemyElement::Wind:EAlchemyElement::Water;C.Card.PipValue=S.Value;C.Name=ForestLanguage::Pick(S.Z,S.E);
 if(Stress)C.Name=ForestLanguage::Pick(ForestLanguage::Translate(TEXT("这是一件名称非常长而且仍然必须完整保留但绝对不能推动取回与换序按钮移动的测试物品")),TEXT("A Very Long Item Name That Must Wrap Inside Its Own Scroll Area Without Moving Any Return Or Reorder Button"));
 C.Description=ForestLanguage::Pick(ForestLanguage::Translate(TEXT("排版示例，不写入背包或存档。")),TEXT("Layout sample; never saved or added to inventory."));PreviewChoices.Add(C);if(I>=12)A->Sequence.Add(C);}
 A->Status=ForestLanguage::Pick(ForestLanguage::Translate(TEXT("真实 Slate · 示例物品，非实际游玩记录")),TEXT("Real Slate · sample items, not a gameplay record"));NativeTick(FGeometry::MakeRoot(Size,FSlateLayoutTransform()),0);Refresh();
}
#endif

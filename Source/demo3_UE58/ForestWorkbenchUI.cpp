#include "ForestAlchemy.h"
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
 const FSlateBrush* Art(const TCHAR* File,bool Box=false)
 {
  static TMap<FString,TSharedPtr<FSlateDynamicImageBrush>> Cache;
  const FString Key=FString(File)+(Box?TEXT("box"):TEXT("image"));
  if(!Cache.Contains(Key)){
   const FString Path=FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()/TEXT("UI/Textures/Workbench")/File);
   if(!IFileManager::Get().FileExists(*Path)){UE_LOG(LogTemp,Warning,TEXT("Workbench art missing: %s"),*Path);return ForestTheme::Fill();}
   auto B=MakeShared<FSlateDynamicImageBrush>(FName(*Path),FString(File).Contains(TEXT("Tray"))?FVector2D(736,404):FString(File).Contains(TEXT("Cauldron"))?FVector2D(1536,1024):FVector2D(721,433));
   if(Box){B->ImageSize=FString(File).Contains(TEXT("Tray"))?FVector2D(159.47,87.53):FVector2D(69.22,69.28);B->DrawAs=ESlateBrushDrawType::Box;B->Margin=FString(File).Contains(TEXT("Tray"))?FMargin(60.f/736,60.f/404):FMargin(250.f/721,150.f/433);}
   Cache.Add(Key,B);
  }return Cache[Key].Get();
 }
 const FScrollBoxStyle& ScrollStyle(){static const FScrollBoxStyle S=[](){FScrollBoxStyle V=FCoreStyle::Get().GetWidgetStyle<FScrollBoxStyle>(TEXT("ScrollBox"));const auto& None=*FCoreStyle::Get().GetBrush(TEXT("NoBrush"));V.SetTopShadowBrush(None);V.SetBottomShadowBrush(None);V.SetLeftShadowBrush(None);V.SetRightShadowBrush(None);return V;}();return S;}
 const FSlateBrush* SlotBorder(bool Selected){static const FSlateRoundedBoxBrush Normal(ForestWorkbenchStyle::Color(TEXT("25221944")),1.f,ForestWorkbenchStyle::Color(TEXT("A38C6044")),1.f),Active(ForestWorkbenchStyle::Color(TEXT("C1A66C18")),1.f,ForestWorkbenchStyle::Color(TEXT("DDC786FF")),2.f);return Selected?&Active:&Normal;}
 int32 Element(const FForestBrewChoice& C){return C.Card.Element==EAlchemyElement::Fire?0:C.Card.Element==EAlchemyElement::Wind?1:2;}
 TSharedRef<SWidget> Picture(const FForestBrewChoice& C,float CardHeight=190,float IconSize=72)
 {
  if(C.Card.Type==EAlchemyCardType::Pip)return SNew(SBox).WidthOverride(IconSize).HeightOverride(IconSize)[SNew(SImage).Image(ForestTheme::ElementIcon(Element(C)))];
  if(const auto* B=ForestMajorArt::BrushFor(C.Card.CardId))return SNew(SBox).WidthOverride(CardHeight*142.f/512.f).HeightOverride(CardHeight)[SNew(SImage).Image(B)];
  return Text(L(ForestLanguage::Translate(TEXT("仪轨")),TEXT("Ritual")),18);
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
 StaticCastSharedPtr<SForestPaperBorder>(Paper)->SetArtworkVisible(false);Paper->SetPadding(FMargin(16));Paper->SetBorderImage(ForestTheme::Fill());Paper->SetBorderBackgroundColor(ForestWorkbenchStyle::Color(TEXT("27392F")));
 bool Preview=false;
#if WITH_EDITOR
 Preview=bWorkbenchPreview;
#endif
 auto* G=Preview?nullptr:A->GetWorld()->GetGameInstance()->GetSubsystem<UAlchemyGameplaySubsystem>();
 FAlchemyCommissionDefinition Comm;const bool Has=Preview?true:A->CurrentCommission(Comm);if(Preview){Comm.SlotCount=6;Comm.Wish=L(ForestLanguage::Translate(TEXT("正在为 Natta 试配 · 烘干新炉壁")),TEXT("Brewing for Natta · Drying the New Furnace Walls"));}const int32 SlotCount=Has?Comm.SlotCount:3;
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
 auto Header=SNew(SHorizontalBox);Header->AddSlot().FillWidth(1)[Text(FString::Format(*L(ForestLanguage::Translate(TEXT("小屋 · 第 {0} 天 · 夜间调配")),TEXT("Cottage · Day {0} · Evening Brewing")), {A->GetDay()}),27)];
 Header->AddSlot().AutoWidth()[Button(ForestLanguage::Translate(TEXT("中文 / English")),FOnClicked::CreateLambda([this](){bLanguageSettingsOpen=!bLanguageSettingsOpen;PendingLanguage.Cancel();Refresh();return FReply::Handled();}),true)];
 Header->AddSlot().AutoWidth().Padding(8,0)[Button(TEXT("×"),FOnClicked::CreateLambda([this](){if(Owner.IsValid())Owner->CloseWorkbench();return FReply::Handled();}),true)];
 Body->AddSlot().AutoHeight().Padding(0,0,0,18)[Header];
 if(bLanguageSettingsOpen){
 auto Language=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(8,5));
 Language->AddSlot()[Text(ForestLanguage::Translate(TEXT("界面语言 / Interface Language")),14)];
 Language->AddSlot()[Button(PendingLanguage.Pending==TEXT("zh-Hans")?ForestLanguage::Translate(TEXT("中文 ✓")):ForestLanguage::Translate(TEXT("中文")),FOnClicked::CreateLambda([this](){PendingLanguage.Select(TEXT("zh-Hans"));LanguageError.Reset();Refresh();return FReply::Handled();}))];
 Language->AddSlot()[Button(PendingLanguage.Pending==TEXT("en")?TEXT("English ✓"):TEXT("English"),FOnClicked::CreateLambda([this](){PendingLanguage.Select(TEXT("en"));LanguageError.Reset();Refresh();return FReply::Handled();}))];
 Language->AddSlot()[SNew(SBox).IsEnabled(!PendingLanguage.Pending.IsEmpty())[Button(ForestLanguage::Translate(TEXT("确认切换 / Apply")),FOnClicked::CreateLambda([this](){if(ForestLanguage::Confirm(PendingLanguage.Pending)){PendingLanguage.Cancel();LanguageError.Reset();}else LanguageError=ForestLanguage::Translate(TEXT("语言设置保存失败，原语言不变。 / Could not save the language setting; the current language is unchanged."));Refresh();return FReply::Handled();}))]];
 Language->AddSlot()[Button(ForestLanguage::Translate(TEXT("取消 / Cancel")),FOnClicked::CreateLambda([this](){PendingLanguage.Cancel();LanguageError.Reset();Refresh();return FReply::Handled();}))];
 Body->AddSlot().AutoHeight().Padding(0,0,0,8)[Language];
 Body->AddSlot().AutoHeight().Padding(0,0,0,8)[Text(L(ForestLanguage::Translate(TEXT("界面、图鉴和AI输出会按所选语言切换。旧物品与旧结算的译文按需生成，中文原文保留。")),TEXT("UI, guides and AI output use the selected language. Older items and result records are translated when needed; Chinese originals are preserved.")),12,Muted)];
 if(!LanguageError.IsEmpty())Body->AddSlot().AutoHeight()[Text(LanguageError,13)];
 }
 auto Bag=SNew(SVerticalBox);Bag->AddSlot().AutoHeight()[Text(L(ForestLanguage::Translate(TEXT("背包")),TEXT("Inventory")),22)];
 Bag->AddSlot().AutoHeight().Padding(0,7,0,12)[Text(L(ForestLanguage::Translate(TEXT("点击物品拿到工作台；取回后按元素与点数归位。")),TEXT("Click an item to place it on the workbench. Returned items are sorted by element and value.")),13,Muted)];
 const FString Names[]={L(ForestLanguage::Translate(TEXT("火元素")),TEXT("Fire")),L(ForestLanguage::Translate(TEXT("风元素")),TEXT("Wind")),L(ForestLanguage::Translate(TEXT("水元素")),TEXT("Water"))};
 for(int32 E=0;E<3;++E){Bag->AddSlot().AutoHeight().Padding(0,8,0,7)[Text(FString(Names[E])+L(ForestLanguage::Translate(TEXT(" · 从小到大")),TEXT(" · lowest value first")),16)];auto Grid=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(6,6));int32 Count=0;
  for(const auto& C:Available)if(C.Card.Type==EAlchemyCardType::Pip && Element(C)==E){++Count;
   auto Tile=SNew(SVerticalBox);Tile->AddSlot().AutoHeight().HAlign(HAlign_Center)[Picture(C,180,49)];Tile->AddSlot().AutoHeight().Padding(0,7,0,0)[Text(C.Name,12,Light,bCompact?96.f:90.f)];Tile->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0,7,0,0)[Text(FString::Format(TEXT("{0}{1}"),{E==0?L(ForestLanguage::Translate(TEXT("火")),TEXT("Fire ")):E==1?L(ForestLanguage::Translate(TEXT("风")),TEXT("Wind ")):L(ForestLanguage::Translate(TEXT("水")),TEXT("Water ")),C.Card.PipValue}),14)];
   Grid->AddSlot()[SNew(SBox).WidthOverride(bCompact?112:106).MinDesiredHeight(115)[SNew(SButton).ButtonStyle(&Style(true)).ToolTipText(FText::FromString(ForestLanguage::Display(C.Description))).ContentPadding(FMargin(6)).OnClicked_Lambda([this,C](){if(Owner.IsValid())Owner->AddChoice(C);return FReply::Handled();})[Tile]]];
  }
  if(!Count)Grid->AddSlot()[Text(L(ForestLanguage::Translate(TEXT("本组暂无可用物品")),TEXT("No items available in this group")),13,Muted)];
  Bag->AddSlot().AutoHeight()[Grid];
 }
 Bag->AddSlot().AutoHeight().Padding(0,22,0,10)[Text(L(ForestLanguage::Translate(TEXT("今天的日运")),TEXT("Today’s Fortunes")),20)];
 auto Majors=SNew(SHorizontalBox);int32 CardCount=0;
 for(const auto& C:Available)if(C.Key.StartsWith(TEXT("major:"))){++CardCount;auto Tile=SNew(SVerticalBox);Tile->AddSlot().AutoHeight().HAlign(HAlign_Center)[Picture(C,290)];Tile->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0,8)[Text(C.Name,15)];
 Majors->AddSlot().AutoWidth().Padding(16,0)[SNew(SButton).ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>(TEXT("NoBorder"))).ContentPadding(FMargin(8)).ToolTipText(FText::FromString(ForestLanguage::Display(C.Description))).OnClicked_Lambda([this,C](){if(Owner.IsValid())Owner->AddChoice(C);return FReply::Handled();})[Tile]];}
 if(!CardCount)Majors->AddSlot().AutoWidth()[Text(L(ForestLanguage::Translate(TEXT("今天没有待放入的日运；可能已放上工作台或已使用。")),TEXT("No unused fortunes remain here today. They may already be on the workbench or have been used.")),13,Muted)];
 Bag->AddSlot().AutoHeight().HAlign(HAlign_Center)[Majors];Bag->AddSlot().AutoHeight().Padding(0,12)[Button(L(ForestLanguage::Translate(TEXT("翻书 · 查阅日运用法")),TEXT("Open Spellbook · Fortune Guide")),FOnClicked::CreateLambda([this](){if(Owner.IsValid())Owner->OpenMajorGuide();return FReply::Handled();}))];
 Bag->AddSlot().AutoHeight()[Text(L(ForestLanguage::Translate(TEXT("放上台的物品暂时离开待选区，确认封瓶后才会消耗。")),TEXT("Placed items leave the selection area temporarily. They are consumed only when you confirm sealing.")),13,Muted)];
 auto Desk=SNew(SVerticalBox);Desk->AddSlot().AutoHeight()[Text(L(ForestLanguage::Translate(TEXT("炼药工作台")),TEXT("Alchemy Workbench")),21)];
 auto Customers=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(8,6));for(const auto& C:(Preview?TArray<FAlchemyCommissionDefinition>():A->Commissions()))Customers->AddSlot()[Button(C.CharacterId==TEXT("blacksmith")?L(ForestLanguage::Translate(TEXT("Natta · 铁匠")),TEXT("Natta · Blacksmith")):C.CharacterId==TEXT("operator")?L(ForestLanguage::Translate(TEXT("Fawnia · 接线员")),TEXT("Fawnia · Messenger")):L(ForestLanguage::Translate(TEXT("Morganna · 小说家")),TEXT("Morganna · Novelist")),FOnClicked::CreateLambda([this,C](){if(Owner.IsValid())Owner->ChooseCommission(C.OrderIndex);return FReply::Handled();}))];
 Desk->AddSlot().AutoHeight().Padding(0,10)[Customers];
 Desk->AddSlot().AutoHeight().Padding(0,0,0,12)[SNew(SBorder).BorderImage(ForestTheme::Fill()).BorderBackgroundColor(ForestTheme::HeaderPaper).Padding(12)
  [SNew(STextBlock).Text(FText::FromString(ForestLanguage::Display(Has?Comm.Wish+L(ForestLanguage::Translate(TEXT("\n委托标准交付后揭示，请根据对话与图鉴判断。")),TEXT("\nThe target is revealed after delivery. Use conversation clues and the field guide.")):L(ForestLanguage::Translate(TEXT("请先与同伴交谈并承担委托，再选择要调配的对象。")),TEXT("Talk with someone and take on a commission before choosing whom to brew for."))))).Font(ForestWorkbenchStyle::Font(16)).ColorAndOpacity(ForestTheme::Ink).AutoWrapText(true)]];
 Desk->AddSlot().AutoHeight().Padding(0,0,0,8)[Text(FString::Format(*L(ForestLanguage::Translate(TEXT("调配顺序 · 从左向右生效      {0} / {1} 项")),TEXT("Brewing order · left to right      {0} / {1} items")), {Sequence.Num(),SlotCount}),15)];
 auto Slots=SNew(SHorizontalBox);
 for(int32 I=0;I<SlotCount;++I){const bool Occupied=A->Sequence.IsValidIndex(I);auto Tile=SNew(SVerticalBox);
  Tile->AddSlot().AutoHeight()[Text(FString::FromInt(I+1),11,Muted)];
  if(Occupied){auto C=A->Sequence[I];if(const auto* Display=All.FindByPredicate([&](const auto& V){return V.Key==C.Key;})){C.Name=Display->Name;C.Description=Display->Description;}Tile->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0,4)[SNew(SBox).HeightOverride(190).VAlign(VAlign_Center)[Picture(C,190,82)]];Tile->AddSlot().FillHeight(1).Padding(0,4)[SNew(SScrollBox).Style(&ScrollStyle())+SScrollBox::Slot()[Text(C.Name,14,Light,100.f)]];
   Tile->AddSlot().AutoHeight().HAlign(HAlign_Center)[Text(C.Card.Type==EAlchemyCardType::Pip?FString::Format(TEXT("{0}{1}"),{Element(C)==0?L(ForestLanguage::Translate(TEXT("火")),TEXT("Fire ")):Element(C)==1?L(ForestLanguage::Translate(TEXT("风")),TEXT("Wind ")):L(ForestLanguage::Translate(TEXT("水")),TEXT("Water ")),C.Card.PipValue}):L(ForestLanguage::Translate(TEXT("日运")),TEXT("Fortune")),13)];
   auto Tools=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(3,4));Tools->AddSlot()[Button(L(ForestLanguage::Translate(TEXT("取回")),TEXT("Return")),FOnClicked::CreateLambda([this,I](){if(Owner.IsValid()){Owner->SelectedSlot=I;Owner->RemoveSlot();}return FReply::Handled();}),true)];
   if(I>0)Tools->AddSlot()[Button(TEXT("←"),FOnClicked::CreateLambda([this,I](){if(Owner.IsValid()){Owner->SelectedSlot=I;Owner->MoveSlot(-1);}return FReply::Handled();}),true)];
   if(I+1<Sequence.Num())Tools->AddSlot()[Button(TEXT("→"),FOnClicked::CreateLambda([this,I](){if(Owner.IsValid()){Owner->SelectedSlot=I;Owner->MoveSlot(1);}return FReply::Handled();}),true)];
   Tile->AddSlot().AutoHeight()[SNew(SBox).Tag(FName(*FString::Printf(TEXT("SlotTools%d"),I))).HeightOverride(26)[Tools]];
  }else Tile->AddSlot().FillHeight(1).VAlign(VAlign_Center)[Text(L(ForestLanguage::Translate(TEXT("待放入")),TEXT("Empty slot")),14,Muted)];
  Slots->AddSlot().AutoWidth().Padding(0,0,8,0)[SNew(SBox).WidthOverride(116).HeightOverride(336)
   [SNew(SBorder).BorderImage(SlotBorder(I==A->SelectedSlot)).Padding(8)
    [SNew(SButton).ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>(TEXT("NoBorder"))).ContentPadding(FMargin(0)).OnClicked_Lambda([this,I](){if(Owner.IsValid()){Owner->SelectedSlot=I;Refresh();}return FReply::Handled();})[Tile]]]];
 }
 Desk->AddSlot().AutoHeight()[SNew(SBorder).BorderImage(Art(TEXT("IngredientTray.png"),true)).Padding(16)[SNew(SBox).MinDesiredHeight(300).MaxDesiredHeight(480)[SNew(SScrollBox).Style(&ScrollStyle()).Orientation(Orient_Vertical)+SScrollBox::Slot()[SNew(SScrollBox).Style(&ScrollStyle()).Orientation(Orient_Horizontal)+SScrollBox::Slot()[Slots]]]]];
 auto Copy=SNew(SVerticalBox);
 Copy->AddSlot().AutoHeight().HAlign(HAlign_Right)[SNew(SBox).WidthOverride(70).HeightOverride(48)[SNew(SImage).Image(Art(TEXT("Cauldron.png")))]];
 if(A->Sequence.IsValidIndex(A->SelectedSlot) && Trace.IsValidIndex(A->SelectedSlot)){const auto& S=Trace[A->SelectedSlot];auto DisplayChoice=A->Sequence[A->SelectedSlot];if(const auto* Display=All.FindByPredicate([&](const auto& V){return V.Key==DisplayChoice.Key;})){DisplayChoice.Name=Display->Name;DisplayChoice.Description=Display->Description;}Copy->AddSlot().AutoHeight()[Text(DisplayChoice.Name,16)];
 Copy->AddSlot().AutoHeight().Padding(0,8)[Text(Reaction(DisplayChoice,S),14)];
 Copy->AddSlot().AutoHeight()[Text(L(ForestLanguage::Translate(TEXT("主锅操作前：")),TEXT("Main cauldron before: "))+Vector(S.MainBefore)+L(ForestLanguage::Translate(TEXT("\n主锅操作后：")),TEXT("\nMain cauldron after: "))+Vector(S.MainAfter),13)];
 }else Copy->AddSlot().AutoHeight()[Text(L(ForestLanguage::Translate(TEXT("点击工作台上的任一项，查看它如何改变药性。")),TEXT("Select a workbench item to see how it changes the brew.")),15)];
 Copy->AddSlot().AutoHeight().Padding(0,18,0,8)[Text(L(ForestLanguage::Translate(TEXT("整锅当前药性")),TEXT("Current Brew Properties")),16)];Copy->AddSlot().AutoHeight()[Text(Vector(Final),20)];
 const int64 Total=FMath::Abs(int64(Final.Fire))+FMath::Abs(int64(Final.Wind))+FMath::Abs(int64(Final.Water));
 Copy->AddSlot().AutoHeight().Padding(0,8)[Text(FString::Format(*L(ForestLanguage::Translate(TEXT("药性总量 {0} / 24{1}")),TEXT("Total strength {0} / 24{1}")), {Total,Total>24?L(ForestLanguage::Translate(TEXT(" · 已超过上限")),TEXT(" · over the limit")):TEXT("")}),13)];
 // Preserve the existing rules budget without per-item cost clutter or changing balance.
 Copy->AddSlot().AutoHeight()[Text(FString::Format(*L(ForestLanguage::Translate(TEXT("本份仪轨开销 {0} / 5；不是客人的标准或评分。")),TEXT("Ritual cost {0} / 5; this is not the customer’s target or score.")), {Cost}),12,Muted)];
 auto Plot=SNew(SVerticalBox);Plot->AddSlot().AutoHeight()[Text(L(ForestLanguage::Translate(TEXT("当前试配 · 药性坐标")),TEXT("Live Brew · Elemental Coordinates")),16)];Plot->AddSlot().AutoHeight().Padding(0,8)[SNew(SBox).HeightOverride(290)[BrewGraph.ToSharedRef()]];
 Plot->AddSlot().AutoHeight()[Text(L(ForestLanguage::Translate(TEXT("亮点＝当前药性　淡紫虚线＝调配过程")),TEXT("Bright point = current brew; pale purple dashes = brewing path")),11,Muted)];
 if(Trace.ContainsByPredicate([](const auto& S){return S.bSubBefore||S.bSubAfter;}))Plot->AddSlot().AutoHeight()[Text(L(ForestLanguage::Translate(TEXT("青色虚线＝副锅独立变化；并回后才改变主锅。")),TEXT("Cyan dashes = separate side-cauldron changes; the main cauldron changes only on merging.")),11,Muted)];
 auto CopyPanel=SNew(SBorder).BorderImage(ForestTheme::Fill()).BorderBackgroundColor(ForestWorkbenchStyle::Color(TEXT("221E16AA"))).Padding(15)[Copy];
 if(bCompact){Desk->AddSlot().AutoHeight().Padding(0,16)[CopyPanel];Desk->AddSlot().AutoHeight()[SNew(SBorder).BorderImage(ForestTheme::Fill()).BorderBackgroundColor(ForestWorkbenchStyle::Color(TEXT("172C25FF"))).Padding(14)[Plot]];}
 else Desk->AddSlot().AutoHeight().Padding(0,16)[SNew(SHorizontalBox)
  +SHorizontalBox::Slot().FillWidth(.43f).Padding(0,0,12,0).VAlign(VAlign_Top)[CopyPanel]
  +SHorizontalBox::Slot().FillWidth(.57f)[SNew(SBorder).BorderImage(ForestTheme::Fill()).BorderBackgroundColor(ForestWorkbenchStyle::Color(TEXT("172C25FF"))).Padding(12)[Plot]]];
 // Existing general modifiers remain available, but no longer compete with finite inventory.
 Desk->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0,12,0,0)[Button(bGuideExpanded?L(ForestLanguage::Translate(TEXT("收起调配说明与通用修饰")),TEXT("Hide brewing help and modifiers")):L(ForestLanguage::Translate(TEXT("调配说明与通用修饰")),TEXT("Brewing Help and Modifiers")),FOnClicked::CreateLambda([this](){bGuideExpanded=!bGuideExpanded;Refresh();return FReply::Handled();}),true)];
 if(bGuideExpanded){Desk->AddSlot().AutoHeight().Padding(0,10)[Text(L(ForestLanguage::Translate(TEXT("从背包拿出材料，按从左到右的顺序试配。每项占一槽，日运改变当时锅里的药性。取回、换序和退出不会消耗；确认封瓶才交付。当天全部有效委托完成后才换天。")),TEXT("Take ingredients from your inventory and arrange them from left to right. Each item uses one slot; fortunes change the brew as the sequence runs. Returning, reordering or closing consumes nothing. Confirm sealing to deliver. The day advances only after all active commissions for today are completed.")),14)];auto Courts=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(6,6));for(const auto& C:All)if(C.Key.StartsWith(TEXT("court:")))Courts->AddSlot()[Button(C.Name,FOnClicked::CreateLambda([this,C](){if(Owner.IsValid())Owner->AddChoice(C);return FReply::Handled();}))];Desk->AddSlot().AutoHeight()[Courts];}

 auto Footer=SNew(SHorizontalBox);
 Footer->AddSlot().AutoWidth().Padding(8,0)[Button(L(ForestLanguage::Translate(TEXT("全部取回")),TEXT("Return All")),FOnClicked::CreateLambda([this](){if(Owner.IsValid())Owner->ClearSequence();return FReply::Handled();}))];
 Footer->AddSlot().AutoWidth().Padding(8,0)[Button(A->bConfirming?L(ForestLanguage::Translate(TEXT("确认封瓶")),TEXT("Confirm Sealing")):L(ForestLanguage::Translate(TEXT("封瓶交付")),TEXT("Seal and Deliver")),FOnClicked::CreateLambda([this](){if(Owner.IsValid())Owner->ConfirmBrew();return FReply::Handled();}))];
 auto BagPanel=SNew(SBorder).BorderImage(ForestTheme::Fill()).BorderBackgroundColor(ForestWorkbenchStyle::Color(TEXT("3C4736FF"))).Padding(20)[Bag];
 auto DeskPanel=SNew(SBorder).BorderImage(Art(TEXT("WorkbenchFrame.png"),true)).Padding(34)[Desk];
 if(bCompact){auto Stack=SNew(SVerticalBox);Stack->AddSlot().AutoHeight()[DeskPanel];Stack->AddSlot().AutoHeight().Padding(0,16)[BagPanel];Body->AddSlot().FillHeight(1)[SNew(SScrollBox).Style(&ScrollStyle())+SScrollBox::Slot()[Stack]];}
 else Body->AddSlot().FillHeight(1)[SNew(SHorizontalBox)
  +SHorizontalBox::Slot().FillWidth(.39f).Padding(0,0,18,0)[SNew(SScrollBox).Style(&ScrollStyle())+SScrollBox::Slot()[BagPanel]]
  +SHorizontalBox::Slot().FillWidth(.61f)[SNew(SScrollBox).Style(&ScrollStyle())+SScrollBox::Slot()[DeskPanel]]];

 auto FixedActions=SNew(SHorizontalBox);FixedActions->AddSlot().FillWidth(1).VAlign(VAlign_Center).Padding(8)[SNew(SBox).HeightOverride(38)[SNew(SScrollBox).Style(&ScrollStyle())+SScrollBox::Slot()[Text(A->Status,12,Muted)]]];FixedActions->AddSlot().AutoWidth().VAlign(VAlign_Center)[Footer];
 auto ActionRow=SNew(SHorizontalBox);if(!bCompact)ActionRow->AddSlot().FillWidth(.39f).Padding(0,0,18,0)[SNullWidget::NullWidget];
 ActionRow->AddSlot().FillWidth(bCompact?1.f:.61f)[SNew(SBorder).BorderImage(ForestTheme::Fill()).BorderBackgroundColor(ForestWorkbenchStyle::Color(TEXT("352B1FFF"))).Padding(8,0)[FixedActions]];
 Body->AddSlot().AutoHeight().Padding(0,8,0,0)[SNew(SBox).Tag(TEXT("WorkbenchActions")).HeightOverride(60)[ActionRow]];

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

#include "ForestAlchemy.h"
#include "ForestLanguage.h"
#include "ForestBrewGraph.h"
#include "ForestUITheme.h"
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
namespace WorkbenchUI
{
 FString L(const TCHAR* Z,const TCHAR* E){return ForestLanguage::Pick(Z,E);}
 const FLinearColor Light(.9f,.83f,.65f),Muted(.6f,.63f,.47f);
 TSharedRef<STextBlock> Text(const FString& S,int32 Size=16,FLinearColor Color=Light)
 {return SNew(STextBlock).Text(FText::FromString(S)).Font(ForestTheme::Font(Size)).ColorAndOpacity(Color).AutoWrapText(true);}
 TSharedRef<SWidget> Button(const FString& S,FOnClicked Click)
 {return SNew(SButton).ButtonStyle(&ForestTheme::PrimaryButton()).ContentPadding(FMargin(9,6)).OnClicked(Click)[Text(S,14)];}
 const FSlateBrush* Art(const TCHAR* File,bool Box=false)
 {
  static TMap<FString,TSharedPtr<FSlateDynamicImageBrush>> Cache;
  const FString Key=FString(File)+(Box?TEXT("box"):TEXT("image"));
  if(!Cache.Contains(Key)){
   const FString Path=FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()/TEXT("UI/Textures/Workbench")/File);
   if(!IFileManager::Get().FileExists(*Path)){UE_LOG(LogTemp,Warning,TEXT("Workbench art missing: %s"),*Path);return ForestTheme::Fill();}
   auto B=MakeShared<FSlateDynamicImageBrush>(FName(*Path),FString(File).Contains(TEXT("Tray"))?FVector2D(736,404):FString(File).Contains(TEXT("Cauldron"))?FVector2D(1536,1024):FVector2D(721,433));
   if(Box){B->ImageSize=FString(File).Contains(TEXT("Tray"))?FVector2D(180,100):FVector2D(72.1,43.3);B->DrawAs=ESlateBrushDrawType::Box;B->Margin=FString(File).Contains(TEXT("Tray"))?FMargin(60.f/736,60.f/404):FMargin(250.f/721,150.f/433);}
   Cache.Add(Key,B);
  }return Cache[Key].Get();
 }
 int32 Element(const FForestBrewChoice& C){return C.Card.Element==EAlchemyElement::Fire?0:C.Card.Element==EAlchemyElement::Wind?1:2;}
 TSharedRef<SWidget> Picture(const FForestBrewChoice& C,float CardHeight=190,float IconSize=72)
 {
  if(C.Card.Type==EAlchemyCardType::Pip)return SNew(SBox).WidthOverride(IconSize).HeightOverride(IconSize)[SNew(SImage).Image(ForestTheme::ElementIcon(Element(C)))];
  if(const auto* B=ForestMajorArt::BrushFor(C.Card.CardId))return SNew(SBox).WidthOverride(CardHeight*142.f/512.f).HeightOverride(CardHeight)[SNew(SImage).Image(B)];
  return Text(L(TEXT("仪轨"),TEXT("Ritual")),18);
 }
 FString Vector(const FAlchemyVector& V){return ForestLanguage::IsEnglish()?FString::Printf(TEXT("Fire %d · Wind %d · Water %d"),V.Fire,V.Wind,V.Water):ForestAlchemyGuide::VectorText(V.Fire,V.Wind,V.Water);}
 bool Same(const FAlchemyVector& A,const FAlchemyVector& B){return A.Fire==B.Fire&&A.Wind==B.Wind&&A.Water==B.Water;}
 FString Reaction(const FForestBrewChoice& C,const FAlchemyBrewStep& S)
 {
  if(S.bIgnored)return L(TEXT("这口锅已封蜡，本项没有生效。调整顺序可让它在封蜡前参与反应。"),TEXT("This cauldron is sealed with wax, so this step had no effect. Move it before the seal to let it take effect."));
  FString Out;
  if(C.Card.Type==EAlchemyCardType::Pip)Out=C.Name+L(TEXT("加入"),TEXT(" is added to the "))+(S.bSubBefore?L(TEXT("副锅。"),TEXT("side cauldron.")):L(TEXT("主锅。"),TEXT("main cauldron.")));
  else Out=C.Description;
  if(C.Card.Type==EAlchemyCardType::Prefix || C.Card.Type==EAlchemyCardType::Court)Out+=L(TEXT("\n这是给下一项的修饰，本步不直接代表最终变化。"),TEXT("\nThis modifies the next item; this step alone does not show the final effect."));
  if(C.Card.Type==EAlchemyCardType::Bracket)Out+=L(TEXT("\n已开启独立副锅；主锅暂时保留原药性。"),TEXT("\nA separate side cauldron is open. The main cauldron keeps its current properties."));
  if(S.bSubAfter)Out+=L(TEXT("\n副锅："),TEXT("\nSide cauldron: "))+Vector(S.ActiveBefore)+TEXT(" → ")+Vector(S.ActiveAfter);
  if(S.bMerged)Out+=L(TEXT("\n副锅本步算得："),TEXT("\nSide cauldron result: "))+Vector(S.SubResult)+L(TEXT("，已并回主锅。"),TEXT("; merged into the main cauldron."));
  if(S.bFinalMerge)Out+=L(TEXT("\n排列已结束，尚未满的副锅结果也会并回主锅。"),TEXT("\nAt the end of the sequence, an unfinished side cauldron also merges into the main one."));
  if(Same(S.MainBefore,S.MainAfter) && !S.bSubAfter && C.Card.Type==EAlchemyCardType::Transform)Out+=L(TEXT("\n本步主锅数值没有变化，请结合前置修饰、锁定与当前药性检查。"),TEXT("\nThe main cauldron did not change this step. Check earlier modifiers, locks and current properties."));
  return Out;
 }
}
void UForestBrewWidget::BuildWorkbench()
{
 using namespace WorkbenchUI;
 auto* A=Owner.Get();if(!A)return;
 StaticCastSharedPtr<SForestPaperBorder>(Paper)->SetArtworkVisible(false);Paper->SetPadding(FMargin(0));
 auto* G=A->GetWorld()->GetGameInstance()->GetSubsystem<UAlchemyGameplaySubsystem>();
 FAlchemyCommissionDefinition Comm;const bool Has=A->CurrentCommission(Comm);const int32 SlotCount=Has?Comm.SlotCount:3;
 TArray<FAlchemyCardSequenceItem> Sequence;for(const auto& C:A->Sequence)Sequence.Add(C.Card);
 FAlchemyVector Final;int32 Cost=0;TArray<FAlchemyBrewStep> Trace;if(G)G->TraceAlchemySequence(Sequence,Final,Cost,Trace);
 if(!BrewGraph.IsValid())BrewGraph=SNew(SForestBrewGraph);
 BrewGraph->SetTrace(Trace,Final,A->SelectedSlot);
 auto All=A->Choices();TArray<FForestBrewChoice> Available;
 for(const auto& C:All)if(C.Key.StartsWith(TEXT("court:")) || !A->Sequence.ContainsByPredicate([&](const auto& S){return S.Key==C.Key;}))Available.Add(C);
 Available.Sort([](const auto& L,const auto& R){const int LE=Element(L),RE=Element(R);if(LE!=RE)return LE<RE;if(L.Card.PipValue!=R.Card.PipValue)return L.Card.PipValue<R.Card.PipValue;return L.Key<R.Key;});
 Body->AddSlot().AutoHeight().Padding(0,0,0,12)[Text(FString::Format(*L(TEXT("小屋 · 第 {0} 天 · 夜间调配"),TEXT("Cottage · Day {0} · Evening Brewing")), {A->GetDay()}),23)];
 auto Language=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(8,5));
 Language->AddSlot()[Text(TEXT("界面语言 / Interface Language"),14)];
 Language->AddSlot()[Button(PendingLanguage.Pending==TEXT("zh-Hans")?TEXT("中文 ✓"):TEXT("中文"),FOnClicked::CreateLambda([this](){PendingLanguage.Select(TEXT("zh-Hans"));LanguageError.Reset();Refresh();return FReply::Handled();}))];
 Language->AddSlot()[Button(PendingLanguage.Pending==TEXT("en")?TEXT("English ✓"):TEXT("English"),FOnClicked::CreateLambda([this](){PendingLanguage.Select(TEXT("en"));LanguageError.Reset();Refresh();return FReply::Handled();}))];
 Language->AddSlot()[SNew(SBox).IsEnabled(!PendingLanguage.Pending.IsEmpty())[Button(TEXT("确认切换 / Apply"),FOnClicked::CreateLambda([this](){if(ForestLanguage::Confirm(PendingLanguage.Pending)){PendingLanguage.Cancel();LanguageError.Reset();}else LanguageError=TEXT("语言设置保存失败，原语言不变。 / Could not save the language setting; the current language is unchanged.");Refresh();return FReply::Handled();}))]];
 Language->AddSlot()[Button(TEXT("取消 / Cancel"),FOnClicked::CreateLambda([this](){PendingLanguage.Cancel();LanguageError.Reset();Refresh();return FReply::Handled();}))];
 Body->AddSlot().AutoHeight().Padding(0,0,0,8)[Language];
 Body->AddSlot().AutoHeight().Padding(0,0,0,8)[Text(L(TEXT("当前：中文。英文仅已覆盖合成台基础界面；物品、剧情与AI仍在逐步接入。"),TEXT("Current: English UI preview. This batch covers workbench controls; items, story text and AI are still being localized.")),12,Muted)];
 if(!LanguageError.IsEmpty())Body->AddSlot().AutoHeight()[Text(LanguageError,13)];
 auto Bag=SNew(SVerticalBox);Bag->AddSlot().AutoHeight()[Text(L(TEXT("背包"),TEXT("Inventory")),22)];
 Bag->AddSlot().AutoHeight().Padding(0,7,0,12)[Text(L(TEXT("点击物品拿到工作台；取回后按元素与点数归位。"),TEXT("Click an item to place it on the workbench. Returned items are sorted by element and value.")),13,Muted)];
 const FString Names[]={L(TEXT("火元素"),TEXT("Fire")),L(TEXT("风元素"),TEXT("Wind")),L(TEXT("水元素"),TEXT("Water"))};
 for(int32 E=0;E<3;++E){Bag->AddSlot().AutoHeight().Padding(0,8,0,7)[Text(FString(Names[E])+L(TEXT(" · 从小到大"),TEXT(" · lowest value first")),16)];auto Grid=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(6,6));int32 Count=0;
  for(const auto& C:Available)if(C.Card.Type==EAlchemyCardType::Pip && Element(C)==E){++Count;
   auto Tile=SNew(SVerticalBox);Tile->AddSlot().AutoHeight().HAlign(HAlign_Center)[Picture(C,180,54)];Tile->AddSlot().AutoHeight().Padding(0,7,0,0)[Text(C.Name,12)];
   Grid->AddSlot()[SNew(SBox).WidthOverride(bCompact?100:108).MinDesiredHeight(123)[SNew(SButton).ButtonStyle(&ForestTheme::PrimaryButton()).ToolTipText(FText::FromString(C.Description)).ContentPadding(FMargin(6)).OnClicked_Lambda([this,C](){if(Owner.IsValid())Owner->AddChoice(C);return FReply::Handled();})[Tile]]];
  }
  if(!Count)Grid->AddSlot()[Text(L(TEXT("本组暂无可用物品"),TEXT("No items available in this group")),13,Muted)];
  Bag->AddSlot().AutoHeight()[Grid];
 }
 Bag->AddSlot().AutoHeight().Padding(0,22,0,10)[Text(L(TEXT("今天的日运"),TEXT("Today’s Fortunes")),20)];
 auto Majors=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(20,12));int32 CardCount=0;
 for(const auto& C:Available)if(C.Key.StartsWith(TEXT("major:"))){++CardCount;auto Tile=SNew(SVerticalBox);Tile->AddSlot().AutoHeight().HAlign(HAlign_Center)[Picture(C,260)];Tile->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0,8)[Text(C.Name,15)];
 Majors->AddSlot()[SNew(SButton).ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>(TEXT("NoBorder"))).ContentPadding(FMargin(8)).ToolTipText(FText::FromString(C.Description)).OnClicked_Lambda([this,C](){if(Owner.IsValid())Owner->AddChoice(C);return FReply::Handled();})[Tile]];}
 if(!CardCount)Majors->AddSlot()[Text(L(TEXT("今天没有待放入的日运；可能已放上工作台或已使用。"),TEXT("No unused fortunes remain here today. They may already be on the workbench or have been used.")),13,Muted)];
 Bag->AddSlot().AutoHeight()[Majors];Bag->AddSlot().AutoHeight().Padding(0,12)[Button(L(TEXT("翻书 · 查阅日运用法"),TEXT("Open Spellbook · Fortune Guide")),FOnClicked::CreateLambda([this](){if(Owner.IsValid())Owner->OpenMajorGuide();return FReply::Handled();}))];
 Bag->AddSlot().AutoHeight()[Text(L(TEXT("放上台的物品暂时离开待选区，确认封瓶后才会消耗。"),TEXT("Placed items leave the selection area temporarily. They are consumed only when you confirm sealing.")),13,Muted)];
 auto Desk=SNew(SVerticalBox);Desk->AddSlot().AutoHeight()[Text(L(TEXT("炼药工作台"),TEXT("Alchemy Workbench")),22)];
 auto Customers=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(8,6));for(const auto& C:A->Commissions())Customers->AddSlot()[Button(C.CharacterId==TEXT("blacksmith")?L(TEXT("Natta · 铁匠"),TEXT("Natta · Blacksmith")):C.CharacterId==TEXT("operator")?L(TEXT("Fawnia · 接线员"),TEXT("Fawnia · Messenger")):L(TEXT("Morganna · 小说家"),TEXT("Morganna · Novelist")),FOnClicked::CreateLambda([this,C](){if(Owner.IsValid())Owner->ChooseCommission(C.OrderIndex);return FReply::Handled();}))];
 Desk->AddSlot().AutoHeight().Padding(0,10)[Customers];
 Desk->AddSlot().AutoHeight().Padding(0,0,0,12)[SNew(SBorder).BorderImage(ForestTheme::Fill()).BorderBackgroundColor(ForestTheme::HeaderPaper).Padding(12)
  [SNew(STextBlock).Text(FText::FromString(Has?Comm.Wish+L(TEXT("\n委托标准交付后揭示，请根据对话与图鉴判断。"),TEXT("\nThe target is revealed after delivery. Use conversation clues and the field guide.")):L(TEXT("请先与同伴交谈并承担委托，再选择要调配的对象。"),TEXT("Talk with someone and take on a commission before choosing whom to brew for.")))).Font(ForestTheme::Font(15)).ColorAndOpacity(ForestTheme::Ink).AutoWrapText(true)]];
 Desk->AddSlot().AutoHeight().Padding(0,0,0,8)[Text(FString::Format(*L(TEXT("调配顺序 · 从左向右生效      {0} / {1} 项"),TEXT("Brewing order · left to right      {0} / {1} items")), {Sequence.Num(),SlotCount}),15)];
 auto Slots=SNew(SHorizontalBox);
 for(int32 I=0;I<SlotCount;++I){const bool Occupied=A->Sequence.IsValidIndex(I);auto Tile=SNew(SVerticalBox);
  Tile->AddSlot().AutoHeight()[Text(FString::FromInt(I+1),11,Muted)];
  if(Occupied){const auto C=A->Sequence[I];Tile->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0,4)[Picture(C,180,76)];Tile->AddSlot().AutoHeight().Padding(0,8)[Text(C.Name,13)];
   auto Tools=SNew(SHorizontalBox);Tools->AddSlot().AutoWidth()[Button(L(TEXT("取回"),TEXT("Return")),FOnClicked::CreateLambda([this,I](){if(Owner.IsValid()){Owner->SelectedSlot=I;Owner->RemoveSlot();}return FReply::Handled();}))];
   if(I>0)Tools->AddSlot().AutoWidth().Padding(3,0)[Button(TEXT("←"),FOnClicked::CreateLambda([this,I](){if(Owner.IsValid()){Owner->SelectedSlot=I;Owner->MoveSlot(-1);}return FReply::Handled();}))];
   if(I+1<Sequence.Num())Tools->AddSlot().AutoWidth()[Button(TEXT("→"),FOnClicked::CreateLambda([this,I](){if(Owner.IsValid()){Owner->SelectedSlot=I;Owner->MoveSlot(1);}return FReply::Handled();}))];
   Tile->AddSlot().AutoHeight()[Tools];
  }else Tile->AddSlot().FillHeight(1).VAlign(VAlign_Center)[Text(L(TEXT("待放入"),TEXT("Empty slot")),14,Muted)];
  Slots->AddSlot().AutoWidth().Padding(0,0,8,0)[SNew(SBox).WidthOverride(128).MinDesiredHeight(270)
   [SNew(SBorder).BorderImage(ForestTheme::Fill()).BorderBackgroundColor(I==A->SelectedSlot?FLinearColor(.34f,.29f,.17f,.9f):FLinearColor(.09f,.09f,.06f,.5f)).Padding(8)
    [SNew(SButton).ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>(TEXT("NoBorder"))).ContentPadding(FMargin(0)).OnClicked_Lambda([this,I](){if(Owner.IsValid()){Owner->SelectedSlot=I;Refresh();}return FReply::Handled();})[Tile]]]];
 }
 Desk->AddSlot().AutoHeight()[SNew(SBorder).BorderImage(Art(TEXT("IngredientTray.png"),true)).Padding(16)[SNew(SBox).HeightOverride(300)[SNew(SScrollBox).Orientation(Orient_Horizontal)+SScrollBox::Slot()[Slots]]]];
 auto Copy=SNew(SVerticalBox);
 Copy->AddSlot().AutoHeight().HAlign(HAlign_Right)[SNew(SBox).WidthOverride(96).HeightOverride(64)[SNew(SImage).Image(Art(TEXT("Cauldron.png")))]];
 if(A->Sequence.IsValidIndex(A->SelectedSlot) && Trace.IsValidIndex(A->SelectedSlot)){const auto& S=Trace[A->SelectedSlot];Copy->AddSlot().AutoHeight()[Text(A->Sequence[A->SelectedSlot].Name,16)];
 Copy->AddSlot().AutoHeight().Padding(0,8)[Text(Reaction(A->Sequence[A->SelectedSlot],S),14)];
 Copy->AddSlot().AutoHeight()[Text(L(TEXT("主锅操作前："),TEXT("Main cauldron before: "))+Vector(S.MainBefore)+L(TEXT("\n主锅操作后："),TEXT("\nMain cauldron after: "))+Vector(S.MainAfter),13)];
 }else Copy->AddSlot().AutoHeight()[Text(L(TEXT("点击工作台上的任一项，查看它如何改变药性。"),TEXT("Select a workbench item to see how it changes the brew.")),15)];
 Copy->AddSlot().AutoHeight().Padding(0,18,0,8)[Text(L(TEXT("整锅当前药性"),TEXT("Current Brew Properties")),16)];Copy->AddSlot().AutoHeight()[Text(Vector(Final),20)];
 const int64 Total=FMath::Abs(int64(Final.Fire))+FMath::Abs(int64(Final.Wind))+FMath::Abs(int64(Final.Water));
 Copy->AddSlot().AutoHeight().Padding(0,8)[Text(FString::Format(*L(TEXT("药性总量 {0} / 24{1}"),TEXT("Total strength {0} / 24{1}")), {Total,Total>24?L(TEXT(" · 已超过上限"),TEXT(" · over the limit")):TEXT("")}),13)];
 // Preserve the existing rules budget without per-item cost clutter or changing balance.
 Copy->AddSlot().AutoHeight()[Text(FString::Format(*L(TEXT("本份仪轨开销 {0} / 5；不是客人的标准或评分。"),TEXT("Ritual cost {0} / 5; this is not the customer’s target or score.")), {Cost}),12,Muted)];
 auto Plot=SNew(SVerticalBox);Plot->AddSlot().AutoHeight()[Text(L(TEXT("当前试配 · 药性坐标"),TEXT("Live Brew · Elemental Coordinates")),16)];Plot->AddSlot().AutoHeight().Padding(0,8)[SNew(SBox).HeightOverride(290)[BrewGraph.ToSharedRef()]];
 Plot->AddSlot().AutoHeight()[Text(L(TEXT("亮点＝当前药性　淡紫虚线＝调配过程"),TEXT("Bright point = current brew; pale purple dashes = brewing path")),11,Muted)];
 if(Trace.ContainsByPredicate([](const auto& S){return S.bSubBefore||S.bSubAfter;}))Plot->AddSlot().AutoHeight()[Text(L(TEXT("青色虚线＝副锅独立变化；并回后才改变主锅。"),TEXT("Cyan dashes = separate side-cauldron changes; the main cauldron changes only on merging.")),11,Muted)];
 if(bCompact){Desk->AddSlot().AutoHeight().Padding(0,16)[Copy];Desk->AddSlot().AutoHeight()[SNew(SBorder).BorderImage(ForestTheme::Fill()).BorderBackgroundColor(FLinearColor(.025f,.07f,.045f)).Padding(14)[Plot]];}
 else Desk->AddSlot().AutoHeight().Padding(0,16)[SNew(SHorizontalBox)
  +SHorizontalBox::Slot().FillWidth(.43f).Padding(0,0,12,0).VAlign(VAlign_Top)[Copy]
  +SHorizontalBox::Slot().FillWidth(.57f)[SNew(SBorder).BorderImage(ForestTheme::Fill()).BorderBackgroundColor(FLinearColor(.025f,.07f,.045f)).Padding(12)[Plot]]];
 // Existing general modifiers remain available, but no longer compete with finite inventory.
 Desk->AddSlot().AutoHeight()[Button(bGuideExpanded?L(TEXT("收起调配说明与通用修饰"),TEXT("Hide brewing help and modifiers")):L(TEXT("调配说明与通用修饰"),TEXT("Brewing Help and Modifiers")),FOnClicked::CreateLambda([this](){bGuideExpanded=!bGuideExpanded;Refresh();return FReply::Handled();}))];
 if(bGuideExpanded){Desk->AddSlot().AutoHeight().Padding(0,10)[Text(L(TEXT("从背包拿出材料，按从左到右的顺序试配。每项占一槽，日运改变当时锅里的药性。取回、换序和退出不会消耗；确认封瓶才交付。当天全部有效委托完成后才换天。"),TEXT("Take ingredients from your inventory and arrange them from left to right. Each item uses one slot; fortunes change the brew as the sequence runs. Returning, reordering or closing consumes nothing. Confirm sealing to deliver. The day advances only after all active commissions for today are completed.")),14)];auto Courts=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(6,6));for(const auto& C:All)if(C.Key.StartsWith(TEXT("court:")))Courts->AddSlot()[Button(C.Name,FOnClicked::CreateLambda([this,C](){if(Owner.IsValid())Owner->AddChoice(C);return FReply::Handled();}))];Desk->AddSlot().AutoHeight()[Courts];}
 auto BagPanel=SNew(SBorder).BorderImage(ForestTheme::Fill()).BorderBackgroundColor(FLinearColor(.065f,.09f,.055f)).Padding(18)[Bag];
 auto DeskPanel=SNew(SBorder).BorderImage(Art(TEXT("WorkbenchFrame.png"),true)).Padding(24)[Desk];
 if(bCompact){auto Stack=SNew(SVerticalBox);Stack->AddSlot().AutoHeight()[DeskPanel];Stack->AddSlot().AutoHeight().Padding(0,16)[BagPanel];Body->AddSlot().FillHeight(1)[SNew(SScrollBox)+SScrollBox::Slot()[Stack]];}
 else Body->AddSlot().FillHeight(1)[SNew(SHorizontalBox)
  +SHorizontalBox::Slot().FillWidth(.39f).Padding(0,0,18,0)[SNew(SScrollBox)+SScrollBox::Slot()[BagPanel]]
  +SHorizontalBox::Slot().FillWidth(.61f)[SNew(SScrollBox)+SScrollBox::Slot()[DeskPanel]]];
 Body->AddSlot().AutoHeight().Padding(0,9)[Text(A->Status,13)];
 auto Footer=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(10,7));
 Footer->AddSlot()[Button(L(TEXT("收起 · 归还未封瓶物品"),TEXT("Close · Return Unsealed Items")),FOnClicked::CreateLambda([this](){if(Owner.IsValid())Owner->CloseWorkbench();return FReply::Handled();}))];
 Footer->AddSlot()[Button(L(TEXT("全部取回"),TEXT("Return All")),FOnClicked::CreateLambda([this](){if(Owner.IsValid())Owner->ClearSequence();return FReply::Handled();}))];
 Footer->AddSlot()[Button(A->bConfirming?L(TEXT("确认封瓶"),TEXT("Confirm Sealing")):L(TEXT("封瓶交付"),TEXT("Seal and Deliver")),FOnClicked::CreateLambda([this](){if(Owner.IsValid())Owner->ConfirmBrew();return FReply::Handled();}))];Body->AddSlot().AutoHeight()[Footer];
}

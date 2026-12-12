#include "ForestAlchemy.h"
#include "ForestEndingArchive.h"
#include "ForestFrontEnd.h"
#include "Engine/GameInstance.h"
#include "ForestLanguage.h"
#include "ForestEnding.h"
#include "ForestReadingPages.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "Fonts/FontMeasure.h"
#include "ForestNPCPortraits.h"
#include "AlchemyDialogueKnowledge.h"
#include "AlchemyGameplaySubsystem.h"
#include "Widgets/Images/SImage.h"
#include "ForestUITheme.h"
#include "ForestAlchemyGuide.h"
#include "ForestMajorArt.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SButton.h"
#include "InputCoreTypes.h"
namespace BrewUI
{
 TSharedRef<STextBlock> Text(const FString& Value,int32 Size=12){return SNew(STextBlock).Text(FText::FromString(ForestLanguage::Display(Value))).Font(ForestTheme::Font(FMath::Max(16,Size+4))).ColorAndOpacity(ForestTheme::Ink).AutoWrapText(true);}
 TSharedRef<SWidget> Button(const FString& Label,FOnClicked Click,bool Primary=false){return SNew(SButton).ButtonStyle(Primary?&ForestTheme::PrimaryButton():&ForestTheme::SecondaryButton()).ContentPadding(FMargin(12,10)).OnClicked(Click)[SNew(STextBlock).Text(FText::FromString(ForestLanguage::Display(Label))).Font(ForestTheme::Font(16)).ColorAndOpacity(Primary?ForestTheme::OnMoss:ForestTheme::Ink).AutoWrapText(true)];}
 FString Difference(int32 Target,int32 Actual)
 {
  if(Target==Actual)return ForestLanguage::Pick(ForestLanguage::Translate(TEXT("正好")),TEXT("Exact match"));
  if(Actual>Target)return FString::Format(*ForestLanguage::Pick(ForestLanguage::Translate(TEXT("多 {0} 点")),TEXT("{0} points too much")),{Actual-Target});
  return FString::Format(*ForestLanguage::Pick(ForestLanguage::Translate(TEXT("少 {0} 点")),TEXT("{0} points too little")),{Target-Actual});
 }
}
TSharedRef<SWidget> UForestArcanaNotice::RebuildWidget()
{
 return SNew(SOverlay)+SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(FMargin(24,0,24,190))
  [SNew(SBox).MaxDesiredWidth(660)[SNew(SForestPaperBorder).Padding(FMargin(28,18))[SAssignNew(Text,STextBlock).Font(ForestTheme::Font(13)).ColorAndOpacity(ForestTheme::Ink).AutoWrapText(true)]]];
}
TSharedRef<SWidget> UForestBrewWidget::RebuildWidget()
{
 SetIsFocusable(true);return SNew(SOverlay)+SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
  [SAssignNew(Frame,SBox).WidthOverride(1180).HeightOverride(740)
   [SAssignNew(Paper,SForestPaperBorder).Padding(FMargin(32,40,32,44))[SAssignNew(Body,SVerticalBox)]]];
}
void UForestBrewWidget::NativeTick(const FGeometry& Geometry,float DeltaTime)
{
 Super::NativeTick(Geometry,DeltaTime);
 if(!Frame.IsValid())return;
 // Geometry is already in Slate units after DPI: never mix it with physical display pixels.
 const FVector2D Available=Geometry.GetLocalSize();if(Available.X<=0 || Available.Y<=0)return;
 const bool Brewing=Owner.IsValid() && !Owner->PendingResult() && !Owner->IsCampaignCompleted();
 const float Width=FMath::Max(1.f,FMath::Min(Brewing?1600.f:1180.f,static_cast<float>(Available.X)-32.f));
 const float Height=FMath::Max(1.f,FMath::Min(Brewing?1200.f:740.f,static_cast<float>(Available.Y)-32.f));
 Frame->SetWidthOverride(Width);Frame->SetHeightOverride(Height);
 const bool Compact=Width<(Brewing?1080.f:900.f);
 Paper->SetPadding(Brewing?FMargin(0):Compact?FMargin(18,32,18,36):FMargin(32,40,32,44));
 const float ReadWidth=FMath::Max(80.f,FMath::Min(820.f,Width-(Compact?36.f:64.f)-32.f));
 const float PortraitHeight=EndingPageIndex>0?(Compact?128.f:174.f):0.f;
 const float ReadHeight=FMath::Max(64.f,Height-(Compact?68.f:84.f)-80.f-PortraitHeight-144.f);
 const bool ReadingResize=FMath::Abs(ReadWidth-EndingReadWidth)>8.f || FMath::Abs(ReadHeight-EndingReadHeight)>8.f;
 EndingReadWidth=ReadWidth;EndingReadHeight=ReadHeight;
 if(bCompact!=Compact || ((Owner.IsValid()&&Owner->IsCampaignCompleted())&&ReadingResize)){bCompact=Compact;Refresh();}
}

void UForestBrewWidget::Refresh()
{
 if(!Body.IsValid() || !Owner.IsValid())return;
 StaticCastSharedPtr<SForestPaperBorder>(Paper)->SetArtworkVisible(Owner->PendingResult() || Owner->IsCampaignCompleted());
 Paper->SetBorderImage(Owner->PendingResult() || Owner->IsCampaignCompleted()?ForestTheme::PaperSheet():FCoreStyle::Get().GetBrush(TEXT("NoBrush")));
 Body->ClearChildren();auto* A=Owner.Get();int32 Cost=0;for(const auto& C:A->Sequence)Cost+=C.Card.Cost;
 if(const auto* R=A->PendingResult())
 {
  if(SettlementReceiptId!=R->ReceiptId){SettlementReceiptId=R->ReceiptId;SettlementPageIndex=0;bShowSettlementDetails=false;}
  const auto Records=A->GetBrewRecords();int32 Sealed=0;
  for(const auto& Item:Records)if(Item.Day==R->Day && Item.Result.bValid)++Sealed;
  if(!A->IsDayResolved(R->Day))
  {
   Body->AddSlot().AutoHeight()[BrewUI::Text(FString::Format(ForestLanguage::Translate(TEXT("第 {0} 天 · 已封存 {1} / {2} 份委托")),{R->Day,Sealed,A->RequiredCommissions(R->Day).Num()}),23)];
   Body->AddSlot().AutoHeight().Padding(0,20,0,12)[BrewUI::Text(R->Customer+ForestLanguage::Pick(ForestLanguage::Translate(TEXT("的药剂已经封瓶交付。")),TEXT("’s brew has been sealed and delivered.")),17)];
   Body->AddSlot().AutoHeight().Padding(0,0,0,20)[BrewUI::Text(FString::Format(ForestLanguage::Translate(TEXT("今晚还需封存 {0} 份委托。当天有效委托全部封存后，破晓时会一起揭示结果，可以逐页查看。")),{A->RequiredCommissions(R->Day).Num()-Sealed}),16)];
   Body->AddSlot().AutoHeight()[BrewUI::Text(A->bNarrativePending?ForestLanguage::Pick(ForestLanguage::Translate(TEXT("正在封存这份委托的推演……")),TEXT("Recording this commission’s consequences…")):A->Status,12)];
   Body->AddSlot().AutoHeight().Padding(0,16)[SNew(SBox).HAlign(HAlign_Right).IsEnabled(!A->bNarrativePending)
    [BrewUI::Button(ForestLanguage::Pick(ForestLanguage::Translate(TEXT("继续今日委托")),TEXT("Continue today’s commissions")),FOnClicked::CreateLambda([this](){if(Owner.IsValid())Owner->FinishResult();return FReply::Handled();}),true)]];
   return;
  }
  if(A->bNarrativePending)
  {
   Body->AddSlot().AutoHeight()[BrewUI::Text(ForestLanguage::Pick(ForestLanguage::Translate(TEXT("今日委托已封存")),TEXT("Today’s commissions are sealed")),23)];
   Body->AddSlot().AutoHeight().Padding(0,20)[BrewUI::Text(ForestLanguage::Pick(ForestLanguage::Translate(TEXT("破晓的结算正在整理，请稍候。")),TEXT("Preparing the dawn results. Please wait.")),16)];
   return;
  }
  TArray<const FForestBrewRecord*> Pages;
  for(int32 Offset=0;Offset<=6;Offset+=3)if(const auto* Item=Records.FindByPredicate([R,Offset](const auto& Record){return Record.Day==R->Day && Record.CommissionId==R->Day+Offset && Record.Result.bValid;}))Pages.Add(Item);
  if(Pages.Num()!=A->RequiredCommissions(R->Day).Num() || Pages.IsEmpty())
  {
   Body->AddSlot().AutoHeight()[BrewUI::Text(ForestLanguage::Pick(ForestLanguage::Translate(TEXT("今日结算记录不完整，请重新打开工作台。")),TEXT("Today’s results are incomplete. Reopen the workbench.")),18)];
   return;
  }
  SettlementPageIndex=FMath::Clamp(SettlementPageIndex,0,Pages.Num()-1);
  const auto* Shown=Pages[SettlementPageIndex];
  const auto& E=Shown->Result;
  Body->AddSlot().AutoHeight()[BrewUI::Text((R->Day==3||A->AllLinesDisconnectedAfter(R->Day))?ForestLanguage::Pick(ForestLanguage::Translate(TEXT("旅程结束 · 今日委托结算")),TEXT("Journey’s end · Today’s results")):FString::Format(ForestLanguage::Translate(TEXT("次日破晓 · 第 {0} 天的委托结算")),{R->Day}),23)];
  Body->AddSlot().AutoHeight().Padding(0,8,0,20)[BrewUI::Text(FString::Format(ForestLanguage::Translate(TEXT("第 {0} / {1} 页 · {2} · 结果与推演")),{SettlementPageIndex+1,Pages.Num(),*Shown->Customer}),13)];
  auto Scores=SNew(SVerticalBox);
  Scores->AddSlot().AutoHeight()[BrewUI::Text(ForestLanguage::Pick(ForestLanguage::Translate(TEXT("本次合成")),TEXT("This brew")),18)];
  Scores->AddSlot().AutoHeight().Padding(0,8,0,18)[BrewUI::Text(E.Verdict,17)];
  Scores->AddSlot().AutoHeight()[BrewUI::Text(ForestLanguage::Pick(ForestLanguage::Translate(TEXT("需要的效果 / 做出的效果")),TEXT("Required effect / Brewed effect")),18)];
  Scores->AddSlot().AutoHeight().Padding(0,5,0,14)[BrewUI::Text(ForestLanguage::Pick(ForestLanguage::Translate(TEXT("这里的数字是元素作用的强度；几件物品可以合出同一个强度。")),TEXT("These numbers show elemental effect strength. Several different items can combine to reach the same strength.")),12)];
  auto AddElement=[&Scores](const FString& Name,int32 Target,int32 Actual)
  {
   auto Row=SNew(SVerticalBox);
   Row->AddSlot().AutoHeight()[BrewUI::Text(Name,16)];
   Row->AddSlot().AutoHeight().Padding(0,5)[BrewUI::Text(FString::Format(*ForestLanguage::Pick(ForestLanguage::Translate(TEXT("需要 {0}｜做出 {1}｜{2}")),TEXT("Required {0} | Brewed {1} | {2}")),{Target,Actual,BrewUI::Difference(Target,Actual)}),13)];
   Scores->AddSlot().AutoHeight().Padding(0,0,0,10)[SNew(SBorder).BorderImage(ForestTheme::Fill()).BorderBackgroundColor(ForestTheme::InsetPaper).Padding(12)[Row]];
  };
  AddElement(ForestLanguage::Pick(ForestLanguage::Translate(TEXT("火")),TEXT("Fire")),E.Target.Fire,E.Actual.Fire);
  AddElement(ForestLanguage::Pick(ForestLanguage::Translate(TEXT("风")),TEXT("Wind")),E.Target.Wind,E.Actual.Wind);
  AddElement(ForestLanguage::Pick(ForestLanguage::Translate(TEXT("水")),TEXT("Water")),E.Target.Water,E.Actual.Water);
  FString Need;
  FAlchemyCommissionDefinition ResolvedCommission;
  if(auto* GI=GetWorld()->GetGameInstance())if(auto* Gameplay=GI->GetSubsystem<UAlchemyGameplaySubsystem>();Gameplay && Gameplay->GetCommission(Shown->CommissionId,ResolvedCommission))
  {
   const bool SameTarget=E.Target.Fire==ResolvedCommission.Target.Fire && E.Target.Wind==ResolvedCommission.Target.Wind && E.Target.Water==ResolvedCommission.Target.Water;
   if(SameTarget)Need=AlchemyDialogueKnowledge::Reveal(ResolvedCommission);
  }
  Scores->AddSlot().AutoHeight().Padding(0,16,0,8)[BrewUI::Text(ForestLanguage::Pick(ForestLanguage::Translate(TEXT("这份委托为什么需要这些效果")),TEXT("Why this commission needs these effects")),18)];
  Scores->AddSlot().AutoHeight().Padding(0,0,0,16)[BrewUI::Text(Need.IsEmpty()?ForestLanguage::Pick(ForestLanguage::Translate(TEXT("这份委托的完整解释暂时无法读取；上方数值仍是封瓶时保存的结果。")),TEXT("The full explanation is unavailable. The values above are the results saved when you sealed the brew.")) : Need,14)];
  Scores->AddSlot().AutoHeight().Padding(0,12,0,8)[BrewUI::Button(bShowSettlementDetails?ForestLanguage::Pick(ForestLanguage::Translate(TEXT("收起判定详情")),TEXT("Hide evaluation details")):ForestLanguage::Pick(ForestLanguage::Translate(TEXT("查看判定详情")),TEXT("Show evaluation details")),FOnClicked::CreateLambda([this](){bShowSettlementDetails=!bShowSettlementDetails;Refresh();return FReply::Handled();}))];
  if(bShowSettlementDetails)Scores->AddSlot().AutoHeight().Padding(0,0,0,12)
   [BrewUI::Text(FString::Format(ForestLanguage::Translate(TEXT("判定依据：{0}\n\n元素作用总量 {1} / 24\n灵验度 {2} · 非目标方向偏离 {3}\n方向吻合 {4}% · 剂量比 {5}%")),{*E.Reason,FString::Printf(TEXT("%.0f"),E.SumAbsolute),FString::Printf(TEXT("%.2f"),E.Projection),FString::Printf(TEXT("%.2f"),E.PerpendicularCost),FString::Printf(TEXT("%.1f"),E.Cosine*100),FString::Printf(TEXT("%.0f"),E.DoseRatio*100)}),12)];
  auto Story=SNew(SVerticalBox);
  A->EnsureEnglishHistory(Shown->ReceiptId);
  Story->AddSlot().AutoHeight()[BrewUI::Text(ForestLanguage::Pick(ForestLanguage::Translate(TEXT("推演 · 本份委托的使用结果")),TEXT("Story · What happened when the brew was used")),18)];
  Story->AddSlot().AutoHeight().Padding(0,12)[BrewUI::Text(Shown->bNarrativeFallback?ForestLanguage::Pick(ForestLanguage::Translate(TEXT("推演暂不可用 · 以下为本地结算记录")),TEXT("Story unavailable · Local result record")):ForestLanguage::Pick(ForestLanguage::Translate(TEXT("本次成品的推演记录")),TEXT("The story of this brew")),10)];
  const bool OldStoryNeedsEnglish=ForestLanguage::IsEnglish() && Shown->EnglishNarrative.IsEmpty() && !Shown->Narrative.IsEmpty();
  const FString ShownStory=OldStoryNeedsEnglish?(A->IsHistoryTranslationPending(Shown->ReceiptId)?TEXT("Translating this saved story into English…"):TEXT("The English translation of this saved story is unavailable. You can retry or switch to Chinese to read the original.")):Shown->NarrativeFor(ForestLanguage::IsEnglish());
  Story->AddSlot().AutoHeight().Padding(0,10)[BrewUI::Text(ShownStory.IsEmpty()?ForestLanguage::Pick(TEXT("这份委托的推演文本未保存。结算数值仍可在左侧查看。"),TEXT("No story was saved for this commission. Its numerical results remain on the left.")):ShownStory,16)];
  if(OldStoryNeedsEnglish && !A->IsHistoryTranslationPending(Shown->ReceiptId))Story->AddSlot().AutoHeight().Padding(0,10)[BrewUI::Button(TEXT("Retry English translation"),FOnClicked::CreateLambda([this,Id=Shown->ReceiptId](){if(Owner.IsValid())Owner->RetryEnglishHistory(Id);return FReply::Handled();}))];
  if(Shown->WorldOutcome.Revision){Story->AddSlot().AutoHeight().Padding(0,22,0,8)[BrewUI::Text(Shown->WorldOutcome.bDisconnected?ForestLanguage::Pick(ForestLanguage::Translate(TEXT("对方不再委托你")),TEXT("They will no longer commission you")):ForestLanguage::Pick(ForestLanguage::Translate(TEXT("世界变化")),TEXT("World changes")),18)];Story->AddSlot().AutoHeight()[BrewUI::Text(ForestOutcome::Summary(Shown->WorldOutcome,R->Day==3||A->AllLinesDisconnectedAfter(R->Day),Shown->NoticeFor(ForestLanguage::IsEnglish())),14)];}
  if(bCompact)Body->AddSlot().FillHeight(1)[SNew(SScrollBox).ScrollBarAlwaysVisible(true)
   +SScrollBox::Slot()[Scores]+SScrollBox::Slot().Padding(0,22,0,0)[Story]];
  else Body->AddSlot().FillHeight(1)[SNew(SHorizontalBox)
   +SHorizontalBox::Slot().FillWidth(.48f).Padding(0,0,24,0)[SNew(SScrollBox)+SScrollBox::Slot()[Scores]]
   +SHorizontalBox::Slot().FillWidth(.52f)[SNew(SScrollBox)+SScrollBox::Slot()[Story]]];
  Body->AddSlot().AutoHeight().Padding(0,14)[BrewUI::Text(A->Status,10)];
  auto SettlementNavigation=SNew(SHorizontalBox);
  if(SettlementPageIndex>0)SettlementNavigation->AddSlot().AutoWidth().Padding(0,0,12,0)
   [BrewUI::Button(ForestLanguage::Pick(ForestLanguage::Translate(TEXT("上一份")),TEXT("Previous commission")),FOnClicked::CreateLambda([this](){--SettlementPageIndex;bShowSettlementDetails=false;Refresh();return FReply::Handled();}))];
  SettlementNavigation->AddSlot().FillWidth(1)[SNew(SBox)];
  SettlementNavigation->AddSlot().AutoWidth()
   [BrewUI::Button(SettlementPageIndex<Pages.Num()-1?ForestLanguage::Pick(ForestLanguage::Translate(TEXT("下一份")),TEXT("Next commission")):(R->Day==3||A->AllLinesDisconnectedAfter(R->Day))?ForestLanguage::Pick(ForestLanguage::Translate(TEXT("已看完 · 查看结局")),TEXT("Continue to the ending")):ForestLanguage::Pick(ForestLanguage::Translate(TEXT("已看完 · 开始下一天")),TEXT("Begin the next day")),FOnClicked::CreateLambda([this,PageCount=Pages.Num()](){if(SettlementPageIndex+1<PageCount){++SettlementPageIndex;bShowSettlementDetails=false;Refresh();}else if(Owner.IsValid())Owner->FinishResult();return FReply::Handled();}),true)];
  Body->AddSlot().AutoHeight()[SettlementNavigation];
  return;
 }
 if(bEndingPreview || A->IsCampaignCompleted())
 {
  const auto Records=bEndingPreview?PreviewRecords:A->GetBrewRecords();
  const auto Ending=ForestEnding::Calculate(Records,bEndingPreview?3:A->GetDay());
  if(!bEndingPreview){auto* Archive=GetWorld()->GetGameInstance()->GetSubsystem<UForestEndingArchive>();
   Body->AddSlot().AutoHeight().Padding(0,6)[BrewUI::Text(Archive->Status,13)];
   auto Links=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(8,8));
   Links->AddSlot()[BrewUI::Button(ForestLanguage::Pick(TEXT("保存结局快照"),TEXT("Save ending snapshot")),FOnClicked::CreateLambda([this](){if(Owner.IsValid()){auto* Archive=GetWorld()->GetGameInstance()->GetSubsystem<UForestEndingArchive>();if(!Archive->Capture(Owner.Get(),true)&&Archive->Status.IsEmpty())Archive->Status=(ForestLanguage::Pick(TEXT("完整结束本局并生成四篇后日谈后，才能保存结局快照。"),TEXT("Conclude the run and finish all four epilogues before saving an ending snapshot.")));Owner->RefreshUI();}return FReply::Handled();}))];
   Links->AddSlot()[BrewUI::Button(ForestLanguage::Pick(TEXT("返回主菜单"),TEXT("Main menu")),FOnClicked::CreateLambda([this](){UForestFrontEnd::Open(this);return FReply::Handled();}))];Body->AddSlot().AutoHeight()[Links];}
  EndingPageIndex=FMath::Clamp(EndingPageIndex,0,3);
  Body->AddSlot().AutoHeight()[BrewUI::Text(Ending.Early?FString::Format(ForestLanguage::Translate(TEXT("旅程止于第 {0} 天")),{Ending.LastDay}):ForestLanguage::Pick(ForestLanguage::Translate(TEXT("三日旅程 · 尾声")),TEXT("Three days · Epilogue")),23)];
  Body->AddSlot().AutoHeight().Padding(0,8,0,12)[BrewUI::Text(FString::Printf(TEXT("%d / 4 · %s"),EndingPageIndex+1,bEndingPreview?(EndingPageIndex<3?*Ending.People[EndingPageIndex].Name:ForestLanguage::Translate(TEXT("森林与你"))):(EndingPageIndex==0?ForestLanguage::Translate(TEXT("森林与你")):*Ending.People[EndingPageIndex-1].Name)),13)];
  TArray<FString> ReadingPages;
  if(EndingTextChapter!=EndingPageIndex){EndingTextChapter=EndingPageIndex;EndingTextPage=0;}
  auto Content=SNew(SVerticalBox);
  if(bEndingHistory)
  {
   Content->AddSlot().AutoHeight()[BrewUI::Text(ForestLanguage::Pick(ForestLanguage::Translate(TEXT("旅程回顾 · 已发生的委托")),TEXT("Journey record · Completed commissions")),18)];
   for(const auto& R:Records)if(R.Day<=Ending.LastDay && R.Result.bValid)
   {
    Content->AddSlot().AutoHeight().Padding(0,16,0,6)[BrewUI::Text(FString::Format(ForestLanguage::Translate(TEXT("第 {0} 天 · {1} · {2}")),{R.Day,*R.Customer,*R.Result.Verdict}),16)];
    Content->AddSlot().AutoHeight()[BrewUI::Text(FString::Format(ForestLanguage::Translate(TEXT("需要：火{0} / 风{1} / 水{2}\n成品：火{3} / 风{4} / 水{5}")),{R.Result.Target.Fire,R.Result.Target.Wind,R.Result.Target.Water,R.Result.Actual.Fire,R.Result.Actual.Wind,R.Result.Actual.Water}),13)];
    A->EnsureEnglishHistory(R.ReceiptId);
    Content->AddSlot().AutoHeight().Padding(0,8)[BrewUI::Text(R.NarrativeFor(ForestLanguage::IsEnglish()),15)];
   }
  }
  else if(!bEndingPreview)
  {
   if(EndingPageIndex>0){const auto& P=Ending.People[EndingPageIndex-1];Content->AddSlot().AutoHeight().Padding(0,0,0,16)[SNew(SHorizontalBox)
    +SHorizontalBox::Slot().AutoWidth().Padding(0,0,24,0)[SNew(SBox).WidthOverride(bCompact?100:140).HeightOverride(bCompact?112:158)[SNew(SImage).Image(ForestNPCPortraits::BrushFor(P.Persona))]]
    +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[BrewUI::Text(P.Name+TEXT(" · ")+P.Role,22)]];}
   const FString Prose=A->EpilogueText(EndingPageIndex);
   if(!Prose.IsEmpty()){
    const auto Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();const auto Font=ForestTheme::Font(24);
    const float LineHeight=FMath::Max(30.f,Measure->Measure(TEXT("国"),Font).Y*1.45f);
    std::u16string Source;for(TCHAR C:Prose)Source.push_back(static_cast<char16_t>(C));
    const auto Pages=ForestReadingPages::Split(Source,EndingReadWidth,FMath::Max(1,FMath::FloorToInt(EndingReadHeight/LineHeight)),[&](char16_t C){TCHAR Glyph[2]={static_cast<TCHAR>(C),0};return Measure->Measure(Glyph,Font).X;});
    for(const auto& Page:Pages){FString Part;for(char16_t C:Page)Part.AppendChar(static_cast<TCHAR>(C));ReadingPages.Add(Part);}
    EndingTextPage=FMath::Clamp(EndingTextPage,0,ReadingPages.Num()-1);
    Content->AddSlot().AutoHeight().HAlign(HAlign_Center)[SNew(SBox).WidthOverride(EndingReadWidth)
     [SNew(STextBlock).Text(FText::FromString(ForestLanguage::Display(ReadingPages[EndingTextPage]))).Font(Font).ColorAndOpacity(ForestTheme::Ink).WrapTextAt(EndingReadWidth).LineHeightPercentage(1.45f)]];
   }else Content->AddSlot().AutoHeight()[BrewUI::Text(A->IsEpiloguePending()?ForestLanguage::Pick(ForestLanguage::Translate(TEXT("正在编织旅程的后日谈……")),TEXT("Weaving the journey’s epilogue…")):ForestLanguage::Pick(ForestLanguage::Translate(TEXT("这一篇后日谈尚未生成。你可以重试，也可以先查看旅程记录。")),TEXT("This chapter is not ready. Retry, or read the journey record first.")),17)];
   if(!A->IsEpiloguePending() && Prose.IsEmpty())Content->AddSlot().AutoHeight().Padding(0,18)[BrewUI::Button(ForestLanguage::Pick(ForestLanguage::Translate(TEXT("重试生成后日谈")),TEXT("Retry this epilogue")),FOnClicked::CreateLambda([this](){if(Owner.IsValid())Owner->StartEpilogue();return FReply::Handled();}))];
  }
  else if(EndingPageIndex<3)
  {
   const auto& P=Ending.People[EndingPageIndex];
   Content->AddSlot().AutoHeight()[SNew(SHorizontalBox)
    +SHorizontalBox::Slot().AutoWidth().Padding(0,0,24,0)[SNew(SBox).WidthOverride(bCompact?100:160).HeightOverride(bCompact?112:180)[SNew(SImage).Image(ForestNPCPortraits::BrushFor(P.Persona))]]
    +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[SNew(SVerticalBox)
     +SVerticalBox::Slot().AutoHeight()[BrewUI::Text(P.Name+TEXT(" · ")+P.Role,20)]
     +SVerticalBox::Slot().AutoHeight().Padding(0,12)[BrewUI::Text(P.Heading,18)]]];
   if(P.Summary.TerminatedDay)Content->AddSlot().AutoHeight().Padding(0,16)[BrewUI::Text(FString::Format(ForestLanguage::Translate(TEXT("第 {0} 天的托付之后，对方停止向你提出新的委托。这件事没有因其他合成的成功而消除。")),{P.Summary.TerminatedDay}),15)];
   for(const auto& Day:P.Days)Content->AddSlot().AutoHeight().Padding(0,12)[BrewUI::Text(Day,15)];
  }
  else
  {
   Content->AddSlot().AutoHeight()[BrewUI::Text(ForestLanguage::Translate(TEXT("森林与你")),22)];
   Content->AddSlot().AutoHeight().Padding(0,14)[BrewUI::Text(FString::Format(ForestLanguage::Translate(TEXT("这段旅程里，{0} 份委托顺利完成，{1} 份留下偏差；{2} 位同伴停止了新的托付。")),{Ending.Completed,Ending.Deviated,Ending.Terminated}),17)];
   const TCHAR* Regions[]={ForestLanguage::Translate(TEXT("火之产区")),ForestLanguage::Translate(TEXT("风之产区")),ForestLanguage::Translate(TEXT("水之产区"))};
   for(int32 I=0;I<3;++I) {
    const auto& P=Ending.People[I];int32 Damage=0,Recovery=0,Known=0;
    for(const auto& R:Records)if(R.Day<=Ending.LastDay && R.WorldOutcome.Revision && R.WorldOutcome.Persona==P.Persona){++Known;Damage+=FMath::Max(0,R.WorldOutcome.NextState-R.WorldOutcome.PreviousState);Recovery+=FMath::Max(0,R.WorldOutcome.PreviousState-R.WorldOutcome.NextState);}
    Content->AddSlot().AutoHeight().Padding(0,14)[BrewUI::Text(FString::Printf(TEXT("%s · %s\n%s"),Regions[I],*P.Name,!Known?ForestLanguage::Translate(TEXT("这片产区缺少完整的变化记录。")):Damage && Recovery?ForestLanguage::Translate(TEXT("这里留下过损坏，也经历过修复。两种痕迹都属于这次旅程。")):Damage?ForestLanguage::Translate(TEXT("委托带来的损坏留在了这里，这段旅程中没有记录到恢复。")):Recovery?ForestLanguage::Translate(TEXT("这里曾经出现的异常，在后来的帮助中得到了缓解。")):ForestLanguage::Translate(TEXT("这段旅程没有使这里出现新的异常。"))),16)];
   }
   Content->AddSlot().AutoHeight().Padding(0,18)[BrewUI::Text(ForestLanguage::Pick(ForestLanguage::Translate(TEXT("旅程在这里结束。每一份帮助与失误，都留在已经发生的事情里。")),TEXT("The journey ends here. Every kindness and every mistake remains part of what happened.")),16)];
  }
  Body->AddSlot().FillHeight(1).Padding(0,8)[SNew(SScrollBox).ScrollBarAlwaysVisible(true)+SScrollBox::Slot()[Content]];
  if(!bEndingHistory && ReadingPages.Num()>1){auto ReadingNav=SNew(SHorizontalBox);
   ReadingNav->AddSlot().AutoWidth()[SNew(SBox).IsEnabled(EndingTextPage>0)[BrewUI::Button(ForestLanguage::Pick(ForestLanguage::Translate(TEXT("前一页")),TEXT("Previous page")),FOnClicked::CreateLambda([this](){EndingTextPage=FMath::Max(0,EndingTextPage-1);Refresh();return FReply::Handled();}))]];
   ReadingNav->AddSlot().FillWidth(1).HAlign(HAlign_Center).VAlign(VAlign_Center)[BrewUI::Text(FString::Format(ForestLanguage::Translate(TEXT("正文 {0} / {1}")),{EndingTextPage+1,ReadingPages.Num()}),13)];
   ReadingNav->AddSlot().AutoWidth()[SNew(SBox).IsEnabled(EndingTextPage+1<ReadingPages.Num())[BrewUI::Button(ForestLanguage::Pick(ForestLanguage::Translate(TEXT("后一页")),TEXT("Next page")),FOnClicked::CreateLambda([this](){++EndingTextPage;Refresh();return FReply::Handled();}))]];
   Body->AddSlot().AutoHeight().Padding(0,8,0,0)[ReadingNav];
  }
  auto Nav=SNew(SHorizontalBox);
  Nav->AddSlot().AutoWidth()[BrewUI::Button(bEndingHistory?ForestLanguage::Pick(ForestLanguage::Translate(TEXT("返回尾声")),TEXT("Return to the epilogue")):ForestLanguage::Pick(ForestLanguage::Translate(TEXT("旅程回顾")),TEXT("Journey record")),FOnClicked::CreateLambda([this](){bEndingHistory=!bEndingHistory;Refresh();return FReply::Handled();}))];
  if(!bEndingHistory) {
   if(EndingPageIndex>0)Nav->AddSlot().AutoWidth().Padding(12,0)[BrewUI::Button(ForestLanguage::Pick(ForestLanguage::Translate(TEXT("上一章")),TEXT("Previous chapter")),FOnClicked::CreateLambda([this](){--EndingPageIndex;Refresh();return FReply::Handled();}))];
   Nav->AddSlot().FillWidth(1)[SNew(SBox)];
   if(EndingPageIndex<3)Nav->AddSlot().AutoWidth()[BrewUI::Button(ForestLanguage::Pick(ForestLanguage::Translate(TEXT("下一章")),TEXT("Next chapter")),FOnClicked::CreateLambda([this](){++EndingPageIndex;Refresh();return FReply::Handled();}),true)];
   else Nav->AddSlot().AutoWidth()[BrewUI::Button(ForestLanguage::Pick(ForestLanguage::Translate(TEXT("结束旅程 · 退出游戏")),TEXT("End the journey · Quit game")),FOnClicked::CreateLambda([this](){if(Owner.IsValid())Owner->ExitJourney();return FReply::Handled();}),true)];
  }
  Body->AddSlot().AutoHeight().Padding(0,12,0,0)[Nav];
  return;
 }
 BuildWorkbench();
}
FReply UForestBrewWidget::NativeOnPreviewKeyDown(const FGeometry& G,const FKeyEvent& E){if(E.GetKey()==EKeys::Escape){if(Owner.IsValid() && !Owner->PendingResult())Owner->CloseWorkbench();return FReply::Handled();}return Super::NativeOnPreviewKeyDown(G,E);}

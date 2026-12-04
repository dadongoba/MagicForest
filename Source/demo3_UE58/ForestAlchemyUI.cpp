#include "ForestAlchemy.h"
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
 TSharedRef<STextBlock> Text(const FString& Value,int32 Size=12){return SNew(STextBlock).Text(FText::FromString(Value)).Font(ForestTheme::Font(FMath::Max(16,Size+4))).ColorAndOpacity(ForestTheme::Ink).AutoWrapText(true);}
 TSharedRef<SWidget> Button(const FString& Label,FOnClicked Click,bool Primary=false){return SNew(SButton).ButtonStyle(Primary?&ForestTheme::PrimaryButton():&ForestTheme::SecondaryButton()).ContentPadding(FMargin(12,10)).OnClicked(Click)[SNew(STextBlock).Text(FText::FromString(Label)).Font(ForestTheme::Font(16)).ColorAndOpacity(Primary?ForestTheme::OnMoss:ForestTheme::Ink).AutoWrapText(true)];}
 FString Difference(int32 Target,int32 Actual)
 {
  if(Target==Actual)return TEXT("正好");
  if(Actual>Target)return FString::Printf(TEXT("多 %d 点"),Actual-Target);
  return FString::Printf(TEXT("少 %d 点"),Target-Actual);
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
 const float Width=FMath::Max(1.f,FMath::Min(1180.f,static_cast<float>(Available.X)-32.f));
 const float Height=FMath::Max(1.f,FMath::Min(740.f,static_cast<float>(Available.Y)-32.f));
 Frame->SetWidthOverride(Width);Frame->SetHeightOverride(Height);
 const bool Compact=Width<900.f;
 Paper->SetPadding(Compact?FMargin(18,32,18,36):FMargin(32,40,32,44));
 const float ReadWidth=FMath::Max(80.f,FMath::Min(820.f,Width-(Compact?36.f:64.f)-32.f));
 const float PortraitHeight=EndingPageIndex>0?(Compact?128.f:174.f):0.f;
 const float ReadHeight=FMath::Max(64.f,Height-(Compact?68.f:84.f)-80.f-PortraitHeight-144.f);
 const bool ReadingResize=FMath::Abs(ReadWidth-EndingReadWidth)>8.f || FMath::Abs(ReadHeight-EndingReadHeight)>8.f;
 EndingReadWidth=ReadWidth;EndingReadHeight=ReadHeight;
 if(bCompact!=Compact || ((Owner.IsValid()&&Owner->IsCampaignCompleted())&&ReadingResize)){bCompact=Compact;Refresh();}
}

void UForestBrewWidget::Refresh()
{
 if(!Body.IsValid() || !Owner.IsValid())return;Body->ClearChildren();auto* A=Owner.Get();int32 Cost=0;for(const auto& C:A->Sequence)Cost+=C.Card.Cost;
 if(const auto* R=A->PendingResult())
 {
  if(SettlementReceiptId!=R->ReceiptId){SettlementReceiptId=R->ReceiptId;SettlementPageIndex=0;bShowSettlementDetails=false;}
  const auto Records=A->GetBrewRecords();int32 Sealed=0;
  for(const auto& Item:Records)if(Item.Day==R->Day && Item.Result.bValid)++Sealed;
  if(!A->IsDayResolved(R->Day))
  {
   Body->AddSlot().AutoHeight()[BrewUI::Text(FString::Printf(TEXT("第 %d 天 · 已封存 %d / %d 份委托"),R->Day,Sealed,A->RequiredCommissions(R->Day).Num()),23)];
   Body->AddSlot().AutoHeight().Padding(0,20,0,12)[BrewUI::Text(R->Customer+TEXT("的药剂已经封瓶交付。"),17)];
   Body->AddSlot().AutoHeight().Padding(0,0,0,20)[BrewUI::Text(FString::Printf(TEXT("今晚还需封存 %d 份委托。当天有效委托全部封存后，破晓时会一起揭示结果，可以逐页查看。"),A->RequiredCommissions(R->Day).Num()-Sealed),16)];
   Body->AddSlot().AutoHeight()[BrewUI::Text(A->bNarrativePending?TEXT("正在封存这份委托的推演……"):A->Status,12)];
   Body->AddSlot().AutoHeight().Padding(0,16)[SNew(SBox).HAlign(HAlign_Right).IsEnabled(!A->bNarrativePending)
    [BrewUI::Button(TEXT("继续今日委托"),FOnClicked::CreateLambda([this](){if(Owner.IsValid())Owner->FinishResult();return FReply::Handled();}),true)]];
   return;
  }
  if(A->bNarrativePending)
  {
   Body->AddSlot().AutoHeight()[BrewUI::Text(TEXT("今日委托已封存"),23)];
   Body->AddSlot().AutoHeight().Padding(0,20)[BrewUI::Text(TEXT("破晓的结算正在整理，请稍候。"),16)];
   return;
  }
  TArray<const FForestBrewRecord*> Pages;
  for(int32 Offset=0;Offset<=6;Offset+=3)if(const auto* Item=Records.FindByPredicate([R,Offset](const auto& Record){return Record.Day==R->Day && Record.CommissionId==R->Day+Offset && Record.Result.bValid;}))Pages.Add(Item);
  if(Pages.Num()!=A->RequiredCommissions(R->Day).Num() || Pages.IsEmpty())
  {
   Body->AddSlot().AutoHeight()[BrewUI::Text(TEXT("今日结算记录不完整，请重新打开工作台。"),18)];
   return;
  }
  SettlementPageIndex=FMath::Clamp(SettlementPageIndex,0,Pages.Num()-1);
  const auto* Shown=Pages[SettlementPageIndex];
  const auto& E=Shown->Result;
  Body->AddSlot().AutoHeight()[BrewUI::Text((R->Day==3||A->AllLinesDisconnectedAfter(R->Day))?TEXT("旅程结束 · 今日委托结算"):FString::Printf(TEXT("次日破晓 · 第 %d 天的委托结算"),R->Day),23)];
  Body->AddSlot().AutoHeight().Padding(0,8,0,20)[BrewUI::Text(FString::Printf(TEXT("第 %d / %d 页 · %s · 结果与推演"),SettlementPageIndex+1,Pages.Num(),*Shown->Customer),13)];
  auto Scores=SNew(SVerticalBox);
  Scores->AddSlot().AutoHeight()[BrewUI::Text(TEXT("本次合成"),18)];
  Scores->AddSlot().AutoHeight().Padding(0,8,0,18)[BrewUI::Text(E.Verdict,17)];
  Scores->AddSlot().AutoHeight()[BrewUI::Text(TEXT("需要的效果 / 做出的效果"),18)];
  Scores->AddSlot().AutoHeight().Padding(0,5,0,14)[BrewUI::Text(TEXT("这里的数字是元素作用的强度；几件物品可以合出同一个强度。"),12)];
  auto AddElement=[&Scores](const TCHAR* Name,int32 Target,int32 Actual)
  {
   auto Row=SNew(SVerticalBox);
   Row->AddSlot().AutoHeight()[BrewUI::Text(Name,16)];
   Row->AddSlot().AutoHeight().Padding(0,5)[BrewUI::Text(FString::Printf(TEXT("需要 %d｜做出 %d｜%s"),Target,Actual,*BrewUI::Difference(Target,Actual)),13)];
   Scores->AddSlot().AutoHeight().Padding(0,0,0,10)[SNew(SBorder).BorderImage(ForestTheme::Fill()).BorderBackgroundColor(ForestTheme::InsetPaper).Padding(12)[Row]];
  };
  AddElement(TEXT("火"),E.Target.Fire,E.Actual.Fire);
  AddElement(TEXT("风"),E.Target.Wind,E.Actual.Wind);
  AddElement(TEXT("水"),E.Target.Water,E.Actual.Water);
  FString Need;
  FAlchemyCommissionDefinition ResolvedCommission;
  if(auto* GI=GetWorld()->GetGameInstance())if(auto* Gameplay=GI->GetSubsystem<UAlchemyGameplaySubsystem>();Gameplay && Gameplay->GetCommission(Shown->CommissionId,ResolvedCommission))
  {
   const bool SameTarget=E.Target.Fire==ResolvedCommission.Target.Fire && E.Target.Wind==ResolvedCommission.Target.Wind && E.Target.Water==ResolvedCommission.Target.Water;
   if(SameTarget)Need=AlchemyDialogueKnowledge::Reveal(ResolvedCommission);
  }
  Scores->AddSlot().AutoHeight().Padding(0,16,0,8)[BrewUI::Text(TEXT("这份委托为什么需要这些效果"),18)];
  Scores->AddSlot().AutoHeight().Padding(0,0,0,16)[BrewUI::Text(Need.IsEmpty()?TEXT("这份委托的完整解释暂时无法读取；上方数值仍是封瓶时保存的结果。") : Need,14)];
  Scores->AddSlot().AutoHeight().Padding(0,12,0,8)[BrewUI::Button(bShowSettlementDetails?TEXT("收起判定详情"):TEXT("查看判定详情"),FOnClicked::CreateLambda([this](){bShowSettlementDetails=!bShowSettlementDetails;Refresh();return FReply::Handled();}))];
  if(bShowSettlementDetails)Scores->AddSlot().AutoHeight().Padding(0,0,0,12)
   [BrewUI::Text(FString::Printf(TEXT("判定依据：%s\n\n元素作用总量 %.0f / 24\n灵验度 %.2f · 非目标方向偏离 %.2f\n方向吻合 %.1f%% · 剂量比 %.0f%%"),*E.Reason,E.SumAbsolute,E.Projection,E.PerpendicularCost,E.Cosine*100,E.DoseRatio*100),12)];
  auto Story=SNew(SVerticalBox);
  Story->AddSlot().AutoHeight()[BrewUI::Text(TEXT("推演 · 本份委托的使用结果"),18)];
  Story->AddSlot().AutoHeight().Padding(0,12)[BrewUI::Text(Shown->bNarrativeFallback?TEXT("推演暂不可用 · 以下为本地结算记录"):TEXT("本次成品的推演记录"),10)];
  Story->AddSlot().AutoHeight().Padding(0,10)[BrewUI::Text(Shown->Narrative.IsEmpty()?TEXT("这份委托的推演文本未保存。结算数值仍可在左侧查看。") : Shown->Narrative,16)];
  if(Shown->WorldOutcome.Revision){Story->AddSlot().AutoHeight().Padding(0,22,0,8)[BrewUI::Text(Shown->WorldOutcome.bDisconnected?TEXT("对方不再委托你"):TEXT("世界变化"),18)];Story->AddSlot().AutoHeight()[BrewUI::Text(ForestOutcome::Summary(Shown->WorldOutcome,R->Day==3||A->AllLinesDisconnectedAfter(R->Day),Shown->PlayerNotice),14)];}
  if(bCompact)Body->AddSlot().FillHeight(1)[SNew(SScrollBox).ScrollBarAlwaysVisible(true)
   +SScrollBox::Slot()[Scores]+SScrollBox::Slot().Padding(0,22,0,0)[Story]];
  else Body->AddSlot().FillHeight(1)[SNew(SHorizontalBox)
   +SHorizontalBox::Slot().FillWidth(.48f).Padding(0,0,24,0)[SNew(SScrollBox)+SScrollBox::Slot()[Scores]]
   +SHorizontalBox::Slot().FillWidth(.52f)[SNew(SScrollBox)+SScrollBox::Slot()[Story]]];
  Body->AddSlot().AutoHeight().Padding(0,14)[BrewUI::Text(A->Status,10)];
  auto Navigation=SNew(SHorizontalBox);
  if(SettlementPageIndex>0)Navigation->AddSlot().AutoWidth().Padding(0,0,12,0)
   [BrewUI::Button(TEXT("上一份"),FOnClicked::CreateLambda([this](){--SettlementPageIndex;bShowSettlementDetails=false;Refresh();return FReply::Handled();}))];
  Navigation->AddSlot().FillWidth(1)[SNew(SBox)];
  Navigation->AddSlot().AutoWidth()
   [BrewUI::Button(SettlementPageIndex<Pages.Num()-1?TEXT("下一份"):(R->Day==3||A->AllLinesDisconnectedAfter(R->Day))?TEXT("已看完 · 查看结局"):TEXT("已看完 · 开始下一天"),FOnClicked::CreateLambda([this,PageCount=Pages.Num()](){if(SettlementPageIndex+1<PageCount){++SettlementPageIndex;bShowSettlementDetails=false;Refresh();}else if(Owner.IsValid())Owner->FinishResult();return FReply::Handled();}),true)];
  Body->AddSlot().AutoHeight()[Navigation];
  return;
 }
 if(bEndingPreview || A->IsCampaignCompleted())
 {
  const auto Records=bEndingPreview?PreviewRecords:A->GetBrewRecords();
  const auto Ending=ForestEnding::Calculate(Records,bEndingPreview?3:A->GetDay());
  EndingPageIndex=FMath::Clamp(EndingPageIndex,0,3);
  Body->AddSlot().AutoHeight()[BrewUI::Text(Ending.Early?FString::Printf(TEXT("旅程止于第 %d 天"),Ending.LastDay):TEXT("三日旅程 · 尾声"),23)];
  Body->AddSlot().AutoHeight().Padding(0,8,0,12)[BrewUI::Text(FString::Printf(TEXT("%d / 4 · %s"),EndingPageIndex+1,bEndingPreview?(EndingPageIndex<3?*Ending.People[EndingPageIndex].Name:TEXT("森林与你")):(EndingPageIndex==0?TEXT("森林与你"):*Ending.People[EndingPageIndex-1].Name)),13)];
  TArray<FString> ReadingPages;
  if(EndingTextChapter!=EndingPageIndex){EndingTextChapter=EndingPageIndex;EndingTextPage=0;}
  auto Content=SNew(SVerticalBox);
  if(bEndingHistory)
  {
   Content->AddSlot().AutoHeight()[BrewUI::Text(TEXT("旅程回顾 · 已发生的委托"),18)];
   for(const auto& R:Records)if(R.Day<=Ending.LastDay && R.Result.bValid)
   {
    Content->AddSlot().AutoHeight().Padding(0,16,0,6)[BrewUI::Text(FString::Printf(TEXT("第 %d 天 · %s · %s"),R.Day,*R.Customer,*R.Result.Verdict),16)];
    Content->AddSlot().AutoHeight()[BrewUI::Text(FString::Printf(TEXT("需要：火%d / 风%d / 水%d\n成品：火%d / 风%d / 水%d"),R.Result.Target.Fire,R.Result.Target.Wind,R.Result.Target.Water,R.Result.Actual.Fire,R.Result.Actual.Wind,R.Result.Actual.Water),13)];
    Content->AddSlot().AutoHeight().Padding(0,8)[BrewUI::Text(R.Narrative,15)];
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
     [SNew(STextBlock).Text(FText::FromString(ReadingPages[EndingTextPage])).Font(Font).ColorAndOpacity(ForestTheme::Ink).WrapTextAt(EndingReadWidth).LineHeightPercentage(1.45f)]];
   }else Content->AddSlot().AutoHeight()[BrewUI::Text(A->IsEpiloguePending()?TEXT("正在编织旅程的后日谈……"):TEXT("这一篇后日谈尚未生成。你可以重试，也可以先查看旅程记录。"),17)];
   if(!A->IsEpiloguePending() && Prose.IsEmpty())Content->AddSlot().AutoHeight().Padding(0,18)[BrewUI::Button(TEXT("重试生成后日谈"),FOnClicked::CreateLambda([this](){if(Owner.IsValid())Owner->StartEpilogue();return FReply::Handled();}))];
  }
  else if(EndingPageIndex<3)
  {
   const auto& P=Ending.People[EndingPageIndex];
   Content->AddSlot().AutoHeight()[SNew(SHorizontalBox)
    +SHorizontalBox::Slot().AutoWidth().Padding(0,0,24,0)[SNew(SBox).WidthOverride(bCompact?100:160).HeightOverride(bCompact?112:180)[SNew(SImage).Image(ForestNPCPortraits::BrushFor(P.Persona))]]
    +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[SNew(SVerticalBox)
     +SVerticalBox::Slot().AutoHeight()[BrewUI::Text(P.Name+TEXT(" · ")+P.Role,20)]
     +SVerticalBox::Slot().AutoHeight().Padding(0,12)[BrewUI::Text(P.Heading,18)]]];
   if(P.Summary.TerminatedDay)Content->AddSlot().AutoHeight().Padding(0,16)[BrewUI::Text(FString::Printf(TEXT("第 %d 天的托付之后，对方停止向你提出新的委托。这件事没有因其他合成的成功而消除。"),P.Summary.TerminatedDay),15)];
   for(const auto& Day:P.Days)Content->AddSlot().AutoHeight().Padding(0,12)[BrewUI::Text(Day,15)];
  }
  else
  {
   Content->AddSlot().AutoHeight()[BrewUI::Text(TEXT("森林与你"),22)];
   Content->AddSlot().AutoHeight().Padding(0,14)[BrewUI::Text(FString::Printf(TEXT("这段旅程里，%d 份委托顺利完成，%d 份留下偏差；%d 位同伴停止了新的托付。"),Ending.Completed,Ending.Deviated,Ending.Terminated),17)];
   const TCHAR* Regions[]={TEXT("火之产区"),TEXT("风之产区"),TEXT("水之产区")};
   for(int32 I=0;I<3;++I) {
    const auto& P=Ending.People[I];int32 Damage=0,Recovery=0,Known=0;
    for(const auto& R:Records)if(R.Day<=Ending.LastDay && R.WorldOutcome.Revision && R.WorldOutcome.Persona==P.Persona){++Known;Damage+=FMath::Max(0,R.WorldOutcome.NextState-R.WorldOutcome.PreviousState);Recovery+=FMath::Max(0,R.WorldOutcome.PreviousState-R.WorldOutcome.NextState);}
    Content->AddSlot().AutoHeight().Padding(0,14)[BrewUI::Text(FString::Printf(TEXT("%s · %s\n%s"),Regions[I],*P.Name,!Known?TEXT("这片产区缺少完整的变化记录。"):Damage && Recovery?TEXT("这里留下过损坏，也经历过修复。两种痕迹都属于这次旅程。"):Damage?TEXT("委托带来的损坏留在了这里，这段旅程中没有记录到恢复。"):Recovery?TEXT("这里曾经出现的异常，在后来的帮助中得到了缓解。"):TEXT("这段旅程没有使这里出现新的异常。")),16)];
   }
   Content->AddSlot().AutoHeight().Padding(0,18)[BrewUI::Text(TEXT("旅程在这里结束。每一份帮助与失误，都留在已经发生的事情里。"),16)];
  }
  Body->AddSlot().FillHeight(1).Padding(0,8)[SNew(SScrollBox).ScrollBarAlwaysVisible(true)+SScrollBox::Slot()[Content]];
  if(!bEndingHistory && ReadingPages.Num()>1){auto ReadingNav=SNew(SHorizontalBox);
   ReadingNav->AddSlot().AutoWidth()[SNew(SBox).IsEnabled(EndingTextPage>0)[BrewUI::Button(TEXT("前一页"),FOnClicked::CreateLambda([this](){EndingTextPage=FMath::Max(0,EndingTextPage-1);Refresh();return FReply::Handled();}))]];
   ReadingNav->AddSlot().FillWidth(1).HAlign(HAlign_Center).VAlign(VAlign_Center)[BrewUI::Text(FString::Printf(TEXT("正文 %d / %d"),EndingTextPage+1,ReadingPages.Num()),13)];
   ReadingNav->AddSlot().AutoWidth()[SNew(SBox).IsEnabled(EndingTextPage+1<ReadingPages.Num())[BrewUI::Button(TEXT("后一页"),FOnClicked::CreateLambda([this](){++EndingTextPage;Refresh();return FReply::Handled();}))]];
   Body->AddSlot().AutoHeight().Padding(0,8,0,0)[ReadingNav];
  }
  auto Nav=SNew(SHorizontalBox);
  Nav->AddSlot().AutoWidth()[BrewUI::Button(bEndingHistory?TEXT("返回尾声"):TEXT("旅程回顾"),FOnClicked::CreateLambda([this](){bEndingHistory=!bEndingHistory;Refresh();return FReply::Handled();}))];
  if(!bEndingHistory) {
   if(EndingPageIndex>0)Nav->AddSlot().AutoWidth().Padding(12,0)[BrewUI::Button(TEXT("上一章"),FOnClicked::CreateLambda([this](){--EndingPageIndex;Refresh();return FReply::Handled();}))];
   Nav->AddSlot().FillWidth(1)[SNew(SBox)];
   if(EndingPageIndex<3)Nav->AddSlot().AutoWidth()[BrewUI::Button(TEXT("下一章"),FOnClicked::CreateLambda([this](){++EndingPageIndex;Refresh();return FReply::Handled();}),true)];
   else Nav->AddSlot().AutoWidth()[BrewUI::Button(TEXT("结束旅程 · 退出游戏"),FOnClicked::CreateLambda([this](){if(Owner.IsValid())Owner->ExitJourney();return FReply::Handled();}),true)];
  }
  Body->AddSlot().AutoHeight().Padding(0,12,0,0)[Nav];
  return;
 }
 auto Draft=SNew(SVerticalBox);
 FAlchemyCommissionDefinition Comm;const bool HasCommission=A->CurrentCommission(Comm);
 if(HasCommission && GuideCommission!=Comm.OrderIndex){GuideCommission=Comm.OrderIndex;GuidePage=1;bGuideSawMaterial=false;}
 else if(!HasCommission && GuideCommission!=0){GuideCommission=0;GuidePage=0;bGuideSawMaterial=false;}
 if(!bGuideSawMaterial && A->Sequence.ContainsByPredicate([](const auto& C){return C.Card.Type==EAlchemyCardType::Pip;})){bGuideSawMaterial=true;GuidePage=2;}
 if(A->bConfirming && !bGuideWasConfirming)GuidePage=3;
 bGuideWasConfirming=A->bConfirming;
 Body->AddSlot().AutoHeight()[BrewUI::Text(FString::Printf(TEXT("夜间合成台 · 第 %d 天                 今晚额度 %d / 5"),A->GetDay(),5-Cost),bCompact?16:21)];
 // Help lives inside the scrolling draft; the action footer remains outside it.
 auto Guide=SNew(SVerticalBox);
 Guide->AddSlot().AutoHeight()[BrewUI::Button(bGuideExpanded?TEXT("调配指引 · 收起"):TEXT("调配指引 · 重新查看"),FOnClicked::CreateLambda([this](){bGuideExpanded=!bGuideExpanded;Refresh();return FReply::Handled();}))];
 if(bGuideExpanded)
 {
  const FString Titles[]={TEXT("1 / 4 · 先想清楚为谁调药"),TEXT("2 / 4 · 用元素小物凑出药性"),TEXT("3 / 4 · 用日运牌改变药性"),TEXT("4 / 4 · 检查后，再封瓶交付")};
  const FString Copy[]={
   TEXT("先选已接取的委托对象。回想白天对话里提到的用途：需要热量、气流还是水分？需要多强？元素图鉴说明各个档位能做到什么，委托的标准值要等交付后才揭示。切换委托会清空本次选料。"),
   TEXT("先从背包中选元素小物，放进槽位。它们提供火、风、水：两件火3，在没有其他变换时合成火6。下方「当前试配」会显示锅里的结果。选料、移除都不会扣物品；放好后再决定要不要加入日运牌。"),
   TEXT("如果想使用日运牌，从「今日大牌」栏选一张放入。注意放牌顺序：有些牌只影响放牌前加入的元素。先点「查阅今日大牌」看这张牌的具体作用，再决定放在哪里。也可以不放牌。"),
   TEXT("查看当前试配，判断它是否符合客人描述的用途。正数表示给予，负数表示取走；0表示不额外改变这一种性质。三种元素的绝对值合计超过24会使药剂报废。第一次点「封瓶交付」只弹出确认提示，第二次确认才消耗槽内物品与大牌。当天仍有效的委托都封瓶后，破晓时逐页揭示各自的标准、成品、偏离与推演；看完当天全部结算后才开始下一天，第三天或所有人物断线后进入结局。")};
  GuidePage=FMath::Clamp(GuidePage,0,3);
  Guide->AddSlot().AutoHeight().Padding(0,12,0,8)[BrewUI::Text(Titles[GuidePage],15)];
  Guide->AddSlot().AutoHeight().Padding(0,0,0,10)[BrewUI::Text(Copy[GuidePage],14)];
  auto Steps=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(6,5));
  if(GuidePage>0)Steps->AddSlot()[BrewUI::Button(TEXT("上一步"),FOnClicked::CreateLambda([this](){--GuidePage;Refresh();return FReply::Handled();}))];
  if(GuidePage<3)Steps->AddSlot()[BrewUI::Button(TEXT("下一步"),FOnClicked::CreateLambda([this](){++GuidePage;Refresh();return FReply::Handled();}))];
  Steps->AddSlot()[BrewUI::Button(TEXT("查阅今日大牌"),FOnClicked::CreateLambda([this](){if(Owner.IsValid())Owner->OpenMajorGuide();return FReply::Handled();}))];
  Guide->AddSlot().AutoHeight()[Steps];
 }
 Draft->AddSlot().AutoHeight().Padding(0,12)[SNew(SBorder).BorderImage(ForestTheme::Fill()).BorderBackgroundColor(ForestTheme::InsetPaper).Padding(16)[Guide]];
 auto Customers=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(8,6));
 for(const auto& C:A->Commissions())
 {
  const FString Name=C.CharacterId==TEXT("blacksmith")?TEXT("Natta · 铁匠"):C.CharacterId==TEXT("operator")?TEXT("Fawnia · 传信人"):TEXT("Morganna · 小说家");
  Customers->AddSlot()[BrewUI::Button(Name,FOnClicked::CreateLambda([this,C](){if(Owner.IsValid())Owner->ChooseCommission(C.OrderIndex);return FReply::Handled();}),HasCommission && C.OrderIndex==Comm.OrderIndex)];
 }
 Draft->AddSlot().AutoHeight().Padding(0,5)[Customers];
 auto Slots=SNew(SHorizontalBox);
 for(int32 I=0;I<(HasCommission?Comm.SlotCount:3);++I)
 {
  const bool Occupied=A->Sequence.IsValidIndex(I);const FString Label=Occupied?FString::Printf(TEXT("%d\n%s\n%s\n额度 %d"),I+1,*A->Sequence[I].Name,*A->Sequence[I].Description,A->Sequence[I].Card.Cost):FString::Printf(TEXT("%d\n空槽"),I+1);
  auto SlotContents=SNew(SHorizontalBox);
  if(Occupied)
  {
   const auto& Card=A->Sequence[I].Card;
   if(Card.Type==EAlchemyCardType::Pip)
    SlotContents->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,6,0)
     [SNew(SBox).WidthOverride(40).HeightOverride(40)
      [SNew(SImage).Image(ForestTheme::ElementIcon(Card.Element==EAlchemyElement::Fire?0:Card.Element==EAlchemyElement::Water?2:1))]];
   else if(const FSlateBrush* Art=ForestMajorArt::BrushFor(Card.CardId))
    SlotContents->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,6,0)
     [SNew(SBox).WidthOverride(27).HeightOverride(96)[SNew(SImage).Image(Art)]];
  }
  SlotContents->AddSlot().FillWidth(1)[SNew(SScrollBox)+SScrollBox::Slot()[BrewUI::Text(Label,10)]];
  Slots->AddSlot().AutoWidth().Padding(0,0,8,0)[SNew(SBox).WidthOverride(154).HeightOverride(132)
   [SNew(SButton).ButtonStyle(&ForestTheme::SecondaryButton()).ButtonColorAndOpacity(A->SelectedSlot==I?ForestTheme::SelectedPaper:FLinearColor::White)
    .OnClicked_Lambda([this,I](){if(Owner.IsValid()){Owner->SelectedSlot=I;Owner->RefreshUI();}return FReply::Handled();})
    [SlotContents]]];
 }
 Draft->AddSlot().AutoHeight().Padding(0,8)[SNew(SBox).HeightOverride(150)[SNew(SScrollBox).Orientation(Orient_Horizontal)+SScrollBox::Slot()[Slots]]];
 auto Tools=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(6,6));
 Tools->AddSlot()[BrewUI::Button(TEXT("← 前移"),FOnClicked::CreateLambda([this](){if(Owner.IsValid())Owner->MoveSlot(-1);return FReply::Handled();}))];
 Tools->AddSlot()[BrewUI::Button(TEXT("后移 →"),FOnClicked::CreateLambda([this](){if(Owner.IsValid())Owner->MoveSlot(1);return FReply::Handled();}))];
 Tools->AddSlot()[BrewUI::Button(TEXT("移除所选"),FOnClicked::CreateLambda([this](){if(Owner.IsValid())Owner->RemoveSlot();return FReply::Handled();}))];
 Tools->AddSlot()[BrewUI::Button(TEXT("清空"),FOnClicked::CreateLambda([this](){if(Owner.IsValid())Owner->ClearSequence();return FReply::Handled();}))];Draft->AddSlot().AutoHeight()[Tools];
 auto Materials=SNew(SVerticalBox);auto Majors=SNew(SVerticalBox);auto Result=SNew(SVerticalBox);
 Materials->AddSlot().AutoHeight().Padding(0,0,0,8)[BrewUI::Text(TEXT("元素小物 · 来自背包"),16)];
 Majors->AddSlot().AutoHeight().Padding(0,0,0,8)[BrewUI::Text(FString::Printf(TEXT("今日大牌 · 可用%d张 · 已抽%d/%d"),A->GetTodayMajors().Num(),A->GetTodayDrawCount(),A->GetMaxDailyDraws()),16)];
 Majors->AddSlot().AutoHeight().Padding(0,0,0,10)[BrewUI::Button(TEXT("翻书 · 查看今日大牌用法"),FOnClicked::CreateLambda([this](){if(Owner.IsValid())Owner->OpenMajorGuide();return FReply::Handled();}))];
 const auto Choices=A->Choices();bool HasPips=false,HasMajors=false;
 for(const auto& C:Choices)
 {
  if(C.Key.StartsWith(TEXT("court:")))continue;const bool IsPip=C.Card.Type==EAlchemyCardType::Pip;HasPips|=IsPip;HasMajors|=!IsPip;
  auto ChoiceButton=BrewUI::Button(C.Name+FString::Printf(TEXT("   额度%d\n%s"),C.Card.Cost,*C.Description),FOnClicked::CreateLambda([this,C](){if(Owner.IsValid())Owner->AddChoice(C);return FReply::Handled();}));
  if(IsPip)Materials->AddSlot().AutoHeight().Padding(0,0,0,7)
   [SNew(SHorizontalBox)+SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,8,0)
    [SNew(SBox).WidthOverride(40).HeightOverride(40)[SNew(SImage).Image(ForestTheme::ElementIcon(C.Card.Element==EAlchemyElement::Fire?0:C.Card.Element==EAlchemyElement::Water?2:1))]]
    +SHorizontalBox::Slot().FillWidth(1)[ChoiceButton]];
  else
  {
   auto MajorRow=SNew(SHorizontalBox);
   if(const FSlateBrush* Art=ForestMajorArt::BrushFor(C.Card.CardId))
    MajorRow->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,8,0)
     [SNew(SBox).WidthOverride(28).HeightOverride(100)[SNew(SImage).Image(Art)]];
   MajorRow->AddSlot().FillWidth(1)[ChoiceButton];
   Majors->AddSlot().AutoHeight().Padding(0,0,0,7)[MajorRow];
  }
 }
 if(!HasPips)Materials->AddSlot().AutoHeight()[BrewUI::Text(TEXT("背包中还没有可用于炼药的元素小物。"))];
 if(!HasMajors)Majors->AddSlot().AutoHeight()[BrewUI::Text(A->GetMaxDailyDraws()>0 && A->GetTodayDrawCount()>=A->GetMaxDailyDraws()?TEXT("今天的日运牌已用在药里，抽取次数不会补回。"):
  TEXT("还没有可用的日运牌。靠近小屋工作台的药瓶按 E 抽取；抽到后在这里选择。"))];
 Majors->AddSlot().AutoHeight().Padding(0,14,0,8)[BrewUI::Text(TEXT("通用修饰"),14)];
 for(const auto& C:Choices)if(C.Key.StartsWith(TEXT("court:")))Majors->AddSlot().AutoHeight().Padding(0,0,0,5)[BrewUI::Button(C.Name+FString::Printf(TEXT(" · 额度%d\n%s"),C.Card.Cost,*C.Description),FOnClicked::CreateLambda([this,C](){if(Owner.IsValid())Owner->AddChoice(C);return FReply::Handled();}))];
 Result->AddSlot().AutoHeight()[BrewUI::Text(TEXT("今晚的委托"),16)];
 if(HasCommission)Result->AddSlot().AutoHeight().Padding(0,10)[BrewUI::Text(Comm.Wish+FString::Printf(TEXT("\n\n槽位 %d · %s\n委托标准在交付后揭示，请根据对话与图鉴判断。"),Comm.SlotCount,Comm.bMustUseAll?TEXT("指定用料需全部使用"):TEXT("可自行选料")),12)];
 else Result->AddSlot().AutoHeight().Padding(0,10)[BrewUI::Text(TEXT("只有已接取且尚未结算的委托会列在这里。与 NPC 交谈并答应承担委托，系统自动登记后，再回小屋的合成台调配。"))];
 FAlchemyVector Preview;int32 PreviewCost=0;
 Result->AddSlot().AutoHeight().Padding(0,18,0,8)[BrewUI::Text(TEXT("当前试配 · 尚未交付"),16)];
 if(A->PreviewDraft(Preview,PreviewCost))
 {
  Result->AddSlot().AutoHeight()[BrewUI::Text(ForestAlchemyGuide::VectorText(Preview.Fire,Preview.Wind,Preview.Water),16)];
  const int64 Total=FMath::Abs(static_cast<int64>(Preview.Fire))+FMath::Abs(static_cast<int64>(Preview.Wind))+FMath::Abs(static_cast<int64>(Preview.Water));
  Result->AddSlot().AutoHeight().Padding(0,8)[BrewUI::Text(FString::Printf(TEXT("槽位 %d / %d · 额度 %d / 5\n药性总量 %lld / 24\n%s"),A->Sequence.Num(),HasCommission?Comm.SlotCount:0,Cost,Total,Total>24?TEXT("总量超过24，封瓶会得到报废药剂，请调整。"):TEXT("这是你的配方结果，不代表客人的标准或评分。")),11)];
 }
 else Result->AddSlot().AutoHeight()[BrewUI::Text(TEXT("暂时无法读取试配结果。"))];
 if(bCompact)
 {
  Draft->AddSlot().AutoHeight().Padding(0,14)[Result];
  Draft->AddSlot().AutoHeight().Padding(0,8)[Materials];
  Draft->AddSlot().AutoHeight().Padding(0,14)[Majors];
  Body->AddSlot().FillHeight(1).Padding(0,8)[SNew(SScrollBox).ScrollBarAlwaysVisible(true)+SScrollBox::Slot()[Draft]];
 }
 else
 {
  // The whole draft scrolls when the viewport is short; the action footer stays outside.
  Draft->AddSlot().AutoHeight().Padding(0,14)[SNew(SHorizontalBox)
   +SHorizontalBox::Slot().FillWidth(.32f).Padding(0,0,16,0)[Materials]
   +SHorizontalBox::Slot().FillWidth(.35f).Padding(0,0,16,0)[Majors]
   +SHorizontalBox::Slot().FillWidth(.33f)[Result]];
  Body->AddSlot().FillHeight(1).Padding(0,8)[SNew(SScrollBox).ScrollBarAlwaysVisible(true)+SScrollBox::Slot()[Draft]];
 }
 Body->AddSlot().AutoHeight().Padding(0,0,0,8)[BrewUI::Text(A->Status,10)];
 Body->AddSlot().AutoHeight()
  [SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(8,6))
   +SWrapBox::Slot()[BrewUI::Button(TEXT("收起 · Esc"),FOnClicked::CreateLambda([this](){if(Owner.IsValid())Owner->CloseWorkbench();return FReply::Handled();}))]
   +SWrapBox::Slot()[BrewUI::Button(A->bConfirming?TEXT("确认封瓶"):TEXT("封瓶交付"),FOnClicked::CreateLambda([this](){if(Owner.IsValid())Owner->ConfirmBrew();return FReply::Handled();}),true)]];
}
FReply UForestBrewWidget::NativeOnPreviewKeyDown(const FGeometry& G,const FKeyEvent& E){if(E.GetKey()==EKeys::Escape){if(Owner.IsValid() && !Owner->PendingResult())Owner->CloseWorkbench();return FReply::Handled();}return Super::NativeOnPreviewKeyDown(G,E);}

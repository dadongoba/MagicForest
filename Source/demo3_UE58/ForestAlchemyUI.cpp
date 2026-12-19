#include "ForestAlchemy.h"
#include "ForestDawnJournal.h"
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
   [SAssignNew(Paper,SForestPaperBorder).Padding(FMargin(32,40,32,44))[SAssignNew(Body,SVerticalBox)]]]
  +SOverlay::Slot()[SAssignNew(DawnJournal,SForestDawnJournal).Visibility(EVisibility::Collapsed)];
}
void UForestBrewWidget::NativeTick(const FGeometry& Geometry,float DeltaTime)
{
 Super::NativeTick(Geometry,DeltaTime);
 if(!Frame.IsValid() || (DawnJournal && DawnJournal->GetVisibility().IsVisible()))return;
 // Geometry is already in Slate units after DPI: never mix it with physical display pixels.
 const FVector2D Available=Geometry.GetLocalSize();if(Available.X<=0 || Available.Y<=0)return;
 const bool Brewing=Owner.IsValid() && !Owner->PendingResult() && !Owner->IsCampaignCompleted();
 const float Width=FMath::Max(1.f,Brewing?float(Available.X):FMath::Min(1180.f,static_cast<float>(Available.X)-32.f));
 const float Height=FMath::Max(1.f,Brewing?float(Available.Y):FMath::Min(740.f,static_cast<float>(Available.Y)-32.f));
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
 auto* A=Owner.Get();
 if(const auto* Receipt=A->PendingResult())
 {
  Frame->SetVisibility(EVisibility::Collapsed);
  DawnJournal->SetVisibility(EVisibility::Visible);
  DawnJournal->UpdateReceipt(*A,*Receipt);
  return;
 }
 DawnJournal->SetVisibility(EVisibility::Collapsed);
 Frame->SetVisibility(EVisibility::Visible);
 StaticCastSharedPtr<SForestPaperBorder>(Paper)->SetArtworkVisible(Owner->PendingResult() || Owner->IsCampaignCompleted());
 Paper->SetBorderImage(Owner->PendingResult() || Owner->IsCampaignCompleted()?ForestTheme::PaperSheet():FCoreStyle::Get().GetBrush(TEXT("NoBrush")));
 Body->ClearChildren();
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
FReply UForestBrewWidget::NativeOnPreviewKeyDown(const FGeometry& G,const FKeyEvent& E){if(DawnJournal && DawnJournal->GetVisibility().IsVisible() && DawnJournal->HandleKey(E))return FReply::Handled();
 if(E.GetKey()==EKeys::J && Owner.IsValid() && Owner->IsWorkbenchOpen() && !Owner->PendingResult() && !Owner->IsCampaignCompleted())
 {if(!E.IsRepeat())Owner->OpenMajorGuide(false);return FReply::Handled();}
 if(E.GetKey()==EKeys::Escape){if(Owner.IsValid() && !Owner->PendingResult())Owner->CloseWorkbench();return FReply::Handled();}return Super::NativeOnPreviewKeyDown(G,E);}

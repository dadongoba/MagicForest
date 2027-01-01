#include "ForestAlchemy.h"
#include "ForestDawnJournal.h"
#include "ForestDisplayText.h"
#include "ForestEndingArchive.h"
#include "ForestFrontEnd.h"
#include "Engine/GameInstance.h"
#include "ForestLanguage.h"
#include "ForestEnding.h"
#include "ForestEpilogueBook.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "Fonts/FontMeasure.h"
#include "ForestNPCPortraits.h"
#include "AlchemyDialogueKnowledge.h"
#include "AlchemyGameplaySubsystem.h"
#include "Widgets/Images/SImage.h"
#include "ForestUITheme.h"
#include "ForestMenuStyle.h"
#include "ForestNPCDialogueSubsystem.h"
#include "ForestAlchemyGuide.h"
#include "ForestMajorArt.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScrollBox.h"
#include "ForestFieldStyle.h"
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
 return SNew(SDPIScaler).DPIScale_Lambda([this](){
   const auto Size=GetCachedGeometry().GetLocalSize();
   return Size.X>0 && Size.Y>0?ForestFieldLayout::Measure(Size.X,Size.Y).Scale:1.f;
  })
  [SNew(SVerticalBox)
   +SVerticalBox::Slot().FillHeight(.24f)[SNullWidget::NullWidget]
   +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(24,0)
   [SNew(SBox).MaxDesiredWidth(560)
    [SNew(SOverlay)
     +SOverlay::Slot()[SNew(ForestField::SWash).Kind(ForestField::EWash::Sidebar)]
     +SOverlay::Slot().Padding(24,14)
      [SAssignNew(Text,STextBlock).Font(ForestField::Font(21)).ColorAndOpacity(ForestField::Ivory)
       .Justification(ETextJustify::Center).WrapTextAt_Lambda([this](){
        const auto Size=GetCachedGeometry().GetLocalSize();
        if(Size.X<=0 || Size.Y<=0)return 512.f;
        const auto M=ForestFieldLayout::Measure(Size.X,Size.Y);
        return FMath::Max(1.f,FMath::Min(560.f,M.Width-48.f)-48.f);
       }).WrappingPolicy(ETextWrappingPolicy::AllowPerCharacterWrapping).LineHeightPercentage(1.18f)]]]
   +SVerticalBox::Slot().FillHeight(.76f)[SNullWidget::NullWidget]];
}
TSharedRef<SWidget> UForestBrewWidget::RebuildWidget()
{
 SetIsFocusable(true);return SNew(SOverlay)+SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
  [SAssignNew(Frame,SBox).WidthOverride(1180).HeightOverride(740)
   [SAssignNew(Paper,SForestPaperBorder).Padding(FMargin(32,40,32,44))[SAssignNew(Body,SVerticalBox)]]]
  +SOverlay::Slot()[SAssignNew(DawnJournal,SForestDawnJournal).Visibility(EVisibility::Collapsed)]
  +SOverlay::Slot()[SAssignNew(EndingBook,SBox).Visibility(EVisibility::Collapsed)];
}
void UForestBrewWidget::NativeTick(const FGeometry& Geometry,float DeltaTime)
{
 Super::NativeTick(Geometry,DeltaTime);
 if(!Frame.IsValid() || (DawnJournal && DawnJournal->GetVisibility().IsVisible()))return;
 // Geometry is already in Slate units after DPI: never mix it with physical display pixels.
 const FVector2D Available=Geometry.GetLocalSize();if(Available.X<=0 || Available.Y<=0)return;
 const bool Brewing=Owner.IsValid() && !Owner->IsCampaignCompleted() && !bEndingPreview;
 const float Width=FMath::Max(1.f,Brewing?float(Available.X):FMath::Min(1180.f,static_cast<float>(Available.X)-32.f));
 const float Height=FMath::Max(1.f,Brewing?float(Available.Y):FMath::Min(740.f,static_cast<float>(Available.Y)-32.f));
 Frame->SetWidthOverride(Width);Frame->SetHeightOverride(Height);
 const bool Compact=Width<(Brewing?1080.f:900.f);
 Paper->SetPadding(Brewing?FMargin(0):Compact?FMargin(18,32,18,36):FMargin(32,40,32,44));
 const bool Narrow=Available.X<Available.Y*1.22f;
 const bool Stack=Brewing && Available.X<Available.Y*1.06f;
 const bool Reflow=Stack!=bStackWorkbench ||
   (Narrow!=bNarrowBook && EndingBook && EndingBook->GetVisibility().IsVisible());
 bStackWorkbench=Stack;
 bNarrowBook=Narrow;
 if(bCompact!=Compact || Reflow){bCompact=Compact;Refresh();}
}

void UForestBrewWidget::Refresh()
{
 if(!Body.IsValid() || !Owner.IsValid())return;
 auto* A=Owner.Get();
 EndingBook->SetVisibility(EVisibility::Collapsed);
 // Keep partial deliveries on the workbench. The journal is for the whole day.
 if(const auto* Receipt=A->PendingResult();Receipt && A->IsDayResolved(Receipt->Day))
 {
  Frame->SetVisibility(EVisibility::Collapsed);
  DawnJournal->SetVisibility(EVisibility::Visible);
  DawnJournal->UpdateReceipt(*A,*Receipt);
  return;
 }
 DawnJournal->SetVisibility(EVisibility::Collapsed);
 Frame->SetVisibility(EVisibility::Visible);
 StaticCastSharedPtr<SForestPaperBorder>(Paper)->SetArtworkVisible(Owner->IsCampaignCompleted());
 Paper->SetBorderImage(Owner->IsCampaignCompleted()?ForestTheme::PaperSheet():FCoreStyle::Get().GetBrush(TEXT("NoBrush")));
 Body->ClearChildren();
 if(bEndingPreview || A->IsCampaignCompleted())
 {
  const auto Records=bEndingPreview?PreviewRecords:A->GetBrewRecords();
  const auto Ending=ForestEnding::Calculate(Records,bEndingPreview?3:A->GetDay());
  if(bEndingHistory)
  {
   using ForestLanguage::Pick;
   using ForestMenuStyle::Copy;
   Frame->SetVisibility(EVisibility::Collapsed);
   auto Entries=SNew(SVerticalBox);
   const bool English=ForestLanguage::IsEnglish();
   for(const auto& R:Records)
   {
    if(R.Day>Ending.LastDay || !R.Result.bValid)continue;
    const FString Name=ForestDialogue::NpcName(ForestOutcome::PersonaForCommission(R.CommissionId));
    const FString Day=FString::Format(*Pick(TEXT("第 {0} 天"),TEXT("Day {0}")),{R.Day});
    const FString Task=SForestDawnJournal::TaskLabel(R.CommissionId);
    Entries->AddSlot().AutoHeight()[Copy(Day+TEXT("    ·    ")+Name,19,ForestField::Soft)];
    Entries->AddSlot().AutoHeight().Padding(0,4,0,10)[Copy(Task,26,ForestField::Gold)];
    const auto& T=R.Result.Target;
    const auto& B=R.Result.Actual;
    const FString Values=FString::Format(*Pick(TEXT("需要    火 {0}    风 {1}    水 {2}\n调出    火 {3}    风 {4}    水 {5}"),
     TEXT("Needed    Fire {0}    Wind {1}    Water {2}\nBrewed    Fire {3}    Wind {4}    Water {5}")),
     {T.Fire,T.Wind,T.Water,B.Fire,B.Wind,B.Water});
    Entries->AddSlot().AutoHeight()[Copy(Values,19,ForestField::Soft)];
    Entries->AddSlot().AutoHeight().Padding(0,8,0,12)[Copy(ForestLanguage::Display(R.Result.Verdict),20,ForestField::Gold)];
    A->EnsureEnglishHistory(R.ReceiptId);
    FString Story=ForestDisplayText::Format(R.NarrativeFor(English),ForestDisplayText::ELayout::Book);
    if(Story.IsEmpty())Story=A->IsHistoryTranslationPending(R.ReceiptId)?
     Pick(TEXT("正在翻译这段故事……"),TEXT("Translating this story…")):
     Pick(TEXT("这段故事暂时无法读取。"),TEXT("This story is unavailable."));
    Entries->AddSlot().AutoHeight()[Copy(Story,21)];
    Entries->AddSlot().AutoHeight().Padding(0,22)[ForestField::Rule()];
   }
   auto Back=ForestMenuStyle::Action(Pick(TEXT("返回尾声"),TEXT("Return to the epilogue")),
    FOnClicked::CreateLambda([this](){bEndingHistory=false;Refresh();return FReply::Handled();}),true);
   EndingBook->SetContent(SNew(ForestMenuStyle::SDockedPane).Width(780.f).Height(940.f)
    [ForestMenuStyle::PageBody(Pick(TEXT("旅程回顾"),TEXT("Journey record")),Entries,Back)]);
   EndingBook->SetVisibility(EVisibility::Visible);
   return;
  }
  if(!bEndingPreview)
  {
   auto* Archive=GetWorld()->GetGameInstance()->GetSubsystem<UForestEndingArchive>();
   ForestEpilogueBook::FVolume V;
   int32 Ready=0,First=INDEX_NONE;
   for(int32 Page=0;Page<4;++Page)
   {
    V.Ready[Page]=!A->EpilogueText(Page).IsEmpty();
    if(!V.Ready[Page])continue;
    if(First==INDEX_NONE)First=Page;
    ++Ready;
   }
   // Prefer the forest for a complete book. Once reading, never move the bookmark
   // as other chapters arrive, including when returning from the journey record.
   if(!bEndingPageChosen && First!=INDEX_NONE)
   {
    EndingPageIndex=First;EndingTextPage=0;bEndingPageChosen=true;
   }
   V.Chapter=EndingPageIndex;
   V.Narrow=bNarrowBook;
   V.Prose=A->EpilogueText(V.Chapter);
   const bool Pending=A->IsEpiloguePending();
   V.Status=Ready==4?Archive->Status:FString::Format(*(Pending?
    ForestLanguage::Pick(TEXT("已写成 {0} / 4 篇"),TEXT("{0} / 4 chapters ready")):
    ForestLanguage::Pick(TEXT("已写成 {0} / 4 篇 · 余篇可重试"),TEXT("{0} / 4 ready · Retry unfinished chapters"))),{Ready});
   if(V.Status.IsEmpty() && Ending.Early)
    V.Status=FString::Format(ForestLanguage::Translate(TEXT("旅程止于第 {0} 天")),{Ending.LastDay});
   if(V.Prose.IsEmpty())
   {
    V.Prose=Pending?ForestLanguage::Pick(TEXT("正在编织旅程的后日谈……"),TEXT("Weaving the journey's epilogue…")):
     ForestLanguage::Pick(TEXT("这一篇后日谈尚未生成。你可以重试，也可以先查看旅程记录。"),TEXT("This chapter is not ready. Retry, or read the journey record first."));
   }
   if(!Pending && Ready<4)V.Retry=[this](){if(Owner.IsValid())Owner->StartEpilogue();};
   V.Navigate=[this](int32 Chapter,int32 Page){bEndingPageChosen=true;EndingPageIndex=Chapter;EndingTextPage=Page;Refresh();};
   V.Close=[this](){UForestFrontEnd::Open(this);};
   V.History=[this](){bEndingHistory=true;Refresh();};
   if(Ready==4)V.Save=[this](){
    if(!Owner.IsValid())return;
    auto* Store=GetWorld()->GetGameInstance()->GetSubsystem<UForestEndingArchive>();
    if(!Store->Capture(Owner.Get(),true)&&Store->Status.IsEmpty())
     Store->Status=ForestLanguage::Pick(TEXT("四篇后日谈全部生成后才能保存。"),TEXT("Finish all four epilogues before saving."));
    Owner->RefreshUI();
   };
   V.Quit=[this](){if(Owner.IsValid())Owner->ExitJourney();};
   Frame->SetVisibility(EVisibility::Collapsed);
   EndingBook->SetContent(ForestEpilogueBook::Build(V,EndingTextPage));
   EndingBook->SetVisibility(EVisibility::Visible);
   return;
  }
  EndingPageIndex=FMath::Clamp(EndingPageIndex,0,3);
  Body->AddSlot().AutoHeight()[BrewUI::Text(Ending.Early?FString::Format(ForestLanguage::Translate(TEXT("旅程止于第 {0} 天")),{Ending.LastDay}):ForestLanguage::Pick(ForestLanguage::Translate(TEXT("三日旅程 · 尾声")),TEXT("Three days · Epilogue")),23)];
  Body->AddSlot().AutoHeight().Padding(0,8,0,12)[BrewUI::Text(FString::Printf(TEXT("%d / 4 · %s"),EndingPageIndex+1,bEndingPreview?(EndingPageIndex<3?*Ending.People[EndingPageIndex].Name:ForestLanguage::Translate(TEXT("森林与你"))):(EndingPageIndex==0?ForestLanguage::Translate(TEXT("森林与你")):*Ending.People[EndingPageIndex-1].Name)),13)];
  auto Content=SNew(SVerticalBox);
  if(EndingPageIndex<3)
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
  Body->AddSlot().FillHeight(1).Padding(0,8)[SNew(SScrollBox).Style(&ForestField::ReadingScrollStyle()).ScrollBarAlwaysVisible(true)+SScrollBox::Slot()[Content]];
  auto Nav=SNew(SHorizontalBox);
  Nav->AddSlot().AutoWidth()[BrewUI::Button(ForestLanguage::Pick(TEXT("旅程回顾"),TEXT("Journey record")),FOnClicked::CreateLambda([this](){bEndingHistory=!bEndingHistory;Refresh();return FReply::Handled();}))];
  {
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
 if(bLanguageSettingsOpen)
 {
  if(E.GetKey()==EKeys::Escape && !E.IsRepeat()){DismissBrewOptions();Refresh();return FReply::Handled();}
  if(E.GetKey()==EKeys::J || E.GetKey()==EKeys::Escape)return FReply::Handled();
 }
 if(Owner.IsValid() && Owner->GetDay()==1 && !Owner->IsCampaignCompleted() && !Owner->PendingResult() &&
    Coach.At==ForestBrewCoach::Step::Intro && !Coach.Skipped)
 {
  if(E.GetKey()==EKeys::J)return FReply::Handled();
  if(E.GetKey()==EKeys::Enter || E.GetKey()==EKeys::SpaceBar)
  {
   if(!E.IsRepeat()){Coach.Begin();Refresh();}
   return FReply::Handled();
  }
 }
 if(E.GetKey()==EKeys::J && Owner.IsValid() && Owner->IsWorkbenchOpen() && !Owner->PendingResult() && !Owner->IsCampaignCompleted())
 {if(!E.IsRepeat())Owner->OpenMajorGuide(false);return FReply::Handled();}
 if(E.GetKey()==EKeys::Escape && !bEndingPreview && Owner.IsValid() && Owner->IsCampaignCompleted() && !Owner->PendingResult())
 {if(!E.IsRepeat()){if(bEndingHistory){bEndingHistory=false;Refresh();}else UForestFrontEnd::Open(this);}return FReply::Handled();}
 if(E.GetKey()==EKeys::Escape)
 {
  if(!E.IsRepeat() && Owner.IsValid())
  {
   auto* System=Owner.Get();
   if(const auto* Receipt=System->PendingResult();Receipt && !System->IsDayResolved(Receipt->Day) && !System->bNarrativePending)
    System->FinishResult();
   if(!System->PendingResult() && System->IsWorkbenchOpen())System->CloseWorkbench();
  }
  return FReply::Handled();
 }
 return Super::NativeOnPreviewKeyDown(G,E);
}

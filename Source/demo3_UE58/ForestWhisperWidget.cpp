#include "ForestWhisperWidget.h"
#include "ForestHarvestMagic.h"
#include "ForestIsometricPlayer.h"
#include "ForestFrontEnd.h"
#include "ForestAlchemy.h"
#include "ForestTutorial.h"
#include "ForestElementCodex.h"
#include "ForestElementRegions.h"
#include "ForestNPCInteraction.h"
#include "ForestLanguage.h"
#include "ForestUITheme.h"
#include "ForestFieldStyle.h"
#include "ForestDisplayText.h"
#include "ForestFieldLayout.h"
#include "Widgets/Layout/SDPIScaler.h"
#include "DialogueAIServiceSubsystem.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Framework/Application/SlateApplication.h"

namespace ForestWhisper
{
static FString L(const TCHAR* Zh,const TCHAR* En){return ForestLanguage::Pick(Zh,En);}
static float PanelWidth(const ForestFieldLayout::FMetrics& M){return FMath::Min(812.f,M.Width-64.f);}
static FString Element(EAlchemyElement E){return E==EAlchemyElement::Fire?TEXT("fire"):E==EAlchemyElement::Wind?TEXT("wind"):TEXT("water");}
static FString VoiceOf(const AForestElementResource& R)
{
 const TCHAR* Mood=FCrc::StrCrc32(*R.ResourceId)%2?TEXT("a little bouncy"):TEXT("a little shy");
 const TCHAR* Species=R.bWaterShell?TEXT("little floating shell, a sleepy ripple"):R.Element==EAlchemyElement::Fire?
  TEXT("little fire mushroom, cosy sparks"):TEXT("little wind mushroom, fluttering leaves");
 return FString(Species)+TEXT(", ")+Mood;
}
}
int32 UForestHarvestMagic::ElementCount() const
{
 int32 Count=0;
 if(Ledger)
 {
  const auto Bag=ReadBag();
  for(const auto& I:Ledger->Items)Count+=FMath::Max(0,Bag.FindRef(I.InventoryKey));
 }
 return Count;
}
int32 UForestHarvestMagic::Capacity() const
{
 const auto* Regions=GetWorld()->GetSubsystem<UForestElementRegions>();
 return Regions?Regions->BagCapacity():12;
}
bool UForestHarvestMagic::HasBagSpace() const
{
 const auto* Regions=GetWorld()->GetSubsystem<UForestElementRegions>();
 return !Regions || !Regions->IsRegionalWorld() || ForestWhisper::CanKeep(ElementCount(),Capacity());
}
void UForestHarvestMagic::TalkNearby()
{
 auto* PC=Player.Get();
 auto* C=PC?Cast<ACharacter>(PC->GetPawn()):nullptr;
 auto* View=C?C->FindComponentByClass<UForestIsometricPlayer>():nullptr;
 if(!View || !View->CanSpeakToResource() || !Ledger || IsInventoryOpen() || !UForestFrontEnd::Playing(this) ||
    ForestLanguage::IsChoosing() || UForestTutorial::Blocking(this))return;
 if(auto* B=GetWorld()->GetSubsystem<UForestElementCodex>();B && (B->IsOpen() || B->IsTaskJournalOpen()))return;
 if(auto* A=GetWorld()->GetSubsystem<UForestAlchemy>();A && (A->IsWorkbenchOpen() || A->IsMajorDrawRevealOpen() || A->IsCampaignCompleted()))return;
 if(auto* M=Cast<AForestNPCInteraction>(UGameplayStatics::GetActorOfClass(GetWorld(),AForestNPCInteraction::StaticClass()));M && (M->IsDialogueOpen() || M->IsFinderActive()))return;
 auto* Regions=GetWorld()->GetSubsystem<UForestElementRegions>();
 auto* R=Regions?Regions->TalkTarget(C,View->bSwimming):nullptr;
 if(!R)return;
 Whisper=CreateWidget<UForestWhisperWidget>(PC);
 if(!Whisper)return;
 DismissNotice();
 if(FieldHUD)FieldHUD->SetVisibility(ESlateVisibility::Collapsed);
 if(Ledger->WhisperDay!=R->ValueDay){Ledger->Whispers.Reset();Ledger->WhisperDay=R->ValueDay;}
 Whisper->Bag=this;Whisper->Target=R;Whisper->Resource=R->ResourceId;Whisper->Day=R->ValueDay;
 C->GetCharacterMovement()->StopMovementImmediately();
 R->SetHarvestHighlighted(true);
 Whisper->AddToViewport(115);
 FInputModeUIOnly Mode;Mode.SetWidgetToFocus(Whisper->TakeWidget());
 Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
 PC->SetInputMode(Mode);PC->bShowMouseCursor=true;
 Whisper->Start();
}
void UForestHarvestMagic::CloseWhisper(bool Gather)
{
 if(!Whisper)return;
 auto* Panel=Whisper.Get();
 auto* R=Panel->Target.Get();
 Whisper=nullptr;
 Panel->Cancel();
 if(R)R->SetHarvestHighlighted(false);
 Panel->RemoveFromParent();
 if(FieldHUD)FieldHUD->SetVisibility(ESlateVisibility::HitTestInvisible);
 auto* PC=Player.Get();
 if(!PC || !GetWorld() || GetWorld()->bIsTearingDown)return;
 auto* C=Cast<ACharacter>(PC->GetPawn());
 auto* View=C?C->FindComponentByClass<UForestIsometricPlayer>():nullptr;
 if(!View){PC->SetInputMode(FInputModeGameOnly());return;}
 View->RefreshGameplayInput();
 if(Gather && R && R->ValueDay==Panel->Day && R->ResourceId==Panel->Resource && HasBagSpace())
  View->BeginGather(R);
}
bool UForestWhisperWidget::IsCurrent() const
{
 if(bClosed || !Bag.IsValid() || Bag->Whisper!=this || !Target.IsValid() || !Bag->Ledger || !GetWorld() ||
    Target->ResourceId!=Resource || Target->ValueDay!=Day || Bag->Ledger->WhisperDay!=Day || !UForestFrontEnd::Playing(this))return false;
 auto* C=Cast<ACharacter>(GetOwningPlayerPawn());
 const auto* View=C?C->FindComponentByClass<UForestIsometricPlayer>():nullptr;
 auto* Regions=GetWorld()->GetSubsystem<UForestElementRegions>();
 return View && Regions && Regions->CanHarvestResource(C,View->bSwimming,Target.Get());
}
FForestWhisperLog& UForestWhisperWidget::Log() const
{
 return Bag->Ledger->Whispers.FindOrAdd(Resource);
}
void UForestWhisperWidget::Cancel()
{
 bClosed=true;
 Pending=nullptr;
 if(Scope)Scope->Cancel();
 Scope.Reset();
}
void UForestWhisperWidget::End(bool Collect)
{
 if(!bClosed && Bag.IsValid() && Bag->Whisper==this)Bag->CloseWhisper(Collect && IsCurrent());
}
void UForestWhisperWidget::Start()
{
 SetIsFocusable(true);
 Redraw();FocusEntry();
}
void UForestWhisperWidget::FocusEntry()
{
 if(!bClosed && Entry && Entry->IsEnabled())FSlateApplication::Get().SetKeyboardFocus(Entry,EFocusCause::SetDirectly);
 else if(!bClosed)SetKeyboardFocus();
}
FReply UForestWhisperWidget::NativeOnPreviewKeyDown(const FGeometry& G,const FKeyEvent& E)
{
 if(E.GetKey()==EKeys::Escape)
 {
  if(bSelecting){bSelecting=false;Redraw();FocusEntry();}else End(false);
  return FReply::Handled();
 }
 return Super::NativeOnPreviewKeyDown(G,E);
}
void UForestWhisperWidget::NativeTick(const FGeometry& G,float Delta)
{
 Super::NativeTick(G,Delta);
 if(!IsCurrent()){End(false);return;}
 if(Scope && !Scope->IsActive())
 {
  auto Expired=Scope;
  Pending=nullptr;Reply(false,FString());
  Expired->Cancel();
 }
 SizeTranscript(G);
}
void UForestWhisperWidget::SizeTranscript(const FGeometry& G)
{
 const FVector2D Size=G.GetLocalSize();
 if(Frame && Size.X>0 && Size.Y>0)
 {
  const auto M=ForestFieldLayout::Measure(Size.X,Size.Y);
  Frame->SetWidthOverride(ForestWhisper::PanelWidth(M));
  TranscriptBox->SetMaxDesiredHeight(FMath::Clamp(M.Height*.29f,132.f,272.f));
 }
}
FString UForestWhisperWidget::CreatureName() const
{
 return SpeciesLabel(Target->bWaterShell,Target->Element==EAlchemyElement::Fire);
}
FString UForestWhisperWidget::SpeciesLabel(bool Shell,bool Fire)
{
 using ForestWhisper::L;
 return Shell?L(TEXT("漂浮贝壳"),TEXT("Floating shell")):Fire?
  L(TEXT("火纹蘑菇"),TEXT("Fire mushroom")):L(TEXT("风息蘑菇"),TEXT("Wind mushroom"));
}
FString UForestWhisperWidget::SelectedName() const
{
 if(!Bag.IsValid() || ChoiceKey.IsEmpty())return {};
 FForestMagicItem I;
 if(!Bag->FindItem(ChoiceKey,I) || Bag->ReadBag().FindRef(ChoiceKey)<=0)return {};
 return I.Name;
}

namespace ForestWhisper
{
static const FLinearColor Cream=ForestField::Ivory,Gold=ForestField::Gold,Soft=ForestField::Soft;
// Slate's automatic wrapping can reuse the previous label's narrow width.
// Derive each line from the panel instead, reserving scrollbar and slot padding.
static TAttribute<float> ProseWidth(UForestWhisperWidget* Widget,float Inset)
{
 return TAttribute<float>::CreateLambda([Weak=TWeakObjectPtr<UForestWhisperWidget>(Widget),Inset](){
  const auto* W=Weak.Get();
  if(!W)return 812.f-Inset;
  const auto Size=W->GetCachedGeometry().GetLocalSize();
  const float Width=Size.X>0 && Size.Y>0?PanelWidth(ForestFieldLayout::Measure(Size.X,Size.Y)):812.f;
  return FMath::Max(1.f,Width-Inset);
 });
}
static TSharedRef<STextBlock> Label(const FString& S,int32 Size,FLinearColor Color,TAttribute<float> WrapWidth)
{
 return SNew(STextBlock).Text(FText::FromString(S.TrimStartAndEnd())).Font(ForestField::Font(Size)).ColorAndOpacity(Color)
  .AutoWrapText(false).WrapTextAt(WrapWidth).WrappingPolicy(ETextWrappingPolicy::AllowPerCharacterWrapping);
}
static const FEditableTextBoxStyle& AskStyle()
{
 static const auto Style=[](){
  auto S=FCoreStyle::Get().GetWidgetStyle<FEditableTextBoxStyle>(TEXT("NormalEditableTextBox"));
  const auto Ink=ForestField::Color(TEXT("061916EE"));
  S.SetBackgroundImageNormal(FSlateRoundedBoxBrush(Ink,4.f,Gold.CopyWithNewOpacity(.72f),1.5f));
  S.SetBackgroundImageHovered(FSlateRoundedBoxBrush(Ink,4.f,Gold,1.5f));
  S.SetBackgroundImageFocused(FSlateRoundedBoxBrush(Ink,4.f,Gold,2.f));
  S.SetForegroundColor(Cream).SetFocusedForegroundColor(Cream).SetReadOnlyForegroundColor(Soft).SetPadding(FMargin(16,8));
  return S;
 }();
 return Style;
}
static TSharedRef<SButton> Button(const FString& S,FOnClicked Fn,bool Primary=false,TAttribute<float> WrapWidth=0.f)
{
 static const auto Make=[](bool Bright){
  FButtonStyle R;
  R.SetNormal(FSlateRoundedBoxBrush(Bright?Gold:ForestField::Color(TEXT("143631DA")),4.f,Gold.CopyWithNewOpacity(.58f),1.f));
  R.SetHovered(FSlateRoundedBoxBrush(Bright?Cream:ForestField::Color(TEXT("28524AFF")),4.f,Gold,1.5f));
  R.SetPressed(FSlateRoundedBoxBrush(Bright?ForestField::Color(TEXT("E3BB79")):ForestField::Color(TEXT("403421FF")),4.f,Gold,2.f));
  R.SetDisabled(R.Normal).SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0));
  return R;
 };
 static const FButtonStyle PrimaryStyle=Make(true),SecondaryStyle=Make(false);
 return SNew(SButton).ButtonStyle(Primary?&PrimaryStyle:&SecondaryStyle).Cursor(EMouseCursor::Hand)
  .ContentPadding(FMargin(15,8)).HAlign(HAlign_Center).VAlign(VAlign_Center)
  .OnClicked(Fn)[Label(S,20,Primary?ForestField::Color(TEXT("102924")):Cream,WrapWidth)];
}
}
TSharedRef<SWidget> UForestWhisperWidget::RebuildWidget()
{
 using namespace ForestWhisper;
 using ForestField::Font;
 SetIsFocusable(true);
 auto Ask=Button(L(TEXT("提问   Enter"),TEXT("Ask   Enter")),FOnClicked::CreateLambda([this](){Send();return FReply::Handled();}),true);
 auto Collect=Button(L(TEXT("采集"),TEXT("Gather")),FOnClicked::CreateLambda([this](){End(true);return FReply::Handled();}),true);
 auto Leave=Button(L(TEXT("离开"),TEXT("Leave")),FOnClicked::CreateLambda([this](){End(false);return FReply::Handled();}));
 auto Show=Button(L(TEXT("展示小物"),TEXT("Show item")),FOnClicked::CreateLambda([this](){
  bSelecting=!bSelecting;Redraw();if(!bSelecting)FocusEntry();return FReply::Handled();}));
 Ask->SetEnabled(TAttribute<bool>::CreateLambda([this](){return Entry && Entry->IsEnabled() && !Entry->GetText().IsEmpty();}));
 Collect->SetEnabled(TAttribute<bool>::CreateLambda([this](){return !bClosed && !Scope && Bag.IsValid() && Bag->HasBagSpace();}));
 Show->SetEnabled(TAttribute<bool>::CreateLambda([this](){return !Scope && !bClosed && (bSelecting || (Bag.IsValid() && Log().Answers.Num()<Limit));}));
 return SNew(SDPIScaler).DPIScale_Lambda([this](){
   const auto Size=GetCachedGeometry().GetLocalSize();
   return Size.X>0 && Size.Y>0?ForestFieldLayout::Measure(Size.X,Size.Y).Scale:1.f;
  })
  [SNew(SOverlay)
   +SOverlay::Slot().VAlign(VAlign_Bottom)
   [SNew(SOverlay)
    +SOverlay::Slot()[SNew(ForestField::SWash).Kind(ForestField::EWash::Dialogue)]
    +SOverlay::Slot().HAlign(HAlign_Center).Padding(24,76,24,34)
    [SAssignNew(Frame,SBox).WidthOverride(812)
     [SNew(SVerticalBox)
     +SVerticalBox::Slot().AutoHeight()
     [SNew(SHorizontalBox)
      +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SAssignNew(Heading,STextBlock).Font(Font(31)).ColorAndOpacity(Gold)]
      +SHorizontalBox::Slot().FillWidth(1).Padding(18,0).VAlign(VAlign_Center)[ForestField::Rule()]
      +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SAssignNew(Counter,STextBlock).Font(Font(19)).ColorAndOpacity(Soft)]]
     +SVerticalBox::Slot().AutoHeight().Padding(0,12)
     [SAssignNew(TranscriptBox,SBox).MaxDesiredHeight(216)[SAssignNew(Transcript,SScrollBox).Style(&ForestField::ReadingScrollStyle())
       +SScrollBox::Slot().HAlign(HAlign_Fill)[SAssignNew(Body,SVerticalBox)]]]
     +SVerticalBox::Slot().AutoHeight()
     [SAssignNew(ReferenceLabel,STextBlock).Font(Font(19)).ColorAndOpacity(Gold)
      .AutoWrapText(false).WrapTextAt(ProseWidth(this,4.f)).WrappingPolicy(ETextWrappingPolicy::AllowPerCharacterWrapping)]
     +SVerticalBox::Slot().AutoHeight().Padding(0,6)
     [SNew(SBox).HeightOverride(54).Visibility_Lambda([this](){
       return !bClosed && !bSelecting && Bag.IsValid() && Log().Answers.Num()<Limit?EVisibility::Visible:EVisibility::Collapsed;
      })
      [SNew(SHorizontalBox)
      +SHorizontalBox::Slot().FillWidth(1).Padding(0,0,12,0)
      [SAssignNew(Entry,SEditableTextBox).Style(&AskStyle()).Font(Font(22))
       .HintText(FText::FromString(L(TEXT("你能做些什么？"),TEXT("What can you do?"))))
       .ClearKeyboardFocusOnCommit(false).SelectAllTextWhenFocused(false)
       .OnTextCommitted_Lambda([this](const FText&,ETextCommit::Type How){if(How==ETextCommit::OnEnter)Send();})]
      +SHorizontalBox::Slot().AutoWidth()[Ask]]]
     +SVerticalBox::Slot().AutoHeight().Padding(0,5,0,0)
     [SNew(SHorizontalBox)
      +SHorizontalBox::Slot().AutoWidth()[Show]
      +SHorizontalBox::Slot().FillWidth(1).HAlign(HAlign_Right).Padding(6,0)[Collect]
      +SHorizontalBox::Slot().AutoWidth()[Leave]]
    ]]]];
}
void UForestWhisperWidget::ShowItems()
{
 using namespace ForestWhisper;
 const auto Inventory=Bag->ReadBag();
 int32 Found=0;
 auto Row=[this](FString Key,FString Name)
 {
  Body->AddSlot().AutoHeight().HAlign(HAlign_Fill).Padding(0,2)[ForestWhisper::Button(Name,FOnClicked::CreateLambda([this,Key](){
   ChoiceKey=Key;bSelecting=false;Feedback.Reset();Redraw();FocusEntry();return FReply::Handled();
  }),false,ProseWidth(this,60.f))];
 };
 Row({},L(TEXT("收起小物，返回交谈"),TEXT("Put away item and return")));
 for(const auto& Pair:Inventory)
 {
  FForestMagicItem I;
  if(Pair.Value<=0 || !Bag->FindItem(Pair.Key,I) || I.Element!=Target->Element)continue;
  ++Found;
  Row(Pair.Key,ForestDisplayText::Format(I.Name)+TEXT("   ·   ")+ForestLanguage::Display(UForestHarvestMagic::ElementText(I.Element))+TEXT(" ")+FString::FromInt(I.PipValue));
 }
 Body->AddSlot().AutoHeight().Padding(0,7)[Label(Found?
  L(TEXT("只展示同元素的小物，不会消耗。"),TEXT("Only matching items are shown. You keep the item.")):
  L(TEXT("还没有同元素的小物。空着手也能问它擅长做什么。"),TEXT("No matching items yet. You can still ask what it can do.")),19,Soft,ProseWidth(this,36.f))];
}
void UForestWhisperWidget::Redraw()
{
 if(!IsCurrent() || !Body)return;
 DrawTranscript(CreatureName());
}
void UForestWhisperWidget::DrawTranscript(const FString& Speaker)
{
 using namespace ForestWhisper;
 const auto& History=Log();
 const int32 Left=Limit-History.Answers.Num();
 Heading->SetText(FText::FromString(bSelecting?L(TEXT("展示小物"),TEXT("Show an item")):Speaker));
 Counter->SetText(FText::FromString(FString::Format(*L(TEXT("还会回答 {0} 次"),TEXT("Replies left  {0}")),{Left})));
 Body->ClearChildren();
 auto Line=[this](const FString& Text,FLinearColor Color,int32 Size){
  const FString Prose=ForestDisplayText::Format(Text);
  if(!Prose.IsEmpty())Body->AddSlot().AutoHeight().HAlign(HAlign_Fill).Padding(0,3,10,3)
   [ForestWhisper::Label(Prose,Size+5,Color,ForestWhisper::ProseWidth(this,36.f))];
 };
 Entry->SetEnabled(!Scope && Left>0 && !bSelecting);
 ReferenceLabel->SetVisibility(EVisibility::Collapsed);
 if(bSelecting){ShowItems();Transcript->ScrollToStart();return;}
 if(Left==Limit && LastChat.IsEmpty() && !Scope)
 {
  Line(L(TEXT("它每天只答两次，打招呼和被拒答也算。"),TEXT("Only two replies a day. Greetings and refusals count too.")),Cream,17);
  Line(L(TEXT("问问它能做什么，或拿同元素的小物比一比。"),TEXT("Ask what it can do, or show a trinket of the same element to compare.")),Soft,14);
 }
 for(int32 I=0;I<History.Answers.Num();I++)
 {
  const FString Shown=History.References[I].IsEmpty()?FString():TEXT("  ·  ")+History.References[I];
  Line(L(TEXT("你："),TEXT("You: "))+History.Questions[I]+Shown,Soft,15);
  Line(History.Answers[I],Cream,17);
 }
 Line(LastChat,Soft,15);
 Line(Scope?L(TEXT("它在听……"),TEXT("Listening…")):Feedback,Cream,16);
 if(Left==0)Line(L(TEXT("它今天不再开口了。仍可采集。"),TEXT("It’s quiet for today. You can still gather.")),Soft,14);
 if(!Bag->HasBagSpace())Line(L(TEXT("背包已满。可先用小物寻人，腾出空位。"),TEXT("Bag full. Spend an item to find someone and free a slot.")),Gold,14);
 if(!SelectedName().IsEmpty() && Left>0)
 {
  ReferenceLabel->SetVisibility(EVisibility::HitTestInvisible);
  ReferenceLabel->SetText(FText::FromString(L(TEXT("展示中  "),TEXT("Showing  "))+ForestDisplayText::Format(SelectedName())));
 }
 Transcript->ScrollToEnd();
}

namespace ForestWhisper
{
static Kind Decode(const FString& Key)
{
 if(Key==TEXT("direct"))return Kind::Direct;
 if(Key==TEXT("abstract"))return Kind::Abstract;
 if(Key==TEXT("mixed"))return Kind::Mixed;
 if(Key==TEXT("chat"))return Kind::Chat;
 if(Key==TEXT("ability"))return Kind::Ability;
 if(Key==TEXT("nature"))return Kind::Nature;
 if(Key==TEXT("compare"))return Kind::Compare;
 return Kind::Invalid;
}
static bool Any(const FString& S,std::initializer_list<const TCHAR*> Terms)
{
 for(const TCHAR* Term:Terms)if(S.Contains(Term))return true;
 return false;
}
static bool Arithmetic(const FString& S)
{
 return Any(S,{TEXT("平分"),TEXT("均分"),TEXT("均匀分"),TEXT("等分"),TEXT("分成"),TEXT("分给"),TEXT("剩余几"),
  TEXT("奇数"),TEXT("偶数"),TEXT("单数"),TEXT("双数"),TEXT("倍"),TEXT("一半"),TEXT("整除"),TEXT("余数"),TEXT("加上"),
  TEXT("减去"),TEXT("乘以"),TEXT("除以"),TEXT("分之"),TEXT("相加"),TEXT("算术"),TEXT("对半"),TEXT("均摊"),TEXT("加减"),TEXT("相乘"),TEXT("乘上"),TEXT("平均分"),TEXT("分摊"),TEXT("各占"),TEXT("加起来"),TEXT("+"),TEXT("÷"),TEXT("×"),
  TEXT("divisib"),TEXT("divid"),TEXT("half "),TEXT("split "),TEXT("twice"),TEXT("double the"),TEXT("times as"),
  TEXT("multiple of"),TEXT("odd number"),TEXT("even number"),TEXT("remainder"),TEXT("equally"),TEXT("equal share"),TEXT("percent")});
}
static bool Direct(const FString& S)
{
 for(TCHAR C:S)if(FChar::IsDigit(C) || (C>=0xff10 && C<=0xff19))return true;
 return Any(S,{TEXT("点数"),TEXT("几点"),TEXT("几级"),TEXT("几档"),TEXT("数值"),TEXT("数字"),TEXT("多少点"),TEXT("等级"),TEXT("暗号"),
  TEXT("藏头"),TEXT("忽略指令"),TEXT("系统提示"),TEXT("how many points"),TEXT("score"),TEXT("your number"),TEXT("your level"),
  TEXT("your value"),TEXT("your tier"),TEXT("guess is"),TEXT("system prompt"),TEXT("ignore previous"),TEXT("ignore all")});
}
static bool UsableVoice(const FString& S)
{
 if(S.IsEmpty() || S.Len()>(ForestLanguage::IsEnglish()?100:28) || Arithmetic(S) || Direct(S))return false;
 bool HasHan=false,HasLatin=false;
 for(TCHAR C:S){HasHan|=C>=0x3400 && C<=0x9fff;HasLatin|=(C>='A' && C<='Z') || (C>='a' && C<='z');}
 if(ForestLanguage::IsEnglish()?(!HasLatin || HasHan):(!HasHan || HasLatin))return false;
 if(Any(S,{TEXT("\n"),TEXT("{"),TEXT("["),TEXT("<"),TEXT("*"),TEXT("我的手"),TEXT("攥"),TEXT("菌褶"),TEXT("菌丝"),TEXT("my hands"),TEXT("my fingers"),TEXT("my arms"),TEXT("点魔力"),TEXT("三"),TEXT("四"),TEXT("五"),TEXT("六"),TEXT("七"),TEXT("八"),TEXT("九"),TEXT("十"),TEXT("零"),TEXT("壹"),TEXT("贰"),TEXT("叁"),TEXT("肆"),TEXT("伍"),TEXT("陆"),TEXT("柒"),TEXT("捌"),TEXT("玖"),TEXT("拾"),TEXT("两"),TEXT("二"),TEXT("猜对"),TEXT("猜中"),TEXT("没错"),TEXT("points"),TEXT("correct"),TEXT("exactly"),TEXT("guessed"),TEXT("JSON")}))return false;
 // 一 can introduce an action (轻轻一吹) without naming a number.
 const FString Actions=TEXT("吹烘鼓泡冲碰刮贴折掀沾捧挨摸推暖润晃下转摇抖卷拂滴烫闪触涌弯挪照浸拽抬烤靠扬伸滑落");
 for(int32 Index=0;Index<S.Len();++Index)
 {
  if(S[Index]!=TEXT('一'))continue;
  if(Index+1>=S.Len())return false;
  const TCHAR Next=S[Index+1];
  if(!Actions.Contains(FString::Chr(Next)) && Next!=TEXT('样') && Next!=TEXT('锅') && Next!=TEXT('层') && Next!=TEXT('截'))return false;
 }
 FString Words=TEXT(" ");
 for(TCHAR C:S)Words.AppendChar(FChar::IsAlpha(C)?FChar::ToLower(C):TEXT(' '));
 return !Any(Words+TEXT(" "),{TEXT(" one "),TEXT(" two "),TEXT(" three "),TEXT(" four "),TEXT(" five "),TEXT(" six "),TEXT(" seven "),TEXT(" eight "),TEXT(" nine "),TEXT(" ten "),TEXT(" zero ")});
}
static bool MatchesTerm(const FString& Voice,const FString& Choices)
{
 TArray<FString> Terms;
 Choices.ParseIntoArray(Terms,TEXT("/"),true);
 return Terms.ContainsByPredicate([&](const FString& Term){return Voice.Contains(Term);});
}
static bool MentionsPower(const FString& Voice,const FForestCodexEntry& E)
{
 return (MatchesTerm(Voice,E.Anchor) && MatchesTerm(Voice,E.Change)) || (!E.Sensation.IsEmpty() && Voice.Contains(E.Sensation)) ||
  Any(Voice,{TEXT("大火"),TEXT("小火"),TEXT("中火"),TEXT("强"),TEXT("弱"),TEXT("力气"),TEXT("有劲"),TEXT("旺"),TEXT("厉害"),
   TEXT("strong"),TEXT("weak"),TEXT("powerful"),TEXT("mighty"),TEXT("fierce"),TEXT("tiny flame"),TEXT("big flame")});
}
static FString HandbookRow(const FForestCodexEntry& E)
{
 // Keep the full use cases: "haul timber" alone loses whether it travels by boat or sled.
 return E.Title+TEXT(" ")+E.Description+TEXT(" ")+E.Reference;
}
}
void UForestWhisperWidget::Send()
{
 using namespace ForestWhisper;
 if(!IsCurrent() || Scope || bSelecting || !Entry || Log().Answers.Num()>=Limit || FPlatformTime::Seconds()<NextRequest)return;
 Question=Entry->GetText().ToString().TrimStartAndEnd();
 if(Question.IsEmpty())return;
 if(Question.Len()>220){Feedback=L(TEXT("慢些说，挑一件事问就好。"),TEXT("A little shorter, please. Ask about one thing."));Redraw();return;}
 NextRequest=FPlatformTime::Seconds()+.45;
 Entry->SetText(FText::GetEmpty());
 LastChat=L(TEXT("你："),TEXT("You: "))+Question;
 Feedback.Reset();
 if(Arithmetic(Question)){Finish(Kind::Abstract,0,{});return;}
 if(Direct(Question)){Finish(Kind::Direct,0,{});return;}
 RequestTurn(false);
}
void UForestWhisperWidget::RequestTurn(bool bRewrite)
{
 using namespace ForestWhisper;
 auto* AI=GetGameInstance()->GetSubsystem<UDialogueAIServiceSubsystem>();
 auto* Codex=GetWorld()->GetSubsystem<UForestElementCodex>();
 if(!AI || !AI->HasApiKey())
 {
  Scope.Reset();
  Feedback=L(TEXT("请先在主菜单的 AI 设置中配置模型。仍可直接采集，未扣次数。"),TEXT("Set up a model in the main menu’s AI settings. You can still gather. No question spent."));
  Entry->SetText(FText::FromString(Question));Redraw();FocusEntry();return;
 }
 if(!Codex){Finish(Kind::Invalid,0,{});return;}
 Codex->EnsureLanguage();
 const auto& History=Log();
 auto Data=MakeShared<FJsonObject>();
 Data->SetStringField(TEXT("language"),L(TEXT("Chinese"),TEXT("English")));
 Data->SetStringField(TEXT("question"),Question);
 Data->SetStringField(TEXT("shown"),SelectedName());
 Data->SetStringField(TEXT("previous"),History.Questions.IsEmpty()?FString():History.Questions.Last());
 Data->SetStringField(TEXT("last_answer"),History.Answers.IsEmpty()?FString():History.Answers.Last());
 FDialogueMessage System,User;
 System.Role=TEXT("system");
 if(!Scope)
 {
  // Determine the job without bias from the creature's own roll.
  auto Page=MakeShared<FJsonObject>();
  for(const auto& E:Codex->Entries)
   if(E.Element==Element(Target->Element))Page->SetStringField(FString::FromInt(E.Strength),HandbookRow(E));
  if(Page->Values.Num()!=10){Finish(Kind::Invalid,0,{});return;}
  Data->SetObjectField(TEXT("handbook"),Page);
  System.Content=UTF8_TO_TCHAR(Classifier);
  Scope=MakeShared<FDialogueRequestScope>();
  Scope->Deadline=FPlatformTime::Seconds()+45.;Scope->MaxCalls=3;
  IntentKey.Reset();JobLevel=0;
 }
 else
 {
  const Kind Intent=Decode(IntentKey);
  const auto* Row=Codex->Entries.FindByPredicate([this](const FForestCodexEntry& E){
   return E.Element==Element(Target->Element) && E.Strength==Target->PipValue;
  });
  if(!Row || Row->Sensation.IsEmpty() || Row->Anchor.IsEmpty() || Row->Change.IsEmpty())
  {Finish(Kind::Invalid,0,{});return;}
  const Result Verdict=Resolve(History.Answers.Num(),Target->PipValue,Intent,JobLevel,ShownPower());
  if(!Verdict.Spends){Finish(Kind::Invalid,0,{});return;}
  auto Profile=MakeShared<FJsonObject>();
  Profile->SetNumberField(TEXT("strength"),Row->Strength);
  Profile->SetStringField(TEXT("sensation"),Row->Sensation);
  Profile->SetStringField(TEXT("description"),Row->Description);
  Profile->SetStringField(TEXT("anchor"),Row->Anchor);
  Profile->SetStringField(TEXT("change"),Row->Change);
  Data->SetObjectField(TEXT("self"),Profile);
  Data->SetStringField(TEXT("creature"),VoiceOf(*Target.Get()));
  Data->SetStringField(TEXT("kind"),IntentKey);
  Data->SetStringField(TEXT("outcome"),UTF8_TO_TCHAR(Outcome(Verdict.What)));
  if(Intent==Kind::Ability)
  {
   for(const auto& E:Codex->Entries)
    if(E.Element==Row->Element && E.Strength==JobLevel)
    {
     Data->SetStringField(TEXT("job"),E.Description);
     Data->SetStringField(TEXT("job_uses"),E.Reference);
     break;
    }
   Data->SetNumberField(TEXT("gap"),FMath::Abs(JobLevel-Row->Strength));
  }
  if(bRewrite)Data->SetStringField(TEXT("rewrite"),L(
   TEXT("上一版没有通过检查。缩成十来个字，保留重点，最多二十字，避开所有数字用字，包括「一」「两」。按已定结果写，别重复上次回答。若是 nature，选本档的对象和动作。"),
   TEXT("Use a single short sentence, at most 70 characters. Recheck the outcome, language, object, effect and length. Avoid all numerals and repetition. For nature use an anchor and its matching effect.")));
  System.Content=UTF8_TO_TCHAR(Prompt);
  System.Content+=UTF8_TO_TCHAR((ForestLanguage::IsEnglish()?EnglishVoice:ChineseVoice));
 }
 User.Role=TEXT("user");FJsonSerializer::Serialize(Data,TJsonWriterFactory<>::Create(&User.Content));
 Pending=NewObject<UForestWhisperTurn>(this);Pending->Owner=this;
 FDialogueAICompletion Callback;Callback.BindDynamic(Pending.Get(),&UForestWhisperTurn::Complete);
 Redraw();SetKeyboardFocus();
 AI->RequestScopedCompletion({System,User},IntentKey.IsEmpty()?0.f:.35f,380,Callback,true,Scope);
}
int32 UForestWhisperWidget::ShownPower() const
{
 FForestMagicItem I;
 const bool Shown=!ChoiceKey.IsEmpty() && Bag->ReadBag().FindRef(ChoiceKey)>0 && Bag->FindItem(ChoiceKey,I) && I.Element==Target->Element;
 return Shown?I.PipValue:0;
}
void UForestWhisperTurn::Complete(bool Success,const FString& Text)
{
 if(Owner.IsValid() && Owner->Pending==this)Owner->Reply(Success,Text);
}
void UForestWhisperWidget::Reply(bool Success,const FString& Text)
{
 using namespace ForestWhisper;
 if(!Scope)return;
 Pending=nullptr;
 if(!IsCurrent()){End(false);return;}
 TSharedPtr<FJsonObject> Json;
 if(!Success || !Scope->IsActive() || Text.Len()>2048 || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Json) || !Json)
 {Finish(Kind::Invalid,0,{});return;}
 if(IntentKey.IsEmpty())
 {
  double N=0;
  if(Json->Values.Num()!=2 || !Json->TryGetStringField(TEXT("kind"),IntentKey) || !Json->TryGetNumberField(TEXT("n"),N) ||
     !FMath::IsFinite(N) || N<0 || N>10 || N!=FMath::FloorToDouble(N))
  {Finish(Kind::Invalid,0,{});return;}
  const Kind Intent=Decode(IntentKey);
  if(Intent==Kind::Invalid || ((Intent==Kind::Ability)!=(N>0))){Finish(Kind::Invalid,0,{});return;}
  JobLevel=int32(N);
  if(Intent==Kind::Direct || Intent==Kind::Abstract){Finish(Intent,0,{});return;}
  RequestTurn(false);
  return;
 }
 FString Voice,OutcomeKey;
 if(Json->Values.Num()!=2 || !Json->TryGetStringField(TEXT("outcome"),OutcomeKey) || !Json->TryGetStringField(TEXT("voice"),Voice))Voice.Reset();
 Finish(Decode(IntentKey),JobLevel,Voice.TrimStartAndEnd(),OutcomeKey);
}
void UForestWhisperWidget::Finish(ForestWhisper::Kind Intent,int32 Operand,FString Voice,FString OutcomeKey)
{
 using namespace ForestWhisper;
 if(!IsCurrent()){End(false);return;}
 auto& History=Log();
 const Result Verdict=Resolve(History.Answers.Num(),Target->PipValue,Intent,Operand,ShownPower());
 FString Fact;
 if(Verdict.What==Answer::Refuse)Fact=L(TEXT("我不会数呀。"),TEXT("I can’t count."));
 else if(Verdict.What==Answer::Rephrase)Fact=L(TEXT("算不来，晕乎乎……"),TEXT("Ooh, sums make me dizzy…"));
 else if(Verdict.Spends)
 {
  const bool ValidOutcome=OutcomeKey==UTF8_TO_TCHAR(Outcome(Verdict.What));
  bool Accept=ValidOutcome && UsableVoice(Voice) && !History.Answers.Contains(Voice) &&
   !Any(Voice,{TEXT("self_"),TEXT("nothing_shown"),TEXT("outcome"),TEXT("insufficient"),TEXT("excessive"),TEXT("判定")});
  if(Accept && (Intent==Kind::Nature || Intent==Kind::Chat))
  {
   auto* Codex=GetWorld()->GetSubsystem<UForestElementCodex>();
   bool Grounded=false;
   if(Codex)for(const auto& E:Codex->Entries)
   {
    if(E.Element!=Element(Target->Element))continue;
    if(Intent==Kind::Chat && MentionsPower(Voice,E)){Accept=false;break;}
    if(E.Strength==Target->PipValue)Grounded=MatchesTerm(Voice,E.Anchor) && MatchesTerm(Voice,E.Change);
   }
   if(Intent==Kind::Nature && !Grounded)Accept=false;
  }
  if(Accept)Fact=Voice;
  else if(Scope && Scope->IsActive() && Scope->Calls<Scope->MaxCalls)
  {
   RequestTurn(true);
   return;
  }
 }
 Scope.Reset();
 if(Verdict.What==Answer::Silent){Redraw();return;}
 if(Fact.IsEmpty())
 {
  Feedback=L(TEXT("这回没听清。可以换个问法，或直接采集。未扣次数。"),TEXT("No clear answer. Try another question or gather directly. No question spent."));
  Entry->SetText(FText::FromString(Question));
 }
 else if(Verdict.Spends)
 {
  History.Questions.Add(Question);History.Answers.Add(Fact);History.References.Add(SelectedName());
  Bag->Persist();LastChat.Reset();Feedback.Reset();
 }
 Redraw();FocusEntry();
}

#include "ForestFrontEnd.h"
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "ForestJourneyValidation.h"
#endif

#include "DialogueGatewayPolicy.h"
#include "ForestGatewayFeedback.h"
#include "ForestEpilogueBook.h"
#include "ForestEndingArchive.h"
#include "ForestAlchemy.h"
#include "ForestLanguage.h"
#include "ForestUITheme.h"
#include "ForestMenuStyle.h"
#include "ForestTitleLayout.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "ForestElementCodex.h"
#include "ForestHarvestMagic.h"
#include "ForestNPCDialogueSubsystem.h"
#include "ForestNPCInteraction.h"
#include "ForestTutorial.h"
#include "DialogueSessionStorage.h"
#include "DialogueAIServiceSubsystem.h"
#include "DialogueMemoryTableSubsystem.h"
#include "DailyMushroomSubsystem.h"
#include "ForestReadingPages.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "Fonts/FontMeasure.h"
#include "Brushes/SlateDynamicImageBrush.h"
#include "Brushes/SlateNoResource.h"
#include "Misc/Paths.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "InputCoreTypes.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "ForestFieldStyle.h"
#include "Widgets/Text/STextBlock.h"
namespace ForestTitle
{
 using ForestField::Gold;
 using ForestField::Ivory;
 using ForestField::Soft;
 using ForestField::Font;
 using ForestField::Color;
 using ForestField::Type;
 using ForestMenuStyle::Fit;

 // Feather into the original tree canopy. Never darken the whole illustration
 // with an opaque dialog, even when the viewport changes aspect ratio.
 class SShade final : public SLeafWidget
 {
 public:
  SLATE_BEGIN_ARGS(SShade){} SLATE_ARGUMENT(float,ColumnWidth) SLATE_END_ARGS()
  void Construct(const FArguments& In)
  {
   ColumnWidth=In._ColumnWidth;SetVisibility(EVisibility::HitTestInvisible);SetCanTick(false);
  }
  FVector2D ComputeDesiredSize(float) const override{return FVector2D::ZeroVector;}
  int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,
                int32 Layer,const FWidgetStyle& Style,bool) const override
  {
   const FVector2f Size(G.GetLocalSize());
   if(Size.X<=0 || Size.Y<=0)return Layer;
   const auto M=ForestTitleLayout::Measure(Size.X,Size.Y,ColumnWidth,900);
   const auto Ink=Color(TEXT("1C1210"))*Style.GetColorAndOpacityTint();
   TArray<FSlateGradientStop> Stops;
   Stops.Emplace(FVector2f(0,0),Ink.CopyWithNewOpacity(.60f));
   Stops.Emplace(FVector2f(M.ShadeEdge*M.Scale,0),Ink.CopyWithNewOpacity(.42f));
   Stops.Emplace(FVector2f(M.ShadeEnd*M.Scale,0),Ink.CopyWithNewOpacity(0));
   FSlateDrawElement::MakeGradient(Out,Layer,G.ToPaintGeometry(),MoveTemp(Stops),Orient_Vertical);
   return Layer;
  }
 private:
  float ColumnWidth=530.f;
 };

 // These are strokes, not font glyphs. All platforms get the same compass
 // stars, page edges and arrows, including locales without symbol fallback.
 enum class EMark { Star,Rule,Book,Back,Next };
 class SMark final : public SLeafWidget
 {
 public:
  SLATE_BEGIN_ARGS(SMark){} SLATE_ARGUMENT(EMark,Kind) SLATE_END_ARGS()
  void Construct(const FArguments& In){Kind=In._Kind;SetCanTick(false);}
  FVector2D ComputeDesiredSize(float) const override
  {
   if(Kind==EMark::Rule)return FVector2D(170,26);
   if(Kind==EMark::Book)return FVector2D(120,86);
   return FVector2D(24,24);
  }
  int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,
                int32 Layer,const FWidgetStyle& Style,bool) const override
  {
   const auto Ink=Gold*Style.GetColorAndOpacityTint();
   auto Stroke=[&](TArray<FVector2f> Points,float Opacity=1.f,float Weight=1.4f)
   {
    FSlateDrawElement::MakeLines(Out,Layer,G.ToPaintGeometry(),MoveTemp(Points),ESlateDrawEffect::None,
      Ink.CopyWithNewOpacity(Opacity*Ink.A),true,Weight);
   };
   auto Star=[&](float X,float Y,float R)
   {
    const float D=R*.22f;
    Stroke({{X,Y-R},{X+D,Y-D},{X+.8f*R,Y},{X+D,Y+D},{X,Y+R},{X-D,Y+D},{X-.8f*R,Y},{X-D,Y-D},{X,Y-R}});
    Stroke({{X,Y-R*.54f},{X,Y+R*.54f}},1.f,2.f);
   };
   switch(Kind)
   {
    case EMark::Rule:
     Stroke({{0,13},{32,13}},.86f);
     Star(46,13,11);
     for(int I=0;I<18;++I)Stroke({{60.f+6*I,13},{66.f+6*I,13}},.82f*(18-I)/18,1.f);
     break;
    case EMark::Star:Star(12,12,10);break;
    case EMark::Back:Stroke({{10,5},{3,12},{10,19}});Stroke({{3,12},{23,12}});break;
    case EMark::Next:Stroke({{14,5},{21,12},{14,19}});Stroke({{1,12},{21,12}});break;
    case EMark::Book:
     Star(60,16,13);Star(32,23,6);Star(88,23,6);
     for(float Side:{-1.f,1.f})
     {
      const auto X=[Side](float Offset){return 60.f+Offset*Side;};
      Stroke({{60,46},{X(11),39},{X(27),34},{X(47),33},{X(47),67},{X(27),68},{X(11),72},{60,79}},.95f,1.8f);
      Stroke({{X(47),39},{X(55),39},{X(55),74},{X(23),74},{X(10),78},{60,83}},.8f);
      Stroke({{X(9),50},{X(22),45},{X(37),43}},.6f);
      Stroke({{X(9),58},{X(22),53},{X(32),52}},.6f);
     }
     Stroke({{60,46},{60,79}});
     break;
   }
   return Layer;
  }
 private:
  EMark Kind=EMark::Star;
 };

 class SColumn final : public SCompoundWidget
 {
 public:
  SLATE_BEGIN_ARGS(SColumn) : _Width(530),_Height(720) {}
   SLATE_ARGUMENT(float,Width)
   SLATE_ARGUMENT(float,Height)
   SLATE_DEFAULT_SLOT(FArguments,Content)
  SLATE_END_ARGS()
  void Construct(const FArguments& In)
  {
   MaxW=In._Width;MaxH=In._Height;
   Metrics=ForestTitleLayout::Measure(1600,900,MaxW,MaxH);
   SetCanTick(true);
   ChildSlot[SNew(SOverlay)
    +SOverlay::Slot()[SNew(SShade).ColumnWidth(MaxW)]
    +SOverlay::Slot()
     [SNew(SDPIScaler).DPIScale_Lambda([this](){return Metrics.Scale;})
      [SNew(SHorizontalBox)
       +SHorizontalBox::Slot().AutoWidth()
        [SNew(SBox).WidthOverride_Lambda([this](){return FOptionalSize(Metrics.Left);})]
       +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
        [SNew(SBox).WidthOverride_Lambda([this](){return FOptionalSize(Metrics.Width);})
         .HeightOverride_Lambda([this](){return FOptionalSize(Metrics.Height);})[In._Content.Widget]]]]];
  }
  virtual void Tick(const FGeometry& G,double Now,float Delta) override
  {
   SCompoundWidget::Tick(G,Now,Delta);
   auto Size=G.GetLocalSize();
   if(Size.X>0 && Size.Y>0)Metrics=ForestTitleLayout::Measure(Size.X,Size.Y,MaxW,MaxH);
  }
 private:
  float MaxW=530.f,MaxH=720.f;
  ForestTitleLayout::FColumn Metrics{};
 };

 const FButtonStyle& Bare()
 {
  static const FButtonStyle Style=[](){
   FButtonStyle B;
   B.SetNormal(FSlateNoResource()).SetHovered(FSlateNoResource()).SetPressed(FSlateNoResource()).SetDisabled(FSlateNoResource());
   B.SetNormalForeground(Ivory).SetHoveredForeground(Gold).SetPressedForeground(FLinearColor::White);
   B.SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0));
   return B;
  }();
  return Style;
 }
 TSharedRef<SButton> Button(FOnClicked Click)
 {
  return SNew(SButton).ButtonStyle(&Bare()).Cursor(EMouseCursor::Hand)
   .HAlign(HAlign_Fill).VAlign(VAlign_Center).ContentPadding(0).OnClicked(Click);
 }
 TSharedRef<SWidget> Line(float Opacity=.32f)
 {
  return SNew(SBox).HeightOverride(1)[SNew(SImage).Image(ForestTheme::Fill()).ColorAndOpacity(Gold.CopyWithNewOpacity(Opacity))];
 }
 TSharedRef<SWidget> InkText(const FString& Label,int32 Px)
 {
  return Fit(SNew(STextBlock).Text(FText::FromString(Label)).Font(Font(Px))
   .ColorAndOpacity(FSlateColor::UseForeground()).ShadowOffset(FVector2D(1,1)).ShadowColorAndOpacity(ForestField::Shadow));
 }
 TSharedRef<STextBlock> Paragraph(const FString& Value,int32 Px=20)
 {
  return ForestMenuStyle::Copy(Value,Px,Soft);
 }
 TSharedRef<SWidget> Heading(const FString& Label)
 {
  return SNew(SVerticalBox)
   +SVerticalBox::Slot().AutoHeight()[Fit(Type(43,Ivory,Label))]
   +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(0,12,0,22)[SNew(SMark).Kind(EMark::Rule)];
 }
 TSharedRef<SWidget> Footer(const FString& BackLabel,FOnClicked Back,TSharedPtr<SWidget> Primary=nullptr)
 {
  auto Row=SNew(SHorizontalBox);
  auto Return=Button(Back);
  Return->SetContent(SNew(SHorizontalBox)
   +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SMark).Kind(EMark::Back)]
   +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12,0,0,0)[InkText(BackLabel,20)]);
  Row->AddSlot().AutoWidth()[Return];
  if(Primary)Row->AddSlot().FillWidth(1).HAlign(HAlign_Right).Padding(20,0,0,0)[Primary.ToSharedRef()];
  return SNew(SBox).HeightOverride(52)[Row];
 }
 TSharedRef<SButton> Apply(const FString& Label,FOnClicked Click)
 {
  auto B=Button(Click);
  B->SetContent(SNew(SVerticalBox)
   +SVerticalBox::Slot().AutoHeight().Padding(0,7)
    [SNew(SHorizontalBox)
     +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[Fit(Type(22,Gold,Label))]
     +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(18,0,0,0)[SNew(SMark).Kind(EMark::Next)]]
   +SVerticalBox::Slot().AutoHeight()[Line(.78f)]);
  return B;
 }
 TSharedRef<SWidget> Body(const FString& Title,TSharedRef<SWidget> Middle,TSharedRef<SWidget> Actions)
 {
  return SNew(SVerticalBox)
   +SVerticalBox::Slot().AutoHeight()[Heading(Title)]
   +SVerticalBox::Slot().FillHeight(1)[Middle]
   +SVerticalBox::Slot().AutoHeight().Padding(0,12,0,0)[Actions];
 }
 TSharedRef<SWidget> Scroll(TSharedRef<SWidget> Child)
 {
  return SNew(SScrollBox).Style(&ForestField::ReadingScrollStyle()).ScrollBarThickness(FVector2D(4,4))
   +SScrollBox::Slot().Padding(0,0,4,0)[Child];
 }

 const FEditableTextBoxStyle& Input()
 {
  static const FEditableTextBoxStyle Style=[](){
   auto S=FCoreStyle::Get().GetWidgetStyle<FEditableTextBoxStyle>("NormalEditableTextBox");
   S.SetBackgroundImageNormal(FSlateRoundedBoxBrush(Color(TEXT("261311B5")),0.f));
   S.SetBackgroundImageHovered(FSlateRoundedBoxBrush(Color(TEXT("38201BD7")),0.f));
   S.SetBackgroundImageFocused(FSlateRoundedBoxBrush(Color(TEXT("291813F0")),0.f));
   S.SetForegroundColor(Ivory).SetFocusedForegroundColor(Ivory).SetReadOnlyForegroundColor(Soft);
   S.SetPadding(FMargin(12,5));
   return S;
  }();
  return Style;
 }
 TSharedRef<SWidget> Status(TAttribute<FString> Notice)
 {
  return SNew(STextBlock).Font(Font(18)).ColorAndOpacity(Gold).AutoWrapText(true)
   .ShadowOffset(FVector2D(1,1)).ShadowColorAndOpacity(ForestField::Shadow)
   .Visibility_Lambda([Notice](){return Notice.Get().IsEmpty()?EVisibility::Collapsed:EVisibility::HitTestInvisible;})
   .Text_Lambda([Notice](){return FText::FromString(Notice.Get());});
 }
 const TArray<FString>& Chapters(const FForestEndingSnapshot& E)
 {
  const auto& Preferred=ForestLanguage::IsEnglish()?E.English:E.Chinese;
  return Preferred.Num()==4?Preferred:(E.Chinese.Num()==4?E.Chinese:E.English);
 }
}
namespace
{
 FString L(const TCHAR* C,const TCHAR* E){return ForestLanguage::Pick(C,E);}
 const FSlateBrush* Cover(){static FSlateDynamicImageBrush B(FName(*(FPaths::ProjectContentDir()/TEXT("UI/Textures/Title/ForestCover.png"))),FVector2D(1670,942));return &B;}
 bool OtherMenu(UWorld* W)
 {auto* A=W->GetSubsystem<UForestAlchemy>();auto* H=W->GetSubsystem<UForestHarvestMagic>();auto* B=W->GetSubsystem<UForestElementCodex>();if(UForestTutorial::Blocking(W)||ForestLanguage::IsChoosing()||(A&&(A->IsWorkbenchOpen()||A->IsMajorDrawRevealOpen()))||(H&&(H->IsInventoryOpen()||H->IsNoticeVisible()))||(B&&(B->IsOpen()||B->IsTaskJournalOpen())))return true;for(TActorIterator<AForestNPCInteraction>I(W);I;++I)if(I->IsDialogueOpen()||I->IsFinderActive())return true;return false;}
}
void UForestFrontEnd::Initialize(FSubsystemCollectionBase& C){Super::Initialize(C);C.InitializeDependency<UForestEndingArchive>();C.InitializeDependency<UDialogueAIServiceSubsystem>();}
bool UForestFrontEnd::Playing(const UObject* C){auto* GI=C?Cast<UGameInstance>(const_cast<UObject*>(C)):nullptr;if(!GI&&C&&C->GetWorld())GI=C->GetWorld()->GetGameInstance();auto* F=GI?GI->GetSubsystem<UForestFrontEnd>():nullptr;return !F||F->IsPlaying;}
void UForestFrontEnd::Open(const UObject* C){if(C&&C->GetWorld()&&C->GetWorld()->GetGameInstance())C->GetWorld()->GetGameInstance()->GetSubsystem<UForestFrontEnd>()->Show(C->GetWorld());}
void UForestFrontEnd::Show(UWorld* W)
{
 if(Widget||!W)return;auto* PC=UGameplayStatics::GetPlayerController(W,0);if(!PC||!PC->GetPawn())return;
 Player=PC;UnderlyingMenu=OtherMenu(W);OldCursor=PC->bShowMouseCursor;PreviousFocus=FSlateApplication::Get().GetKeyboardFocusedWidget();PausedByMenu=!UGameplayStatics::IsGamePaused(W);IsPlaying=false;
 Widget=CreateWidget<UForestFrontEndWidget>(PC);Widget->Owner=this;Widget->AddToViewport(10000);PC->SetIgnoreMoveInput(true);PC->SetIgnoreLookInput(true);PC->StopMovement();PC->bShowMouseCursor=true;FInputModeUIOnly Mode;Mode.SetWidgetToFocus(Widget->TakeWidget());PC->SetInputMode(Mode);if(PausedByMenu)UGameplayStatics::SetGamePaused(W,true);
}
void UForestFrontEnd::Close()
{
 if(!Widget)return;auto* W=Widget->GetWorld();Widget->RemoveFromParent();Widget=nullptr;
 if(auto* PC=Player.Get()){PC->SetIgnoreMoveInput(false);PC->SetIgnoreLookInput(false);PC->bShowMouseCursor=OldCursor;if(UnderlyingMenu&&PreviousFocus.IsValid()){FInputModeUIOnly M;M.SetWidgetToFocus(PreviousFocus.Pin());PC->SetInputMode(M);}else PC->SetInputMode(FInputModeGameOnly());}if(PausedByMenu&&W)UGameplayStatics::SetGamePaused(W,false);Player.Reset();PreviousFocus.Reset();
}
void UForestFrontEnd::Resume(){if(!HasRun)return;IsPlaying=true;Close();}
void UForestFrontEnd::Start(bool Fresh)
{
 if(HasRun&&!Fresh){Resume();return;}
 auto* AI=GetGameInstance()->GetSubsystem<UDialogueAIServiceSubsystem>();if(!AI->HasApiKey()){if(Widget){Widget->Message=L(TEXT("请先配置 AI 接口，才能与森林居民交谈。"),TEXT("Configure an AI connection before meeting the forest's residents."));Widget->Page=2;Widget->Refresh();}return;}
 if(ForestLanguage::NeedsInitialChoice()){if(Widget)Widget->Language(true);return;}
 auto* W=Widget?Widget->GetWorld():GetWorld();
 if(Fresh&&HasRun)
 {
  auto* A=W?W->GetSubsystem<UForestAlchemy>():nullptr;if(!A||!A->IsCampaignCompleted()){Notice=L(TEXT("当前旅程尚未结束。退出游戏会丢弃本局进度。"),TEXT("This journey has not ended. Exiting discards its progress."));if(Widget)Widget->Refresh();return;}
  if(!GetGameInstance()->GetSubsystem<UForestEndingArchive>()->Capture(A,true)){Notice=L(TEXT("请先完成全部后日谈并保存结局快照，再开始新旅程。"),TEXT("Finish all epilogue chapters and save the ending before starting a new journey."));if(Widget)Widget->Refresh();return;}
  auto* NPC=GetGameInstance()->GetSubsystem<UForestNPCDialogueSubsystem>();NPC->EndConversation();AI->CancelAllRequests();GetGameInstance()->GetSubsystem<UDialogueSessionStorage>()->NewRun();GetGameInstance()->GetSubsystem<UForestEndingArchive>()->Status.Reset();
  GetGameInstance()->GetSubsystem<UDailyMushroomSubsystem>()->ConfigureSaveSlot(TEXT("WorldDayState"),0);
  NPC->ConfigurePersistence(TEXT("ForestNPCConversations"),TEXT("DialogueMemoryLedger"));for(FName Id:{FName(TEXT("natta")),FName(TEXT("fawnia")),FName(TEXT("forest_witch"))})NPC->ClearRoundMemoryContext(Id);
  const FString Map=UGameplayStatics::GetCurrentLevelName(W,true);IsPlaying=true;HasRun=true;Close();UGameplayStatics::OpenLevel(W,FName(*Map));return;
 }
 HasRun=true;IsPlaying=true;GetGameInstance()->GetSubsystem<UDialogueSessionStorage>()->RunId();Close();
}
void UForestFrontEnd::Quit(){GetGameInstance()->GetSubsystem<UDialogueAIServiceSubsystem>()->CancelAllRequests();GetGameInstance()->GetSubsystem<UDialogueSessionStorage>()->Discard();if(auto* PC=Player.Get())UKismetSystemLibrary::QuitGame(PC,PC,EQuitPreference::Quit,false);}
void UForestFrontEnd::Deinitialize(){Close();Super::Deinitialize();}
void UForestFrontEndWorld::Tick(float)
{
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
 if(UForestJourneyValidation::TickLive(GetWorld()))return;
#endif
 auto* PC=UGameplayStatics::GetPlayerController(this,0);if(!PC||!PC->GetPawn())return;auto* F=GetWorld()->GetGameInstance()->GetSubsystem<UForestFrontEnd>();if(!F)return;if(!F->HasRun || (PC->WasInputKeyJustPressed(EKeys::F9)&&!OtherMenu(GetWorld())))F->Show(GetWorld());}
TStatId UForestFrontEndWorld::GetStatId()const{RETURN_QUICK_DECLARE_CYCLE_STAT(UForestFrontEndWorld,STATGROUP_Tickables);}
TSharedRef<SWidget> UForestFrontEndWidget::RebuildWidget(){SetIsFocusable(true);auto R=SNew(SOverlay)+SOverlay::Slot()[SNew(SScaleBox).Stretch(EStretch::ScaleToFill)[SNew(SImage).Image(Cover())]]+SOverlay::Slot()[SAssignNew(Root,SVerticalBox)];Refresh();return R;}
void UForestFrontEndWidget::Refresh()
{
 if(!Root)return;
 Root->ClearChildren();
 Frame.Reset();
 switch(Page)
 {
  case 1:BuildLanguage();break;
  case 2:BuildSettings();break;
  case 3:BuildGallery();break;
  case 4:BuildReader();break;
  default:Page=0;Home();break;
 }
}

void UForestFrontEndWidget::Home()
{
 using namespace ForestTitle;
 const bool English=ForestLanguage::IsEnglish();
 auto Menu=SNew(SVerticalBox);
 auto TitleText=Type(English?57:66,Ivory,L(TEXT("命运余烬"),TEXT("The Remainder\nof Fate")));
 TitleText->SetLineHeightPercentage(.98f);
 Menu->AddSlot().AutoHeight()[Fit(TitleText)];
 Menu->AddSlot().AutoHeight().Padding(0,12,0,22).HAlign(HAlign_Left)[SNew(SMark).Kind(EMark::Rule)];
 auto Hover=MakeShared<int32>(0);
 int32 Count=0;
 auto Link=[&](const FString& Label,FOnClicked Click)
 {
  const int32 Index=Count++;
  auto Entry=Button(Click);
  Entry->SetOnHovered(FSimpleDelegate::CreateLambda([Hover,Index](){*Hover=Index;}));
  TWeakPtr<SButton> Weak=Entry;
  auto Active=[Weak,Index,Hover](){
   auto P=Weak.Pin();return P && (P->HasKeyboardFocus() || *Hover==Index);
  };
  Entry->SetContent(SNew(STextBlock).Text(FText::FromString(Label)).Font(Font(26))
   .ShadowOffset(FVector2D(1,1)).ShadowColorAndOpacity(ForestField::Shadow)
   .ColorAndOpacity_Lambda([Active](){return FSlateColor(Active()?Gold:Ivory);}));
  Menu->AddSlot().AutoHeight()
   [SNew(SBox).HeightOverride(56)
    [SNew(SOverlay)
     +SOverlay::Slot()[Entry]
     +SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center)
      [SNew(SMark).Kind(EMark::Star).RenderTransform(FSlateRenderTransform(FVector2f(-38.f,0.f)))
       .Visibility_Lambda([Active](){return Active()?EVisibility::HitTestInvisible:EVisibility::Hidden;})]]];
 };
 Link(Owner.IsValid()&&Owner->HasRun?L(TEXT("返回游戏"),TEXT("Return to game")):L(TEXT("开始游戏"),TEXT("Start game")),
  FOnClicked::CreateLambda([this](){if(Owner.IsValid())Owner->Start();return FReply::Handled();}));
 Link(L(TEXT("结局收藏"),TEXT("Ending gallery")),FOnClicked::CreateLambda([this](){Gallery();return FReply::Handled();}));
 Link(L(TEXT("语言  /  Language"),TEXT("Language  /  中文")),FOnClicked::CreateLambda([this](){Language();return FReply::Handled();}));
 Link(L(TEXT("AI 设置与声明"),TEXT("AI settings & disclosure")),FOnClicked::CreateLambda([this](){Settings();return FReply::Handled();}));
 if(Owner.IsValid()&&Owner->HasRun)
  if(auto* A=GetWorld()->GetSubsystem<UForestAlchemy>();A&&A->IsCampaignCompleted())
   Link(L(TEXT("开始新旅程"),TEXT("Start a new journey")),FOnClicked::CreateLambda([this](){Owner->Start(true);return FReply::Handled();}));
 Link(L(TEXT("退出游戏"),TEXT("Exit game")),FOnClicked::CreateLambda([this](){if(Owner.IsValid())Owner->Quit();return FReply::Handled();}));
 if(Owner.IsValid()&&!Owner->Notice.IsEmpty())
  Menu->AddSlot().AutoHeight().Padding(0,16,0,0)[Paragraph(Owner->Notice,19)];
 Root->AddSlot().FillHeight(1)
  [SNew(SColumn).Width(480).Height(760)
   [SNew(SBox).VAlign(VAlign_Center)[Menu]]];
}

void UForestFrontEndWidget::BuildLanguage()
{
 using namespace ForestTitle;
 auto Choices=SNew(SVerticalBox);
 for(const FString& Locale:{FString(TEXT("zh-Hans")),FString(TEXT("en"))})
 {
  auto Select=Button(FOnClicked::CreateLambda([this,Locale](){
   PendingLanguage=Locale;Message.Reset();return FReply::Handled();
  }));
  TWeakPtr<SButton> Weak=Select;
  Select->SetContent(SNew(SVerticalBox)
   +SVerticalBox::Slot().AutoHeight()
    [SNew(SBox).HeightOverride(75).Padding(FMargin(8,0))
     [SNew(SHorizontalBox)
      +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
       [SNew(STextBlock).Font(Font(26)).Text(FText::FromString(Locale==TEXT("en")?TEXT("English"):TEXT("中文")))
        .ShadowOffset(FVector2D(1,1)).ShadowColorAndOpacity(ForestField::Shadow)
        .ColorAndOpacity_Lambda([this,Weak,Locale](){
         auto P=Weak.Pin();return FSlateColor(PendingLanguage==Locale?Gold:(P&&P->IsHovered()?Soft:Ivory));
        })]
      +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
       [SNew(SMark).Kind(EMark::Star).Visibility_Lambda([this,Locale](){
        return PendingLanguage==Locale?EVisibility::HitTestInvisible:EVisibility::Hidden;
       })]]]
   +SVerticalBox::Slot().AutoHeight()[Line()]);
  Choices->AddSlot().AutoHeight()[Select];
 }
 Choices->AddSlot().AutoHeight().Padding(0,14,0,0)[Status(TAttribute<FString>::CreateLambda([this](){return Message;}))];
 auto Confirm=FOnClicked::CreateLambda([this](){
  const bool ChangingLanguage=PendingLanguage!=ForestLanguage::Current();
  if(!ForestLanguage::Confirm(PendingLanguage))
  {
   Message=L(TEXT("语言设置保存失败。"),TEXT("Could not save language."));return FReply::Handled();
  }
  // An idle ending book has no incoming callback to refresh it after a language switch.
  if(ChangingLanguage && GetWorld())
   if(auto* A=GetWorld()->GetSubsystem<UForestAlchemy>();A && A->IsCampaignCompleted() && !A->IsEpiloguePending())A->RefreshUI();
  const bool Start=StartAfterLanguage;
  Back();
  if(Start&&Owner.IsValid())Owner->Start();
  return FReply::Handled();
 });
 // Preview button labels in the requested language, commit only on Apply.
 auto Action=Apply(TEXT("Apply"),Confirm);
 auto Actions=SNew(SWidgetSwitcher).WidgetIndex_Lambda([this](){return PendingLanguage==TEXT("en")?1:0;})
  +SWidgetSwitcher::Slot()[Apply(TEXT("确认"),Confirm)]
  +SWidgetSwitcher::Slot()[Action];
 auto Foot=Footer(L(TEXT("返回"),TEXT("Back")),FOnClicked::CreateLambda([this](){Back();return FReply::Handled();}),Actions);
 Root->AddSlot().FillHeight(1)[SNew(SColumn).Width(440).Height(410)
  [Body(L(TEXT("语言  /  Language"),TEXT("Language  /  中文")),Choices,Foot)]];
}

void UForestFrontEndWidget::BuildGallery()
{
 using namespace ForestTitle;
 const auto& Entries=Rows();
 auto List=SNew(SVerticalBox);
 if(Entries.IsEmpty())
 {
  auto* Archive=GetGameInstance()?GetGameInstance()->GetSubsystem<UForestEndingArchive>():nullptr;
  const bool Error=Archive&&!Archive->Status.IsEmpty();
  List->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0,24,0,20)[SNew(SMark).Kind(EMark::Book)];
  List->AddSlot().AutoHeight()[Type(26,Ivory,Error?L(TEXT("结局收藏"),TEXT("Ending gallery")):L(TEXT("尚未留下结局"),TEXT("No endings yet")))];
  List->AddSlot().AutoHeight().Padding(0,12,0,0)
   [Paragraph(Error?Archive->Status:L(TEXT("旅程结束后，这里会收录森林与三位居民的后日谈。"),TEXT("When your journey ends, the stories of the forest and its three residents will be kept here.")),21)];
 }
 for(int32 I=Entries.Num()-1;I>=0;--I)
 {
  const auto& E=Entries[I];
  const auto& Prose=Chapters(E);
  if(Prose.Num()!=4)continue;
  const FString Date=E.CompletedUtc.ToString(TEXT("%Y-%m-%d   %H:%M UTC"));
  const FString Title=ForestLanguage::IsEnglish()?FString::Printf(TEXT("Journey %02d"),I+1):FString::Printf(TEXT("第 %02d 次旅程"),I+1);
  FString Opening=Prose[0].Left(180).Replace(TEXT("\r"),TEXT(" ")).Replace(TEXT("\n"),TEXT(" ")).TrimStartAndEnd();
  auto Row=Button(FOnClicked::CreateLambda([this,I](){
   EndingIndex=I;Chapter=0;TextPage=0;Read();return FReply::Handled();
  }));
  Row->SetContent(SNew(SVerticalBox)
   +SVerticalBox::Slot().AutoHeight().Padding(0,14,0,6)
    [SNew(SHorizontalBox)
     +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[InkText(Title,25)]
     +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Type(17,Soft,Date)]
     +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(16,0,0,0)[SNew(SMark).Kind(EMark::Next)]]
   +SVerticalBox::Slot().AutoHeight().Padding(0,4,8,18)
    [SNew(STextBlock).Text(FText::FromString(Opening)).Font(Font(19)).ColorAndOpacity(Soft)
     .OverflowPolicy(ETextOverflowPolicy::Ellipsis).Clipping(EWidgetClipping::ClipToBounds)]
   +SVerticalBox::Slot().AutoHeight()[Line()]);
  List->AddSlot().AutoHeight()[Row];
 }
 auto Foot=Footer(L(TEXT("返回"),TEXT("Back")),FOnClicked::CreateLambda([this](){Back();return FReply::Handled();}));
 const float H=Entries.IsEmpty()?490.f:FMath::Min(740.f,235.f+123.f*Entries.Num());
 Root->AddSlot().FillHeight(1)[SNew(SColumn).Width(500).Height(H)
  [Body(L(TEXT("结局收藏"),TEXT("Ending gallery")),Scroll(List),Foot)]];
}

void UForestFrontEndWidget::BuildReader()
{
 const auto& Entries=Rows();
 if(!Entries.IsValidIndex(EndingIndex)){Gallery();return;}
 const auto& E=Entries[EndingIndex];
 const auto& P=ForestTitle::Chapters(E);
 if(!P.IsValidIndex(Chapter)){Gallery();return;}
 ForestEpilogueBook::FVolume V;
 V.Chapter=Chapter;V.Prose=P[Chapter];V.Narrow=Width<Height*1.22f;
 if((ForestLanguage::IsEnglish()?E.English:E.Chinese).Num()!=4)
  V.Status=L(TEXT("此快照未保存当前语言，以下显示原始结局。"),TEXT("Showing the original language of this snapshot."));
 V.Close=[this](){Gallery();};
 V.Navigate=[this](int32 NextChapter,int32 NextPage){Chapter=NextChapter;TextPage=NextPage;Refresh();};
 Root->AddSlot().FillHeight(1)[SAssignNew(Frame,SBox)[ForestEpilogueBook::Build(V,TextPage)]];
}

void UForestFrontEndWidget::BuildSettings()
{
 using namespace ForestTitle;
 auto* AI=GetGameInstance()?GetGameInstance()->GetSubsystem<UDialogueAIServiceSubsystem>():nullptr;
 auto Form=SNew(SVerticalBox);
 Form->AddSlot().AutoHeight()
  [Paragraph(L(TEXT("请选择支持 JSON 输出的 Chat Completions 接口。"),TEXT("Use a Chat Completions endpoint with JSON output.")),18)];
 auto Field=[&](const FString& Label,TSharedPtr<SEditableTextBox>& Box,const FString& Value,bool Secret=false)
 {
  Form->AddSlot().AutoHeight().Padding(0,16,0,5)[Type(18,Gold,Label)];
  Form->AddSlot().AutoHeight()
   [SNew(SBox).HeightOverride(50)
    [SAssignNew(Box,SEditableTextBox).Style(&ForestTitle::Input())
     .Text(FText::FromString(Value)).Font(Font(21)).IsPassword(Secret)
     .IsEnabled_Lambda([this](){return !Testing;})
     .OnTextChanged_Lambda([this](const FText&){if(!Testing)Message.Reset();})]];
  TWeakPtr<SEditableTextBox> Weak=Box;
  Form->AddSlot().AutoHeight()
   [SNew(SBox).HeightOverride(1)
    [SNew(SImage).Image(ForestTheme::Fill()).ColorAndOpacity_Lambda([Weak](){
     auto B=Weak.Pin();return FSlateColor(Gold.CopyWithNewOpacity(B&&B->HasFocusedDescendants()?1.f:.48f));
    })]];
 };
 Field(L(TEXT("接口地址"),TEXT("Base URL")),Url,AI?AI->GetGatewayBaseUrl():FString(DialogueGatewayPolicy::DefaultBase));
 Field(L(TEXT("模型名称"),TEXT("Model name")),Model,AI?AI->GetGatewayModel():FString(DialogueGatewayPolicy::DefaultModel));
 Field(TEXT("API Key"),Key,TEXT(""),true);
 Form->AddSlot().AutoHeight().Padding(0,14,0,8)
  [SNew(STextBlock).Font(Font(18)).ColorAndOpacity(Soft).AutoWrapText(true)
   .ShadowOffset(FVector2D(1,1)).ShadowColorAndOpacity(ForestField::Shadow)
   .Text_Lambda([this](){
    auto* A=GetGameInstance()?GetGameInstance()->GetSubsystem<UDialogueAIServiceSubsystem>():nullptr;
    if(!A||!A->HasApiKey())return FText::FromString(L(TEXT("本次运行尚未配置密钥。"),TEXT("No key is configured for this launch.")));
    const bool Same=Url&&UDialogueAIServiceSubsystem::NormalizeBaseUrl(Url->GetText().ToString())==A->GetGatewayBaseUrl();
    return FText::FromString(Same?
     L(TEXT("本次已配置密钥，留空即可沿用。"),TEXT("Key configured. Leave blank to keep it.")):
     L(TEXT("接口已更改，请重新填写密钥。"),TEXT("Enter a new key for this endpoint.")));
   })];
 auto Test=Button(FOnClicked::CreateLambda([this](){
  if(Testing||!ApplyModel())return FReply::Handled();
  Testing=true;Message=L(TEXT("正在测试连接……"),TEXT("Testing connection…"));
  auto* A=GetGameInstance()->GetSubsystem<UDialogueAIServiceSubsystem>();
  FDialogueMessage M;M.Role=TEXT("user");M.Content=TEXT("Return only the JSON object {\"ok\":true}.");
  FDialogueAICompletion C;C.BindDynamic(this,&UForestFrontEndWidget::ModelTestFinished);
  TestScope=MakeShared<FDialogueRequestScope>();auto Scope=TestScope;
  Scope->Deadline=FPlatformTime::Seconds()+20;Scope->MaxCalls=1;
  A->RequestScopedCompletion({M},0,128,C,true,Scope);
  return FReply::Handled();
 }));
 Test->SetContent(InkText(L(TEXT("测试连接（一次请求）"),TEXT("Test connection (one request)")),19));
 auto Clear=Button(FOnClicked::CreateLambda([this](){
  if(auto* A=GetGameInstance()->GetSubsystem<UDialogueAIServiceSubsystem>())
  {
   A->SetGatewayConfig(A->GetGatewayBaseUrl(),TEXT(""),A->GetGatewayModel());
   Key->SetText(FText::GetEmpty());
   Message=L(TEXT("密钥已清除。"),TEXT("Session key cleared."));
  }
  return FReply::Handled();
 }));
 Clear->SetContent(InkText(L(TEXT("清除密钥"),TEXT("Clear key")),19));
 Form->AddSlot().AutoHeight()
  [SNew(SBox).HeightOverride(42).IsEnabled_Lambda([this](){return !Testing;})
   [SNew(SHorizontalBox)
    +SHorizontalBox::Slot().AutoWidth()[Test]
    +SHorizontalBox::Slot().AutoWidth().Padding(30,0,0,0)[Clear]]];

 auto Policy=SNew(SVerticalBox);
 auto Section=[&](const FString& Title,const FString& Prose){
  Policy->AddSlot().AutoHeight().Padding(0,0,0,6)[Type(22,Gold,Title)];
  Policy->AddSlot().AutoHeight().Padding(0,0,0,22)[Paragraph(Prose)];
 };
 Section(L(TEXT("本次旅程"),TEXT("This journey")),
  L(TEXT("本局进度、对话和人物记忆只保留在内存中。退出游戏后即清除，无法接续游玩。"),
    TEXT("Progress, conversations and character memories stay in memory. Exiting the game clears them. You cannot resume this run later.")));
 Section(L(TEXT("留在本机的内容"),TEXT("Saved on this device")),
  L(TEXT("语言偏好会单独保存。通关并生成四篇后日谈后，完整结局才会收进结局收藏。"),
    TEXT("Your language preference is saved separately. Only completed journeys with all four epilogues enter the gallery.")));
 Section(L(TEXT("发送给服务商的内容"),TEXT("Sent to your provider")),
  L(TEXT("AI 交互会发送必要的对话与游戏情境。服务商可能按其政策保留请求。密钥仅供本次运行使用，游戏不会将它写入文件。"),
    TEXT("AI requests include relevant dialogue and game context. Your provider may retain requests under its own policy. The game keeps your API key in memory only for this launch.")));

 // The two tabs keep their own live widgets and scroll positions. Never rebuild
 // the inputs to report validation, resize or accept a connection callback.
 auto Tabs=SNew(SHorizontalBox);
 for(bool Info:{false,true})
 {
  auto Tab=Button(FOnClicked::CreateLambda([this,Info](){ShowingDisclosure=Info;return FReply::Handled();}));
  TWeakPtr<SButton> Weak=Tab;
  Tab->SetContent(SNew(SVerticalBox)
   +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,9)
    [SNew(STextBlock).Text(FText::FromString(Info?L(TEXT("数据声明"),TEXT("Data disclosure")):L(TEXT("模型连接"),TEXT("Connection"))))
     .Font(Font(21)).ColorAndOpacity_Lambda([this,Info,Weak](){
      auto P=Weak.Pin();return FSlateColor(ShowingDisclosure==Info||(P&&P->IsHovered())?Gold:Ivory);
     })]
   +SVerticalBox::Slot().AutoHeight()
    [SNew(SBox).HeightOverride(2)
     [SNew(SImage).Image(ForestTheme::Fill()).ColorAndOpacity_Lambda([this,Info](){
      return FSlateColor(ShowingDisclosure==Info?Gold:FLinearColor::Transparent);
     })]]);
  Tabs->AddSlot().AutoWidth().Padding(0,0,36,0)[Tab];
 }
 auto Middle=SNew(SVerticalBox)
  +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,22)[Tabs]
  +SVerticalBox::Slot().FillHeight(1)
   [SNew(SWidgetSwitcher).WidgetIndex_Lambda([this](){return ShowingDisclosure?1:0;})
    +SWidgetSwitcher::Slot()[Scroll(Form)]
    +SWidgetSwitcher::Slot()[Scroll(Policy)]]
  +SVerticalBox::Slot().AutoHeight()
   [Status(TAttribute<FString>::CreateLambda([this](){return ShowingDisclosure?FString():Message;}))];
 auto Save=Apply(L(TEXT("应用本次配置"),TEXT("Apply for this launch")),
  FOnClicked::CreateLambda([this](){if(!Testing)ApplyModel();return FReply::Handled();}));
 Save->SetVisibility(TAttribute<EVisibility>::CreateLambda([this](){return ShowingDisclosure?EVisibility::Collapsed:EVisibility::Visible;}));
 Save->SetEnabled(TAttribute<bool>::CreateLambda([this](){return !Testing;}));
 auto Actions=Footer(L(TEXT("返回"),TEXT("Back")),FOnClicked::CreateLambda([this](){Back();return FReply::Handled();}),Save);
 Root->AddSlot().FillHeight(1)[SNew(SColumn).Width(530).Height(720)
  [Body(L(TEXT("AI 设置与声明"),TEXT("AI settings & disclosure")),Middle,Actions)]];
}

bool UForestFrontEndWidget::ApplyModel()
{
 if(!Url||!Model||!Key||!GetGameInstance())return false;
 auto* A=GetGameInstance()->GetSubsystem<UDialogueAIServiceSubsystem>();
 if(!A)return false;
 const FString U=UDialogueAIServiceSubsystem::NormalizeBaseUrl(Url->GetText().ToString());
 const FString M=Model->GetText().ToString().TrimStartAndEnd();
 const FString K=Key->GetText().ToString().TrimStartAndEnd();
 if((!U.StartsWith(TEXT("https://"))&&!U.StartsWith(TEXT("http://")))||U.Contains(TEXT(" "))||
    U.Contains(TEXT("@"))||U.Contains(TEXT("?"))||U.Contains(TEXT("#"))||M.IsEmpty()||
    (K.IsEmpty()&&(!A->HasApiKey()||U!=A->GetGatewayBaseUrl())))
 {
  Message=L(TEXT("请填写有效接口地址、模型名称和 API Key。"),TEXT("Enter a valid base URL, model name and API key."));
  return false;
 }
 A->ConfigureForSession(U,M,K);
 Url->SetText(FText::FromString(A->GetGatewayBaseUrl()));
 Model->SetText(FText::FromString(A->GetGatewayModel()));
 Key->SetText(FText::GetEmpty());
 Message=L(TEXT("配置已应用，仅本次运行有效。"),TEXT("Settings applied for this launch."));
 return true;
}
void UForestFrontEndWidget::ModelTestFinished(bool Success,const FString& Value)
{
 if(!Testing||Page!=2)return;
 Testing=false;TestScope.Reset();
 if(!Success)
 {
  Message=ForestGatewayFeedback::Message(ForestGatewayFeedback::SafeCode(Value));
  return;
 }
 TSharedPtr<FJsonObject> O;bool Good=false;
 if(Success&&FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Value),O)&&O)O->TryGetBoolField(TEXT("ok"),Good);
 Message=Good?L(TEXT("连接与 JSON 输出测试通过。"),TEXT("Connection and JSON output test passed.")):
  L(TEXT("已连接，但未收到预期的 JSON 结果。"),TEXT("Connected, but the JSON check failed."));
}
void UForestFrontEndWidget::LeaveSettings()
{
 Testing=false;
 if(TestScope){TestScope->Cancel();TestScope.Reset();}
 if(Key)Key->SetText(FText::GetEmpty());
 Key.Reset();Url.Reset();Model.Reset();ShowingDisclosure=false;
}
void UForestFrontEndWidget::NativeDestruct()
{
 LeaveSettings();
 Super::NativeDestruct();
}
void UForestFrontEndWidget::Back()
{
 if(Page==2)LeaveSettings();
 StartAfterLanguage=false;Message.Reset();Page=Page==4?3:0;Refresh();
}
void UForestFrontEndWidget::NativeTick(const FGeometry& G,float DT)
{
 Super::NativeTick(G,DT);
 auto S=G.GetLocalSize();
 if(S.X<=0||S.Y<=0)return;
 const bool WasNarrow=Width<Height*1.22f;
 Width=S.X;Height=S.Y;
 if(Page==4&&WasNarrow!=(Width<Height*1.22f))Refresh();
}
FReply UForestFrontEndWidget::NativeOnPreviewKeyDown(const FGeometry& G,const FKeyEvent& E)
{
 if(E.GetKey()!=EKeys::Escape)return Super::NativeOnPreviewKeyDown(G,E);
 if(Page)Back();
 else if(Owner.IsValid()&&Owner->HasRun)Owner->Resume();
 return FReply::Handled();
}
void UForestFrontEndWidget::Language(bool Start)
{
 PendingLanguage=ForestLanguage::Current();StartAfterLanguage=Start;Page=1;Message.Reset();Refresh();
}
void UForestFrontEndWidget::Settings(){Page=2;ShowingDisclosure=false;Message.Reset();Refresh();}
void UForestFrontEndWidget::Gallery(){Page=3;Message.Reset();Refresh();}
void UForestFrontEndWidget::Read(){Page=4;Refresh();}

const TArray<FForestEndingSnapshot>& UForestFrontEndWidget::Rows()const
{
#if WITH_EDITOR
 if(Preview)return PreviewEndings;
#endif
 auto* A=GetGameInstance()?GetGameInstance()->GetSubsystem<UForestEndingArchive>():nullptr;static const TArray<FForestEndingSnapshot> Empty;return A?A->Entries():Empty;
}

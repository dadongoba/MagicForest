#include "ForestElementCodex.h"
#include "Brushes/SlateNoResource.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElementTypes.h"
#include "Rendering/SlateRenderer.h"
#include "Widgets/SLeafWidget.h"
#include "Brushes/SlateDynamicImageBrush.h"
#include "HAL/FileManager.h"
#include "ForestFortuneText.h"
#include "ForestFrontEnd.h"
#include "ForestDawnPages.h"
#include "ForestDawnJournal.h"
#include "ForestNPCDialogueSubsystem.h"
#include "ForestMinimap.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Widgets/Layout/SScaleBox.h"
#include "ForestUITheme.h"
#include "ForestWorkbenchStyle.h"
#include "Styling/CoreStyle.h"
#include "ForestHarvestMagic.h"
#include "ForestAlchemy.h"
#include "ForestAlchemyGuide.h"
#include "ForestMajorArt.h"
#include "ForestLanguage.h"
#include "AlchemyGameplaySubsystem.h"
#include "Engine/GameInstance.h"
#include "ForestNPCInteraction.h"
#include "ForestIsometricPlayer.h"
#include "Components/InputComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimSequence.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScrollBox.h"
#include "ForestFieldStyle.h"
#include "ForestDisplayText.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Text/STextBlock.h"
#include "InputCoreTypes.h"

namespace ElementBook
{
 const TCHAR* Keys[]={TEXT("fire"),TEXT("wind"),TEXT("water")};
 const TCHAR* Names[]={ForestLanguage::Translate(TEXT("火")),ForestLanguage::Translate(TEXT("风")),ForestLanguage::Translate(TEXT("水"))};
 const TCHAR* EnglishNames[]={TEXT("Fire"),TEXT("Wind"),TEXT("Water")};
 FString Name(int32 Index){return ForestLanguage::Pick(Names[Index],EnglishNames[Index]);}
 const FLinearColor Cover(.16f,.105f,.065f),Spine(.095f,.055f,.025f);
 const FSlateBrush* PagePaper();
 const FSlateBrush* BoundArt(bool Close)
 {
  static const auto Art=[](){
   TArray<TSharedPtr<FSlateDynamicImageBrush>> Sheets;
   for(int32 I=0;I<2;++I)
   {
    const auto Path=FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()/TEXT("UI/Textures/Workbench")/(I?TEXT("BookSeal.png"):TEXT("Spellbook.png")));
    Sheets.Add(IFileManager::Get().FileExists(*Path)?MakeShared<FSlateDynamicImageBrush>(FName(*Path),I?FVector2D(192,192):FVector2D(1672,941)):TSharedPtr<FSlateDynamicImageBrush>());
   }
   return Sheets;
  }();
  return Art[Close?1:0].IsValid()?Art[Close?1:0].Get():PagePaper();
 }
 const FSlateBrush* PagePaper()
 {
  // Reuse the paper's texture, cropping its loose-sheet silhouette into bound pages.
  static const FSlateBrush Brush=[](){FSlateBrush B=*ForestTheme::PaperSheet();B.SetUVRegion(FBox2f(FVector2f(.065f,.085f),FVector2f(.935f,.915f)));return B;}();
  return &Brush;
 }
 using ForestLanguage::Pick;
 using ForestWorkbenchStyle::Color;
 const FLinearColor Ink=Color(TEXT("432815")), Pine=Color(TEXT("354E3B")), Brass=Color(TEXT("855629")), Rust=Color(TEXT("8A391D"));
 // Spellbook.png is an opaque photograph of the spread on a wooden table.
 // Keep its original coordinates for both UV and position. Each side is
 // traced separately so the corners, centre binding and ribbon survive.
 constexpr float ArtWidth=1672.f,ArtHeight=941.f,SpineX=836.f,SingleInset=819.f;
 class SBoundBook final : public SLeafWidget
 {
 public:
  SLATE_BEGIN_ARGS(SBoundBook){} SLATE_ATTRIBUTE(bool,Single) SLATE_END_ARGS()
  void Construct(const FArguments& Args)
  {
   Single=Args._Single;SetCanTick(false);SetVisibility(EVisibility::HitTestInvisible);
  }
  FVector2D ComputeDesiredSize(float) const override{return FVector2D::ZeroVector;}
  int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,
                int32 Layer,const FWidgetStyle& Style,bool) const override
  {
   const auto* Art=BoundArt(false);
   if(!Art || Art==PagePaper())
   {
    FSlateDrawElement::MakeBox(Out,Layer,G.ToPaintGeometry(),PagePaper(),ESlateDrawEffect::None,Style.GetColorAndOpacityTint());
    return Layer;
   }
   const bool One=Single.Get();
   const float Begin=One?SingleInset:0.f;
   const FVector2f Size(G.GetLocalSize());
   const auto Tint=Style.GetColorAndOpacityTint().ToFColor(true);
   TArray<FSlateVertex> Vertices;
   TArray<SlateIndex> Triangles;
   Vertices.Reserve(90);Triangles.Reserve(240);
   auto Vertex=[&](float X,float Y){
    const FVector2f P((X-Begin)*Size.X/(ArtWidth-Begin),Y*Size.Y/ArtHeight);
    Vertices.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(G.GetAccumulatedRenderTransform(),P,
      FVector2f(X/ArtWidth,Y/ArtHeight),Tint));
   };
   // Contour of the left cover, including the brass corners. The right
   // cover is its reflection. The single-page cut includes the spine.
   static const FVector2f Edge[]={
    {836,50},{819,52},{803,57},{794,45},{748,43},{518,46},{110,50},
    {103,44},{52,44},{41,46},{33,52},{29,60},{27,70},{27,116},
    {33,123},{33,785},{27,791},{27,835},{30,848},{36,856},{49,862},
    {106,863},{111,859},{784,860},{799,857},{810,865},{819,866},{836,866}
   };
   for(bool Right:{false,true})
   {
    const SlateIndex Base=Vertices.Num();
    if(One && !Right)
    {
     Vertex(827,456);Vertex(836,50);Vertex(819,52);Vertex(819,866);Vertex(836,866);
    }
    else
    {
     Vertex(Right?1254:418,456);
     for(const auto& P:Edge)Vertex(Right?ArtWidth-P.X:P.X,P.Y);
    }
    for(int32 I=Base+1;I<Vertices.Num();++I)
    {
     const int32 Next=I+1==Vertices.Num()?Base+1:I+1;
     Triangles.Add(Base);Triangles.Add(Right?I:Next);Triangles.Add(Right?Next:I);
    }
   }
   // A separate V-shaped strip avoids filling the notch with table pixels.
   const SlateIndex Strip=Vertices.Num();
   Vertex(823,866);Vertex(836,866);Vertex(849,866);
   Vertex(823,922);Vertex(836,908);Vertex(849,922);
   for(int32 I:{0,1,4,0,4,3,1,2,5,1,5,4})Triangles.Add(Strip+I);
   const auto Handle=FSlateApplication::Get().GetRenderer()->GetResourceHandle(*Art);
   FSlateDrawElement::MakeCustomVerts(Out,Layer,Handle,Vertices,Triangles,nullptr,0,0);
   return Layer;
  }
 private:
  TAttribute<bool> Single;
 };
 // Reuse the day sheets and exact portrait mapping used at dawn. No outcome data here.
 const FSlateBrush* Illustration(const FString& File,int32 Row=INDEX_NONE)
 {
  static TMap<FString,TSharedPtr<FSlateDynamicImageBrush>> Brushes;
  const FString Key=File+TEXT("_")+FString::FromInt(Row);
  if(const auto* Found=Brushes.Find(Key))return Found->Get();
  const FString Path=FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()/TEXT("UI/Textures/DawnJournal")/(File+TEXT(".png")));
  if(!IFileManager::Get().FileExists(*Path))return nullptr;
  auto Image=MakeShared<FSlateDynamicImageBrush>(FName(*Path),FVector2D(512,512));
  if(Row>=0)Image->SetUVRegion(FBox2d(FVector2D(0,Row/3.),FVector2D(1,(Row+1)/3.)));
  Brushes.Add(Key,Image);
  return &Image.Get();
 }
 TSharedRef<STextBlock> Print(const FString& Label,int32 Size,FLinearColor Tint=Ink)
 {
  return SNew(STextBlock).Text(FText::FromString(ForestDisplayText::Format(Label,ForestDisplayText::ELayout::Book))).Font(ForestWorkbenchStyle::Font(Size))
   .ColorAndOpacity(Tint).LineHeightPercentage(1.17f).AutoWrapText(true)
   .WrappingPolicy(ETextWrappingPolicy::AllowPerCharacterWrapping);
 }
 TSharedRef<SWidget> Rule(FLinearColor Tint=Color(TEXT("8F542A65")))
 {
  return SNew(SBox).HeightOverride(1)[SNew(SImage).Image(ForestTheme::Fill()).ColorAndOpacity(Tint)];
 }
 const FButtonStyle& Bare()
 {
  static const auto Style=[](){
   FButtonStyle S;
   const FSlateNoResource Blank;
   S.SetNormal(Blank).SetPressed(Blank).SetDisabled(Blank).SetHovered(Blank)
    .SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0,1,0,0));
   return S;
  }();
  return Style;
 }
 TSharedRef<SWidget> Action(TSharedRef<SWidget> Content,FOnClicked Click,bool Active=false,FLinearColor Accent=Rust)
 {
  auto B=SNew(SButton).ButtonStyle(&Bare()).ContentPadding(0).Cursor(EMouseCursor::Hand)
    .OnClicked(Click).HAlign(HAlign_Fill).VAlign(VAlign_Center);
  TWeakPtr<SButton> Weak=B;
  B->SetContent(SNew(SBorder).Padding(0).BorderImage(ForestTheme::Fill())
   .BorderBackgroundColor_Lambda([Weak,Accent,Active](){
    const auto Target=Weak.Pin();
    return Accent.CopyWithNewOpacity(Target && Target->IsHovered()?.16f:Active?.09f:0.f);
   })[Content]);
  return B;
 }
 // Paint the arrow independently from the text. The CN typeface and the
 // engine's fallback font do not have identical arrow metrics.
 class SPageArrow final : public SLeafWidget
 {
 public:
  SLATE_BEGIN_ARGS(SPageArrow){} SLATE_ARGUMENT(int32,Direction) SLATE_END_ARGS()
  void Construct(const FArguments& Args){Direction=Args._Direction;SetCanTick(false);SetVisibility(EVisibility::HitTestInvisible);}
  FVector2D ComputeDesiredSize(float)const override{return FVector2D(24,20);}
  int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,
                int32 Layer,const FWidgetStyle& Style,bool)const override
  {
   const auto Gold=Color(TEXT("FFE6AC"))*Style.GetColorAndOpacityTint();
   const float Tip=Direction<0?2.f:22.f;
   const float Tail=24.f-Tip;
   const float Wing=Tip-Direction*7.f;
   FSlateDrawElement::MakeLines(Out,Layer,G.ToPaintGeometry(),TArray<FVector2f>{{Tail,10},{Tip,10}},
     ESlateDrawEffect::None,Gold,true,1.8f);
   FSlateDrawElement::MakeLines(Out,Layer,G.ToPaintGeometry(),TArray<FVector2f>{{Wing,3},{Tip,10},{Wing,17}},
     ESlateDrawEffect::None,Gold,true,1.8f);
   return Layer;
  }
 private:
  int32 Direction=1;
 };
 const FButtonStyle& PageStyle(int32 Direction,bool Active)
 {
  static const auto Styles=[](){
   TArray<FButtonStyle> Out;
   for(int32 I=0;I<4;++I)
   {
    const FVector4 Radii=I==2?FVector4(24,5,5,24):I==3?FVector4(5,24,24,5):FVector4(4,4,4,4);
    const auto Border=Color(TEXT("855327"));
    FButtonStyle S;
    S.SetNormal(FSlateRoundedBoxBrush(Color(I?TEXT("204B40"):TEXT("D59D4636")),Radii,Border,1.25f));
    S.SetHovered(FSlateRoundedBoxBrush(Color(I?TEXT("315F50"):TEXT("D59D4680")),Radii,Border,1.8f));
    S.SetPressed(FSlateRoundedBoxBrush(Color(I?TEXT("153B33"):TEXT("B8813A85")),Radii,Border,2.f));
    S.SetDisabled(S.Normal).SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0));
    Out.Add(S);
   }
   return Out;
  }();
  return Styles[Direction<0?2:Direction>0?3:Active?1:0];
 }
 TSharedRef<SWidget> Link(const FString& Label,FOnClicked Click,bool Active=false,int32 Direction=0)
 {
  auto Row=SNew(SHorizontalBox);
  if(Direction<0)Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,8,0)[SNew(SPageArrow).Direction(-1)];
  Row->AddSlot().AutoWidth().VAlign(VAlign_Center)
   [SNew(STextBlock).Font(ForestWorkbenchStyle::Font(19)).ColorAndOpacity(Active||Direction?Color(TEXT("FFEBC1")):Ink)
    .Text(FText::FromString(Label))];
  if(Direction>0)Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(8,0,0,0)[SNew(SPageArrow).Direction(1)];
  return SNew(SButton).ButtonStyle(&PageStyle(Direction,Active)).Cursor(EMouseCursor::Hand)
   .ContentPadding(FMargin(Direction?18:12,Direction?10:7)).OnClicked(Click).HAlign(HAlign_Center).VAlign(VAlign_Center)[Row];
 }
 TSharedRef<SWidget> Shell(TSharedPtr<SBox>& Frame,TSharedPtr<SVerticalBox>& Body,const bool& Single,FOnClicked Close,bool Journal)
 {
  return SNew(SOverlay)
   +SOverlay::Slot()[SNew(SImage).Image(ForestTheme::Fill()).ColorAndOpacity(FLinearColor(.008f,.015f,.016f,.50f)).Visibility(EVisibility::HitTestInvisible)]
   +SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
   [SAssignNew(Frame,SBox).WidthOverride(1560).HeightOverride(878)
    [SNew(SOverlay)
     +SOverlay::Slot()[SNew(SBoundBook).Single_Lambda([&Single](){return Single;})]
     +SOverlay::Slot()[SAssignNew(Body,SVerticalBox)]
     +SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0,7,16,0)
      [SNew(SBox).WidthOverride(64).HeightOverride(64)
       [SNew(SButton).ButtonStyle(&Bare()).ContentPadding(0).Cursor(EMouseCursor::Hand)
        .ToolTipText(FText::FromString(Journal?Pick(TEXT("合上手札  K / Esc"),TEXT("Close journal  K / Esc")):
                                      Pick(TEXT("合上书  J / Esc"),TEXT("Close book  J / Esc"))))
        .OnClicked(Close)[SNew(SImage).Image(BoundArt(true))]]]]];
 }
 bool FitPage(const FVector2D& Size,TSharedPtr<SBox> Frame,bool& Single,bool& Narrow,bool& Short)
 {
  if(!Frame || Size.X<=0 || Size.Y<=0)return false;
  const bool One=Size.X<1030 || Size.X<Size.Y*1.26;
  const float Aspect=(One?ArtWidth-SingleInset:ArtWidth)/ArtHeight;
  const float W=FMath::Max(1.f,FMath::Min3(One?820.f:1600.f,float(Size.X)-18.f,(float(Size.Y)-12.f)*Aspect));
  const float H=W/Aspect;
  Frame->SetWidthOverride(W);Frame->SetHeightOverride(H);
  const bool Changed=Single!=One || Narrow!=(W<555) || Short!=(H<735);
  Single=One;Narrow=W<555;Short=H<735;
  return Changed;
 }
 // Keep controls outside the scroll regions. Scale just the footer on very small screens.
 void Bind(SVerticalBox& Body,TSharedRef<SWidget> Left,TSharedRef<SWidget> Right,TSharedRef<SWidget> Footer,
           bool Single,bool ShowList,bool Narrow,bool Short)
 {
  auto Spread=SNew(SHorizontalBox);
  const float Gutter=Short?30.f:48.f;
  if(!Single || ShowList)
   Spread->AddSlot().FillWidth(1).Padding(0,0,Single?0:Gutter,0)[SNew(SScrollBox).Style(&ForestField::ReadingScrollStyle())+SScrollBox::Slot()[Left]];
  if(!Single || !ShowList)
   Spread->AddSlot().FillWidth(1).Padding(Single?0:Gutter,0,0,0)[SNew(SScrollBox).Style(&ForestField::ReadingScrollStyle())+SScrollBox::Slot()[Right]];
  const float Outer=Narrow?48.f:Single?105.f:Short?100.f:150.f;
  Body.AddSlot().FillHeight(1).Padding(Single?Outer*.55f:Outer,Short?76:98,Outer,0)[Spread];
  Body.AddSlot().AutoHeight().Padding(Single?Outer*.55f:Outer,7,Outer,Short?98:138)
   [SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
    .HAlign(HAlign_Center).VAlign(VAlign_Center)[Footer]];
 }
 TSharedRef<SWidget> PrintCard(FName Id,bool Revealed,float H)
 {
  return SNew(SBox).WidthOverride(H*ForestMajorArt::AspectRatio).HeightOverride(H)
   [SNew(SOverlay)
    +SOverlay::Slot()[SNew(SImage).Image(ForestMajorArt::BrushFor(Id))]
    +SOverlay::Slot()[SNew(SImage).Image(FCoreStyle::Get().GetBrush("WhiteBrush"))
      .ColorAndOpacity(Revealed?FLinearColor::Transparent:FLinearColor(.01f,.008f,.006f,.84f))]];
 }

}
UForestElementCodex::UForestElementCodex()
{
 static ConstructorHelpers::FObjectFinder<USkeletalMesh> Mesh(TEXT("/Game/MimicBookCharacter/Character/Mesh/SK_Mimic-book.SK_Mimic-book"));BookMesh=Mesh.Object;
 static ConstructorHelpers::FObjectFinder<UAnimSequence> Open(TEXT("/Game/MimicBookCharacter/Animations/Mimic-book_Open_Anim.Mimic-book_Open_Anim"));OpenAnimation=Open.Object;
 static ConstructorHelpers::FObjectFinder<UAnimSequence> Fold(TEXT("/Game/MimicBookCharacter/Animations/Mimic-book_Fold_Anim.Mimic-book_Fold_Anim"));FoldAnimation=Fold.Object;
}
void UForestElementCodex::EnsureLanguage()
{if(LoadedLocale!=ForestLanguage::Current())LoadEntries();}
void UForestElementCodex::LoadEntries()
{
 LoadedLocale=ForestLanguage::Current();Entries.Reset();LoadError.Reset();FString Data;TSharedPtr<FJsonObject> Root;
 if(!FFileHelper::LoadFileToString(Data,*(FPaths::ProjectConfigDir()/(ForestLanguage::IsEnglish()?TEXT("ForestElementCodex.en.json"):TEXT("ForestElementCodex.json")))) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Data),Root) || !Root.IsValid())
 {LoadError=ForestLanguage::Pick(ForestLanguage::Translate(TEXT("书页暂时无法读取。")),TEXT("These pages could not be loaded."));return;}
 const TArray<TSharedPtr<FJsonValue>>* Rows=nullptr;
 if(!Root->TryGetStringField(TEXT("introduction"),Introduction) || !Root->TryGetStringField(TEXT("notes"),Notes) || !Root->TryGetArrayField(TEXT("entries"),Rows))
 {LoadError=ForestLanguage::Pick(ForestLanguage::Translate(TEXT("书页内容不完整。")),TEXT("These pages are incomplete."));return;}
 TSet<FString> Seen;
 for(const auto& Value:*Rows)
 {
  const TSharedPtr<FJsonObject>* Row=nullptr;FForestCodexEntry E;double Strength=0;
  if(!Value.IsValid() || !Value->TryGetObject(Row) || !Row || !Row->IsValid() || !(*Row)->TryGetStringField(TEXT("element"),E.Element) ||
   !(*Row)->TryGetNumberField(TEXT("strength"),Strength) || Strength<1 || Strength>10 || Strength!=FMath::FloorToDouble(Strength) ||
   !(*Row)->TryGetStringField(TEXT("title"),E.Title) || E.Title.TrimStartAndEnd().IsEmpty() ||
   !(*Row)->TryGetStringField(TEXT("description"),E.Description) || E.Description.TrimStartAndEnd().IsEmpty() ||
   !(*Row)->TryGetStringField(TEXT("reference"),E.Reference) || E.Reference.TrimStartAndEnd().IsEmpty())
  {LoadError=ForestLanguage::Pick(ForestLanguage::Translate(TEXT("书页中有无法辨认的条目。")),TEXT("A handbook entry is unreadable."));break;}
  (*Row)->TryGetStringField(TEXT("whisper"),E.Whisper);
  (*Row)->TryGetStringField(TEXT("sensation"),E.Sensation);
  (*Row)->TryGetStringField(TEXT("anchor"),E.Anchor);
  (*Row)->TryGetStringField(TEXT("change"),E.Change);
  E.Strength=static_cast<int32>(Strength);
  if(E.Element!=TEXT("fire") && E.Element!=TEXT("wind") && E.Element!=TEXT("water")){LoadError=ForestLanguage::Pick(ForestLanguage::Translate(TEXT("书页元素分类有误。")),TEXT("A handbook element category is invalid."));break;}
  const FString Key=E.Element+FString::FromInt(E.Strength);if(Seen.Contains(Key)){LoadError=ForestLanguage::Pick(ForestLanguage::Translate(TEXT("书页条目重复。")),TEXT("A handbook entry is duplicated."));break;}
  Seen.Add(Key);Entries.Add(E);
 }
 if(Entries.Num()!=30 || !LoadError.IsEmpty()){Entries.Reset();if(LoadError.IsEmpty())LoadError=ForestLanguage::Pick(ForestLanguage::Translate(TEXT("部分书页遗失，暂时无法查阅。")),TEXT("Some pages are missing; the handbook is unavailable."));}
}
void UForestElementCodex::Setup()
{
 auto* PC=UGameplayStatics::GetPlayerController(this,0);if(!PC || !PC->GetPawn())return;Player=PC;
 LoadEntries();Input=NewObject<UInputComponent>(PC);Input->RegisterComponent();Input->Priority=210;
 Input->BindKey(EKeys::J,IE_Pressed,this,&UForestElementCodex::Toggle);
 Input->BindKey(EKeys::K,IE_Pressed,this,&UForestElementCodex::ToggleTaskJournal);PC->PushInputComponent(Input);bReady=true;
}
bool UForestElementCodex::IsOpen() const{return Widget && Widget->IsInViewport();}
bool UForestElementCodex::IsTaskJournalOpen() const{return JournalWidget && JournalWidget->IsInViewport();}
bool UForestElementCodex::OtherMenuOpen() const
{
 if(IsTaskJournalOpen())return true;
 if(auto* H=GetWorld()->GetSubsystem<UForestHarvestMagic>();H && H->IsInventoryOpen())return true;
 if(auto* A=GetWorld()->GetSubsystem<UForestAlchemy>();A && (A->IsCampaignCompleted() || (A->IsWorkbenchOpen() && !A->IsWorkbenchGuideSuspended())))return true;
 if(auto* M=Cast<AForestNPCInteraction>(UGameplayStatics::GetActorOfClass(this,AForestNPCInteraction::StaticClass()));M && (M->IsDialogueOpen() || M->IsFinderActive()))return true;
 return false;
}
void UForestElementCodex::Open()
{
 if(!bReady)Setup();auto* PC=Player.Get();if(!bReady || !PC || IsOpen() || OtherMenuOpen())return;
 if(APawn* Pawn=PC->GetPawn())if(auto* View=Pawn->FindComponentByClass<UForestIsometricPlayer>();View && (View->bGathering || View->bClimbing))return;
 if(!Widget){Widget=CreateWidget<UForestElementCodexWidget>(PC);if(!Widget)return;Widget->Owner=this;}
 auto* Alchemy=GetWorld()->GetSubsystem<UForestAlchemy>();bReturnToWorkbench=Alchemy && Alchemy->IsWorkbenchGuideSuspended();
 bOldCursor=PC->bShowMouseCursor;PC->StopMovement();Widget->AddToViewport(125);Widget->StartReading(bReturnToWorkbench);
 OpeningTime=OpenAnimation && BookMesh ? .55f : 0.f;Widget->SetRenderOpacity(OpeningTime>0?0.f:1.f);
 FInputModeUIOnly Mode;Mode.SetWidgetToFocus(Widget->TakeWidget());PC->SetInputMode(Mode);PC->bShowMouseCursor=true;
 if(auto* H=GetWorld()->GetSubsystem<UForestHarvestMagic>())H->DismissNotice();PlayBook(true);
}
void UForestElementCodex::Toggle()
{
 if(IsOpen()){Close();return;}
 if(auto* A=GetWorld()->GetSubsystem<UForestAlchemy>();A && A->GetDay()==1 && A->GetCabinPresence()==1 && !A->HasOpeningProgress(TEXT("viewed")))
 {
  const auto Drawn=A->GetTodayMajors();
  if(!Drawn.IsEmpty())SelectMajor(Drawn.Last().CardId);
 }
 Open();
}
void UForestElementCodex::Close()
{
 if(!IsOpen())return;
 if(Widget->ReadFortune() && !bReturnToWorkbench)
  if(auto* A=GetWorld()->GetSubsystem<UForestAlchemy>();A && A->GetDay()==1 && A->GetTodayDrawCount()>0)
   A->SaveOpeningProgress(TEXT("viewed"));
 Widget->RemoveFromParent();OpeningTime=0;PlayBook(false);
 if(bReturnToWorkbench)
 {
  bReturnToWorkbench=false;
  if(auto* A=GetWorld()->GetSubsystem<UForestAlchemy>();A && A->IsWorkbenchGuideSuspended()){A->ResumeWorkbenchGuide();return;}
 }
 if(auto* PC=Player.Get())
 {
  PC->bShowMouseCursor=bOldCursor;
  if(APawn* Pawn=PC->GetPawn())if(auto* View=Pawn->FindComponentByClass<UForestIsometricPlayer>()){View->RefreshGameplayInput();return;}
  if(bOldCursor){FInputModeGameAndUI Mode;Mode.SetHideCursorDuringCapture(false);PC->SetInputMode(Mode);}else PC->SetInputMode(FInputModeGameOnly());
 }
}
void UForestElementCodex::OpenTaskJournal()
{
 if(!bReady)Setup();auto* PC=Player.Get();if(!bReady || !PC || IsOpen() || OtherMenuOpen())return;
 // Rebuild the standalone journal on each open so newly accepted commissions appear immediately.
 JournalWidget=CreateWidget<UForestTaskJournalWidget>(PC);if(!JournalWidget)return;JournalWidget->Owner=this;
 if(auto* H=GetWorld()->GetSubsystem<UForestHarvestMagic>())H->DismissNotice();
 bJournalOldCursor=PC->bShowMouseCursor;PC->StopMovement();JournalWidget->AddToViewport(126);
 FInputModeUIOnly Mode;Mode.SetWidgetToFocus(JournalWidget->TakeWidget());PC->SetInputMode(Mode);PC->bShowMouseCursor=true;
}
void UForestElementCodex::CloseTaskJournal()
{
 if(!IsTaskJournalOpen())return;JournalWidget->RemoveFromParent();
 if(auto* PC=Player.Get())
 {
  PC->bShowMouseCursor=bJournalOldCursor;
  if(APawn* Pawn=PC->GetPawn())if(auto* View=Pawn->FindComponentByClass<UForestIsometricPlayer>()){View->RefreshGameplayInput();return;}
  if(bJournalOldCursor){FInputModeGameAndUI Mode;Mode.SetHideCursorDuringCapture(false);PC->SetInputMode(Mode);}else PC->SetInputMode(FInputModeGameOnly());
 }
}
void UForestElementCodex::ToggleTaskJournal(){if(IsTaskJournalOpen())CloseTaskJournal();else OpenTaskJournal();}
void UForestElementCodex::Select(int32 E,int32 Strength)
{bDailyMajors=false;SelectedElement=FMath::Clamp(E,0,2);SelectedStrength=FMath::Clamp(Strength,1,10);if(IsOpen())Widget->Refresh();}
void UForestElementCodex::TurnPage(int32 Direction)
{
 if(bDailyMajors)
 {
  auto Cards=DailyCards();
  const auto* A=GetWorld()->GetSubsystem<UForestAlchemy>();
  Cards.RemoveAll([A](const auto& Card){return !A || !A->HasDiscoveredMajor(Card.Id);});
  if(Cards.IsEmpty())return;
  const int32 Index=Cards.IndexOfByPredicate([this](const auto& Card){return Card.Id==SelectedMajor;});
  SelectMajor(Cards[Index==INDEX_NONE?0:(Index+Direction+Cards.Num())%Cards.Num()].Id);
  return;
 }
 Select(SelectedElement,(SelectedStrength-1+Direction+10)%10+1);
}
void UForestElementCodex::OpenTodayMajors()
{
 bDailyMajors=true;
 if(auto* A=GetWorld()->GetSubsystem<UForestAlchemy>())
 {
  const auto Held=A->GetTodayMajors();
  if(!Held.IsEmpty() && (SelectedMajor.IsNone() || A->IsWorkbenchGuideSuspended() || !A->HasDiscoveredMajor(SelectedMajor)))
   SelectedMajor=Held.Last().CardId;
 }
 if(IsOpen())Widget->Refresh();else Open();
}
void UForestElementCodex::ShowDailyMajors(bool bDaily){bDailyMajors=bDaily;if(IsOpen())Widget->Refresh();}
void UForestElementCodex::SelectMajor(FName Id){SelectedMajor=Id;bDailyMajors=true;if(IsOpen())Widget->Refresh();}
TArray<FAlchemyCardDefinition> UForestElementCodex::DailyCards() const
{
 TArray<FAlchemyCardDefinition> Out;auto* A=GetWorld()->GetSubsystem<UForestAlchemy>();auto* GI=GetWorld()->GetGameInstance();auto* G=GI?GI->GetSubsystem<UAlchemyGameplaySubsystem>():nullptr;
 if(A && G)for(const auto& D:G->GetMajorCards())Out.Add(D);return Out;
}
int32 UForestElementCodex::DailyCount(FName Id) const
{int32 Count=0;if(auto* A=GetWorld()->GetSubsystem<UForestAlchemy>())for(const auto& C:A->GetTodayMajors())if(C.CardId==Id)++Count;return Count;}
const FForestCodexEntry* UForestElementCodex::CurrentEntry() const
{return Entries.FindByPredicate([this](const auto& E){return E.Element==ElementBook::Keys[SelectedElement] && E.Strength==SelectedStrength;});}
FString UForestElementCodex::ReferenceFor(int32 Element,int32 Strength) const
{if(Element<0 || Element>2)return TEXT("");const auto* E=Entries.FindByPredicate([=](const auto& R){return R.Element==ElementBook::Keys[Element] && R.Strength==Strength;});return E?E->Description+TEXT("\n")+E->Reference:TEXT("");}
void UForestElementCodex::PlayBook(bool bOpening)
{
 if(auto* A=BookVisual.Get())A->Destroy();BookVisual.Reset();auto* PC=Player.Get();if(!PC || !BookMesh)return;
 FVector Eye;FRotator Facing;PC->GetPlayerViewPoint(Eye,Facing);FActorSpawnParameters Params;Params.ObjectFlags|=RF_Transient;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
 auto* A=GetWorld()->SpawnActor<AActor>(AActor::StaticClass(),Eye+Facing.Vector()*130-FVector(0,0,35),FRotator(0,Facing.Yaw+180,0),Params);if(!A)return;
 auto* Mesh=NewObject<USkeletalMeshComponent>(A);A->SetRootComponent(Mesh);Mesh->SetSkeletalMeshAsset(BookMesh);Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);Mesh->SetCastShadow(false);Mesh->RegisterComponent();A->SetActorLocationAndRotation(Eye+Facing.Vector()*130-FVector(0,0,35),FRotator(0,Facing.Yaw+180,0));Mesh->SetWorldScale3D(FVector(.35f));
 if(auto* Anim=bOpening?OpenAnimation.Get():FoldAnimation.Get())Mesh->PlayAnimation(Anim,false);
 A->SetLifeSpan(bOpening?1.2f:.6f);A->Tags.Add(TEXT("Forest.CodexVisual"));BookVisual=A;
}
void UForestElementCodex::Tick(float DT)
{
 if(!UForestFrontEnd::Playing(this))return;
 auto* World=GetWorld();if(!World || !World->IsGameWorld() || World->GetNetMode()==NM_DedicatedServer)return;
 if(!bReady){Setup();return;}if(IsOpen() && OpeningTime>0){OpeningTime=FMath::Max(0.f,OpeningTime-DT);Widget->SetRenderOpacity(FMath::Clamp(1-OpeningTime/.55f,0.f,1.f));}
}
TStatId UForestElementCodex::GetStatId() const{RETURN_QUICK_DECLARE_CYCLE_STAT(UForestElementCodex,STATGROUP_Tickables);}
void UForestElementCodex::Deinitialize()
{if(Widget)Widget->RemoveFromParent();if(JournalWidget)JournalWidget->RemoveFromParent();if(auto* A=BookVisual.Get())A->Destroy();if(auto* PC=Player.Get())if(Input)PC->PopInputComponent(Input);Super::Deinitialize();}

TSharedRef<SWidget> UForestTaskJournalWidget::RebuildWidget()
{
 SetIsFocusable(true);
 const auto* A=GetWorld()->GetSubsystem<UForestAlchemy>();
 PageDay=A?A->GetDay():1;
 EntryId=INDEX_NONE;
 bList=true;
 auto Root=ElementBook::Shell(Frame,Body,bSinglePage,FOnClicked::CreateLambda([this](){
  if(Owner.IsValid())Owner->CloseTaskJournal();
  return FReply::Handled();
 }),true);
 Refresh();
 return Root;
}
void UForestTaskJournalWidget::NativeTick(const FGeometry& G,float DT)
{
 Super::NativeTick(G,DT);
 if(ElementBook::FitPage(G.GetLocalSize(),Frame,bSinglePage,bNarrow,bShort))Refresh();
}
namespace ElementBook
{
 TArray<int32> Accepted(const UForestAlchemy& A,int32 Day)
 {
  TArray<int32> Ids;
  for(int32 Id:A.RequiredCommissions(Day))if(A.IsCommissionAccepted(Id))Ids.Add(Id);
  return Ids;
 }
 FString Client(int32 Id){return ForestDialogue::NpcName(ForestOutcome::PersonaForCommission(Id));}
 FString Heading(const UForestNPCDialogueSubsystem* Dialogue,int32 Id)
 {
  if(Dialogue && Dialogue->CanShowFieldTitle(Id))return SForestDawnJournal::TaskLabel(Id);
  return FString::Format(*Pick(TEXT("{0} 的委托"),TEXT("{0}’s request")),{Client(Id)});
 }
}
void UForestTaskJournalWidget::Turn(int32 Direction)
{
 const auto* A=GetWorld()->GetSubsystem<UForestAlchemy>();if(!A)return;
 const auto Ids=ElementBook::Accepted(*A,PageDay);
 if(Ids.IsEmpty())return;
 EntryId=Ids[(FMath::Max(0,Ids.IndexOfByKey(EntryId))+Direction+Ids.Num())%Ids.Num()];
 bList=false;Refresh();
}
void UForestTaskJournalWidget::OpenBook()
{
 if(!Owner.IsValid())return;
 auto* Book=Owner.Get();Book->CloseTaskJournal();Book->ShowDailyMajors(false);Book->Open();
}
void UForestTaskJournalWidget::OpenMap()
{
 if(!Owner.IsValid())return;
 TArray<UUserWidget*> Maps;
 UWidgetBlueprintLibrary::GetAllWidgetsOfClass(GetWorld(),Maps,UForestMinimapWidget::StaticClass(),true);
 for(auto* Candidate:Maps)if(auto* Map=Cast<UForestMinimapWidget>(Candidate);Map && Map->IsInViewport() && Map->GetOwningPlayer()==GetOwningPlayer())
 {
  if(!Map->bOverview)Map->ToggleOverview();
  Owner->CloseTaskJournal();
  return;
 }
}
void UForestTaskJournalWidget::FindClient()
{
 if(!Owner.IsValid())return;
 const auto* A=GetWorld()->GetSubsystem<UForestAlchemy>();
 if(!A || PageDay!=A->GetDay() || !A->IsCommissionAccepted(EntryId) || A->IsCommissionResolved(EntryId))return;
 auto* NPC=Cast<AForestNPCInteraction>(UGameplayStatics::GetActorOfClass(this,AForestNPCInteraction::StaticClass()));
 const int32 Row=ForestDawnPages::IllustrationRow(EntryId,PageDay);
 if(!NPC || Row<0)return;
 const FName ClientId(Row==0?TEXT("natta"):Row==1?TEXT("fawnia"):TEXT("forest_witch"));
 Owner->CloseTaskJournal();
 NPC->OpenNpcFinder();NPC->SelectNpcForFinding(ClientId);
}
void UForestTaskJournalWidget::Refresh()
{
 using namespace ElementBook;
 auto* A=GetWorld()->GetSubsystem<UForestAlchemy>();if(!A || !Body)return;
 Body->ClearChildren();
 const auto* D=GetGameInstance()?GetGameInstance()->GetSubsystem<UForestNPCDialogueSubsystem>():nullptr;
 const auto Entries=Accepted(*A,PageDay);
 if(!Entries.Contains(EntryId))
 {
  EntryId=Entries.IsEmpty()?INDEX_NONE:Entries[0];
  for(const auto Id:Entries)if(!A->IsCommissionResolved(Id)){EntryId=Id;break;}
 }
 auto Left=SNew(SVerticalBox);
 auto Right=SNew(SVerticalBox);
 auto Days=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(7,4));
 for(int32 Day=1;Day<=A->GetDay();++Day)
 {
  Days->AddSlot()[Link(FString::Format(*Pick(TEXT("第 {0} 天"),TEXT("Day {0}")),{Day}),FOnClicked::CreateLambda([this,Day](){
   PageDay=Day;EntryId=INDEX_NONE;bList=true;Refresh();return FReply::Handled();
  }),PageDay==Day)];
 }
 Left->AddSlot().AutoHeight().HAlign(HAlign_Center)[Print(Pick(TEXT("委托手札"),TEXT("Commission journal")),bShort?24:31,Ink)];
 Left->AddSlot().AutoHeight().Padding(0,8,0,12)[Days];
 for(const int32 Id:Entries)
 {
  const bool Active=Id==EntryId;
  const FString Stage=!A->IsCommissionResolved(Id)?Pick(TEXT("已接取"),TEXT("Accepted")):
   PageDay==A->GetDay() && !A->IsDayResolved(PageDay)?Pick(TEXT("已封瓶"),TEXT("Sealed")):Pick(TEXT("已完成"),TEXT("Complete"));
  auto Row=SNew(SHorizontalBox);
  if(const auto* Art=Illustration(Client(Id)))
  {
   const float Side=bNarrow?54.f:bShort?68.f:91.f;
   Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(8,10,14,10)
    [SNew(SBox).WidthOverride(Side).HeightOverride(Side)[SNew(SImage).Image(Art)]];
  }
  auto Texts=SNew(SVerticalBox);
  const auto NameTint=Active?Color(TEXT("FFF1C7")):Ink;
  const auto StatusTint=Active?Color(TEXT("FFDA99")):Brass;
  Texts->AddSlot().AutoHeight()[Print(Client(Id),bNarrow?21:26,NameTint)];
  if(D && D->CanShowFieldTitle(Id))Texts->AddSlot().AutoHeight()[Print(SForestDawnJournal::TaskLabel(Id),18,NameTint)];
  if(bNarrow)Texts->AddSlot().AutoHeight()[Print(Stage,16,StatusTint)];
  Row->AddSlot().FillWidth(1).VAlign(VAlign_Center).Padding(0,7)[Texts];
  if(!bNarrow)Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(4,0,9,0)[Print(Stage,17,StatusTint)];
  const auto Select=FOnClicked::CreateLambda([this,Id](){
   EntryId=Id;bList=false;Refresh();return FReply::Handled();});
  if(Active)Left->AddSlot().AutoHeight()[SNew(SButton).ButtonStyle(&PageStyle(0,true))
   .ContentPadding(0).Cursor(EMouseCursor::Hand).HAlign(HAlign_Fill).OnClicked(Select)[Row]];
  else Left->AddSlot().AutoHeight()[Action(Row,Select)];
  Left->AddSlot().AutoHeight()[Rule()];
 }
 for(const int32 Code:{1,4,7})
  if(A->IsNpcDisconnected(ForestOutcome::PersonaForCommission(Code),PageDay))
   Left->AddSlot().AutoHeight().Padding(0,10)[Print(FString::Format(*Pick(TEXT("{0} 已不再委托。"),TEXT("{0} has ended her commissions.")),{Client(Code)}),17,Brass)];
 const FString Stamp=FString::Format(*Pick(TEXT("第 {0} 天"),TEXT("Day {0}")),{PageDay});
 if(bSinglePage)
  Right->AddSlot().AutoHeight().Padding(0,0,0,8).HAlign(HAlign_Left)
   [Link(Pick(TEXT("委托手札  ·  "),TEXT("Journal  ·  "))+Stamp,FOnClicked::CreateLambda([this](){bList=true;Refresh();return FReply::Handled();}),false,-1)];
 if(Entries.IsEmpty())
 {
  if(bSinglePage)bList=true;
  auto EmptyPage=bSinglePage?Left:Right;
  EmptyPage->AddSlot().AutoHeight().Padding(0,28)[Print(Pick(TEXT("今天还没有接下委托。"),TEXT("No commissions accepted today.")),23)];
  Left->AddSlot().AutoHeight().Padding(0,12)[Print(Pick(TEXT("去听听林中人有什么需要帮忙的。"),TEXT("Talk to the people in the woods to learn what they need.")),19)];
 }
 else
 {
  auto HeadingBar=SNew(SHorizontalBox);
  HeadingBar->AddSlot().FillWidth(1).VAlign(VAlign_Center)[Print(Heading(D,EntryId),bShort?24:31,Ink)];
  if(PageDay==A->GetDay() && !A->IsCommissionResolved(EntryId) && UGameplayStatics::GetActorOfClass(this,AForestNPCInteraction::StaticClass()))
   HeadingBar->AddSlot().AutoWidth().VAlign(VAlign_Center)[Link(Pick(TEXT("去找她  ›"),TEXT("Find her  ›")),FOnClicked::CreateLambda([this](){FindClient();return FReply::Handled();}))];
  Right->AddSlot().AutoHeight().Padding(0,10,0,14)[HeadingBar];
  // An illustration is fixed to the person and day, never the score or outcome.
  const int32 Row=ForestDawnPages::IllustrationRow(EntryId,PageDay);
  if(Row>=0)if(const auto* Art=Illustration(FString::Printf(TEXT("Day%d"),PageDay),Row))
   Right->AddSlot().AutoHeight().Padding(0,4,0,12)[SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
    [SNew(SBox).WidthOverride(552).HeightOverride(184)[SNew(SImage).Image(Art).ColorAndOpacity(Color(TEXT("FFE6BC")))]]];
  Right->AddSlot().AutoHeight()[Rule()];
  Right->AddSlot().AutoHeight().Padding(0,16)[Print(A->CommissionNote(EntryId),bShort?20:23)];
  if(PageDay==1 && A->GetDay()==1 && A->GetBrewRecords().IsEmpty())
   Left->AddSlot().AutoHeight().Padding(bSinglePage?0:30,12,6,0)[Print(Pick(TEXT("再问到的线索会记在这里。翻开魔法书对照药性，天黑后回小屋调药。"),TEXT("New clues will appear here. Check the spellbook for effects and brew in the cabin after dark.")),18,Brass)];
 }
 auto Foot=SNew(SHorizontalBox);
 if(Entries.Num()>1)Foot->AddSlot().AutoWidth()[Link(Pick(TEXT("上一份"),TEXT("Prev")),FOnClicked::CreateLambda([this](){Turn(-1);return FReply::Handled();}),false,-1)];
 Foot->AddSlot().AutoWidth().Padding(bNarrow?2:16,0)[Link(Pick(TEXT("魔法书"),TEXT("Spellbook")),FOnClicked::CreateLambda([this](){OpenBook();return FReply::Handled();}))];
 if(GetOwningPlayerPawn() && GetOwningPlayerPawn()->FindComponentByClass<UForestIsometricPlayer>())
  Foot->AddSlot().AutoWidth().Padding(bNarrow?2:16,0)[Link(bNarrow?Pick(TEXT("地图"),TEXT("Map")):Pick(TEXT("查看采集地"),TEXT("Gathering map")),FOnClicked::CreateLambda([this](){OpenMap();return FReply::Handled();}))];
 if(Entries.Num()>1)Foot->AddSlot().AutoWidth()[Link(Pick(TEXT("下一份"),TEXT("Next")),FOnClicked::CreateLambda([this](){Turn(1);return FReply::Handled();}),false,1)];
 ElementBook::Bind(*Body,Left,Right,Foot,bSinglePage,bList,bNarrow,bShort);
}
FReply UForestTaskJournalWidget::NativeOnPreviewKeyDown(const FGeometry& G,const FKeyEvent& E)
{
 const FKey Key=E.GetKey();
 if((Key==EKeys::K || Key==EKeys::Escape) && Owner.IsValid()){Owner->CloseTaskJournal();return FReply::Handled();}
 if(Key==EKeys::Left || Key==EKeys::Right){Turn(Key==EKeys::Left?-1:1);return FReply::Handled();}
 if(Key==EKeys::J || Key==EKeys::M)
 {
  if(!E.IsRepeat()){if(Key==EKeys::J)OpenBook();else OpenMap();}
  return FReply::Handled();
 }
 return Super::NativeOnPreviewKeyDown(G,E);
}
TSharedRef<SWidget> UForestElementCodexWidget::RebuildWidget()
{
 SetIsFocusable(true);
 return ElementBook::Shell(Frame,Body,bSinglePage,FOnClicked::CreateLambda([this](){
  if(Owner.IsValid())Owner->Close();
  return FReply::Handled();
 }),false);
}
void UForestElementCodexWidget::NativeTick(const FGeometry& G,float DT)
{
 Super::NativeTick(G,DT);
 if(ElementBook::FitPage(G.GetLocalSize(),Frame,bSinglePage,bNarrow,bShort))Refresh();
}
void UForestElementCodexWidget::StartReading(bool FromWorkbench)
{
 bShowUse=FromWorkbench;
 bIndexOpen=bElementHelp=bReadFortune=false;
 UsesPage=0;
 Refresh();
}
void UForestElementCodexWidget::Turn(int32 Direction)
{
 if(!Owner.IsValid())return;
 auto* A=Owner.Get();
 UsesPage=0;bElementHelp=false;
 if(A->bDailyMajors && bIndexOpen && Direction<0){bIndexOpen=false;A->ShowDailyMajors(false);return;}
 if(A->bDailyMajors && bIndexOpen){bIndexOpen=false;Refresh();return;}
 bIndexOpen=false;A->TurnPage(Direction);
}
void UForestElementCodexWidget::Refresh()
{
 using namespace ElementBook;
 if(!Body || !Owner.IsValid())return;
 Body->ClearChildren();
 auto* A=Owner.Get();
 A->EnsureLanguage();
 auto* Alchemy=GetWorld()->GetSubsystem<UForestAlchemy>();
 const bool Daily=A->bDailyMajors;
 const bool Brewing=Alchemy && Alchemy->IsWorkbenchGuideSuspended();
 auto Left=SNew(SVerticalBox);
 auto Right=SNew(SVerticalBox);
 auto Foot=SNew(SHorizontalBox);
 auto Tabs=SNew(SHorizontalBox);
 auto AddNav=[this,&Foot](const FString& Label,FOnClicked Click,int32 Direction=0){
  Foot->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(bNarrow?1:10,0)[Link(Label,Click,false,Direction)];
 };
 const FLinearColor Colors[]={Color(TEXT("953D21")),Color(TEXT("3E5837")),Color(TEXT("265875")),Color(TEXT("533857"))};
 for(int32 I=0;I<4;++I)
 {
  const bool Active=Daily?I==3:A->SelectedElement==I;
  auto Label=SNew(SHorizontalBox);
  if(!bNarrow && I<3)Label->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(2,0,4,0)
   [SNew(SBox).WidthOverride(31).HeightOverride(31)[SNew(SImage).Image(ForestTheme::ElementIcon(I))]];
  Label->AddSlot().AutoWidth().VAlign(VAlign_Center)
   [Print(I==3?Pick(TEXT("日运"),TEXT("Fortunes")):ElementBook::Name(I),bShort?19:22,Colors[I])];
  Tabs->AddSlot().AutoWidth().Padding(bNarrow?1:5,0)
   [Action(SNew(SVerticalBox)
     +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(bNarrow?5:8,4)[Label]
     +SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(Active?3:1)[Rule(Active?Colors[I]:Brass.CopyWithNewOpacity(.32f))]],
    FOnClicked::CreateLambda([this,I](){
     if(!Owner.IsValid())return FReply::Handled();
     UsesPage=0;bElementHelp=false;bShowUse=false;
     bIndexOpen=I==3;
     if(I==3)Owner->ShowDailyMajors(true);
     else Owner->Select(I,Owner->SelectedElement==I?Owner->SelectedStrength:1);
     return FReply::Handled();
    }),Active,Colors[I])];
 }
 auto Bar=SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly).HAlign(HAlign_Center)[Tabs];
 const auto Cards=Daily?A->DailyCards():TArray<FAlchemyCardDefinition>();
 const auto Known=[Alchemy](const FAlchemyCardDefinition& D){return Alchemy && Alchemy->HasDiscoveredMajor(D.Id);};
 const auto* Selected=Cards.FindByPredicate([A,&Known](const auto& D){return D.Id==A->SelectedMajor && Known(D);});
 const auto* First=Cards.FindByPredicate(Known);
 if(Daily && !Selected){Selected=First;if(Selected)A->SelectedMajor=Selected->Id;else bIndexOpen=true;}
 const bool ShowList=bIndexOpen;
 auto Head=bSinglePage && !ShowList?Right:Left;
 Head->AddSlot().AutoHeight().Padding(0,0,0,14)[Bar];
 const FString Prev=Pick(TEXT("上一页"),TEXT("Prev")), Next=Pick(TEXT("下一页"),TEXT("Next"));
 AddNav(Daily && ShowList?Pick(TEXT("元素图鉴"),TEXT("Elements")):Prev,
  FOnClicked::CreateLambda([this](){Turn(-1);return FReply::Handled();}),-1);
 if(Daily)
 {
  int32 Seen=0;for(const auto& Card:Cards)if(Known(Card))++Seen;
  const FString Count=FString::Printf(TEXT("   %d / %d"),Seen,Cards.Num());
  Left->AddSlot().AutoHeight().HAlign(HAlign_Center)[Print(Pick(TEXT("大阿卡纳"),TEXT("Major Arcana"))+Count,bShort?23:29,Pine)];
  Left->AddSlot().AutoHeight().Padding(0,10,0,13)[Rule()];
  if(ShowList)
  {
   if(Cards.IsEmpty())Left->AddSlot().AutoHeight()[Print(Pick(TEXT("暂时读不到日运图鉴。"),TEXT("The fortune collection is unavailable.")),19)];
   const int32 Half=(Cards.Num()+1)/2;
   for(int32 Side=0;Side<2;++Side)
   {
    auto Page=Side==0 || bSinglePage?Left:Right;
    if(Side==1 && !bSinglePage)
    {
     Page->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0,14,0,12)[Print(Pick(TEXT("日运牌图鉴"),TEXT("Fortune collection")),bShort?23:29,Pine)];
     Page->AddSlot().AutoHeight().Padding(0,0,0,12)[Rule()];
    }
    const int32 Last=FMath::Min(Cards.Num(),(Side+1)*Half);
    const int32 Columns=bNarrow?4:6;
    for(int32 Start=Side*Half;Start<Last;Start+=Columns)
    {
     auto Strip=SNew(SHorizontalBox);
     for(int32 I=Start;I<FMath::Min(Start+Columns,Last);++I)
     {
      const FName Id=Cards[I].Id;
      const bool Found=Known(Cards[I]);
      auto Face=SNew(SVerticalBox)
       +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[PrintCard(Id,Found,bNarrow?133.f:bShort?144.f:181.f)]
       +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0,3)[Print(Id.ToString(),16,Found?Rust:Brass)];
      auto CardLink=Action(Face,FOnClicked::CreateLambda([this,Id,Found](){
        if(Found && Owner.IsValid()){
         bIndexOpen=false;bShowUse=false;Owner->SelectMajor(Id);
        }
        return FReply::Handled();
       }),Found && Id==A->SelectedMajor);
      CardLink->SetEnabled(Found);
      Strip->AddSlot().AutoWidth().Padding(bShort?4:9,4)[CardLink];
     }
     Page->AddSlot().AutoHeight()[SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly).HAlign(HAlign_Center)[Strip]];
    }
   }
   Left->AddSlot().AutoHeight().Padding(0,9)[Print(ForestAlchemyGuide::Introduction(),17,Brass)];
   if(Seen==0)Left->AddSlot().AutoHeight()[Print(Pick(TEXT("从药瓶中抽到一张日运，就能翻开它的书页。"),TEXT("Draw a fortune from a bottle to open its page.")),18)];
  }
  else if(Selected)
  {
   bReadFortune=true;
   const FName Id=Selected->Id;
   const FString Title=ForestAlchemyGuide::Name(Id,Selected->Name);
   auto Display=bSinglePage?Right:Left;
   Display->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0,5,0,11)
    [PrintCard(Id,true,bSinglePage?(bShowUse?166.f:256.f):bShort?288.f:413.f)];
   Display->AddSlot().AutoHeight().Padding(0,8,0,12)[Print(ForestAlchemyGuide::Introduction(),17,Brass)];
   Right->AddSlot().AutoHeight().Padding(0,4)[Print(Id.ToString()+TEXT("  ·  ")+(A->DailyCount(Id)>0?Pick(TEXT("今日持有"),TEXT("In your bag")):Pick(TEXT("已收录"),TEXT("Recorded"))),18,Brass)];
   Right->AddSlot().AutoHeight().Padding(0,0,0,10)[Print(Title,bShort?30:39,Pine)];
   Right->AddSlot().AutoHeight()[Rule()];
   if(!bShowUse)
   {
    Right->AddSlot().AutoHeight().Padding(0,18)[Print(ForestFortuneText::Verse(Id),22,Brass)];
    const FString Glance=ForestAlchemyGuide::Glance(Id);
    if(!Glance.IsEmpty())Right->AddSlot().AutoHeight().Padding(0,0,0,16)[Print(Glance,22)];
   }
   Right->AddSlot().AutoHeight().HAlign(HAlign_Left)[Link(bShowUse?Pick(TEXT("返回牌面"),TEXT("Back to card")):Pick(TEXT("炼药用法  ›"),TEXT("Brewing instructions  ›")),
    FOnClicked::CreateLambda([this](){bShowUse=!bShowUse;Refresh();return FReply::Handled();}),true)];
   if(bShowUse)
   {
    FForestMajorGuide Guide;
    auto* GI=GetWorld()->GetGameInstance();
    const bool Loaded=ForestAlchemyGuide::Major(GI?GI->GetSubsystem<UAlchemyGameplaySubsystem>():nullptr,Id,Guide);
    Right->AddSlot().AutoHeight().Padding(0,14,0,7)[Print(Pick(TEXT("占 1 个槽位"),TEXT("Uses 1 slot")),17,Brass)];
    Right->AddSlot().AutoHeight()[Print(Loaded?Guide.HowToUse:Pick(TEXT("暂时读不到这张牌的用法。"),TEXT("The instructions are unavailable.")),20)];
    if(Loaded)
    {
     const FString Labels[]={Pick(TEXT("试配示例"),TEXT("Example")),Pick(TEXT("放置提醒"),TEXT("Placement")),Pick(TEXT("前面接「恶魔」时"),TEXT("After the Devil"))};
     const FString Contents[]={Guide.Example,Guide.Caution,Guide.Reverse};
     for(int32 Index=0;Index<3;++Index)
     {
      Right->AddSlot().AutoHeight().Padding(0,16,0,4)[Print(Labels[Index],20,Rust)];
      Right->AddSlot().AutoHeight()[Print(Contents[Index],19)];
     }
     Right->AddSlot().AutoHeight().Padding(0,10)[Print(ForestAlchemyGuide::Notes(),17,Brass)];
    }
   }
   AddNav(Pick(TEXT("全部日运"),TEXT("All cards"))+Count,FOnClicked::CreateLambda([this](){bIndexOpen=true;Refresh();return FReply::Handled();}));
  }
 }
 else
 {
  const int32 Elem=A->SelectedElement;
  if(!bSinglePage || ShowList)
  {
   Left->AddSlot().AutoHeight().HAlign(HAlign_Center)[Print(ElementBook::Name(Elem)+Pick(TEXT("元素"),TEXT("")),bShort?24:30,Colors[Elem])];
   Left->AddSlot().AutoHeight().Padding(0,9)[Rule()];
   TSharedPtr<SHorizontalBox> Row;
   int32 Index=0;
   for(const auto& E:A->Entries)if(E.Element==ElementBook::Keys[Elem])
   {
    if(bNarrow || Index%2==0)Left->AddSlot().AutoHeight().Padding(0,3)[SAssignNew(Row,SHorizontalBox)];
    const int32 Level=E.Strength;
    const bool Active=Level==A->SelectedStrength;
    const FString Label=FString::Printf(TEXT("%02d   %s"),Level,*E.Title);
    Row->AddSlot().FillWidth(1).VAlign(VAlign_Center).Padding(3,0)
     [Action(SNew(SVerticalBox)
       +SVerticalBox::Slot().AutoHeight()
        [SNew(SHorizontalBox)
         +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(4,2,8,2)[ForestTheme::ItemIcon(Elem,Level,bShort?42:57)]
         +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[Print(Label,bShort?18:21,Active?Colors[Elem]:Ink)]]
       +SVerticalBox::Slot().AutoHeight()[Rule(Active?Colors[Elem]:Brass.CopyWithNewOpacity(.3f))],
       FOnClicked::CreateLambda([this,Elem,Level](){
        bIndexOpen=false;UsesPage=0;bElementHelp=false;if(Owner.IsValid())Owner->Select(Elem,Level);
        return FReply::Handled();
       }),Active,Colors[Elem])];
    ++Index;
   }
  }
  if(const auto* E=A->CurrentEntry())
  {
   Right->AddSlot().AutoHeight().Padding(0,5,0,16)
    [SNew(SHorizontalBox)
     +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,15,0)[ForestTheme::ItemIcon(Elem,E->Strength,bShort||bNarrow?66:96)]
     +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
      [SNew(SVerticalBox)
       +SVerticalBox::Slot().AutoHeight()[Print(FString::Printf(TEXT("%s   %02d"),*ElementBook::Name(Elem),E->Strength),18,Colors[Elem])]
       +SVerticalBox::Slot().AutoHeight()[Print(E->Title,bShort?29:36,Ink)]]];
   Right->AddSlot().AutoHeight().Padding(0,0,0,14)[Print(E->Description,bShort?19:22)];
   TArray<FString> Lines;E->Reference.ParseIntoArrayLines(Lines,true);
   const int32 Pages=FMath::Max(1,Lines.Num()/2);
   UsesPage=FMath::Clamp(UsesPage,0,Pages-1);
   if(!Lines.IsEmpty())
   {
    Right->AddSlot().AutoHeight().Padding(0,5)[Print(Lines[0],22,Colors[Elem])];
    Right->AddSlot().AutoHeight()[Rule()];
    for(int32 I=1+UsesPage*2;I<FMath::Min(Lines.Num(),3+UsesPage*2);++I)
     Right->AddSlot().AutoHeight().Padding(0,10,0,2)[Print(Lines[I],bShort?18:20)];
   }
   if(Pages>1 && !(bSinglePage && ShowList))
   {
    const FString Label=(UsesPage+1<Pages?Pick(TEXT("更多用途"),TEXT("More uses")):Pick(TEXT("返回首组"),TEXT("First uses")))+FString::Printf(TEXT("   %d / %d"),UsesPage+1,Pages);
    AddNav(Label,FOnClicked::CreateLambda([this,Pages](){UsesPage=(UsesPage+1)%Pages;Refresh();return FReply::Handled();}));
   }
   Right->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0,12,0,4)
    [Link(bElementHelp?Pick(TEXT("收起说明"),TEXT("Hide notes")):Pick(TEXT("怎样看档位？"),TEXT("How do levels work?")),
     FOnClicked::CreateLambda([this](){bElementHelp=!bElementHelp;Refresh();return FReply::Handled();}))];
   if(bElementHelp)
   {
    Right->AddSlot().AutoHeight().Padding(0,10)[Print(A->Introduction,18)];
    Right->AddSlot().AutoHeight()[Print(A->Notes,18)];
   }
  }
  else Right->AddSlot().AutoHeight()[Print(A->LoadError,18)];
  if(bSinglePage)
   AddNav(ShowList?Pick(TEXT("返回书页"),TEXT("Back to page")):Pick(TEXT("全部档位"),TEXT("All levels")),
    FOnClicked::CreateLambda([this](){bIndexOpen=!bIndexOpen;Refresh();return FReply::Handled();}));
  else Foot->AddSlot().AutoWidth().Padding(15,0).VAlign(VAlign_Center)[Print(FString::Printf(TEXT("%d / 10"),A->SelectedStrength),18,Brass)];
 }
 if(Brewing&&!bNarrow)AddNav(Pick(TEXT("回到调配"),TEXT("Back to brew")),FOnClicked::CreateLambda([this](){
  if(Owner.IsValid())Owner->Close();return FReply::Handled();}));
 if(!Daily || First)AddNav(Daily && ShowList?Pick(TEXT("阅读牌面"),TEXT("Read card")):Next,
  FOnClicked::CreateLambda([this](){Turn(1);return FReply::Handled();}),1);
 ElementBook::Bind(*Body,Left,Right,Foot,bSinglePage,ShowList,bNarrow,bShort);
}
FReply UForestElementCodexWidget::NativeOnPreviewKeyDown(const FGeometry& G,const FKeyEvent& E)
{
 if(Owner.IsValid())
 {
  if(E.GetKey()==EKeys::J || E.GetKey()==EKeys::Escape){Owner->Close();return FReply::Handled();}
  if(E.GetKey()==EKeys::Left || E.GetKey()==EKeys::Right){Turn(E.GetKey()==EKeys::Left?-1:1);return FReply::Handled();}
 }
 return Super::NativeOnPreviewKeyDown(G,E);
}

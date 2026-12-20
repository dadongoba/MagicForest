#include "ForestElementCodex.h"
#include "Brushes/SlateDynamicImageBrush.h"
#include "HAL/FileManager.h"
#include "ForestFortuneText.h"
#include "ForestFrontEnd.h"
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
 TSharedRef<STextBlock> Text(const FString& S,int32 Size=18,bool Bold=false)
 {return SNew(STextBlock).Text(FText::FromString(ForestLanguage::Display(S))).Font(ForestTheme::Font(Size,Bold)).ColorAndOpacity(ForestTheme::Ink).AutoWrapText(true);}
 TSharedRef<SWidget> Button(const FString& S,FOnClicked Click,bool Selected=false)
 {return SNew(SButton).ButtonStyle(&ForestTheme::SecondaryButton()).ContentPadding(FMargin(12,7)).ButtonColorAndOpacity(Selected?ForestTheme::SelectedPaper:FLinearColor::White).OnClicked(Click)[Text(S,16)];}

 const FLinearColor Pine=ForestWorkbenchStyle::Color(TEXT("354E3B"));
 const FLinearColor Brass=ForestWorkbenchStyle::Color(TEXT("855629"));
 TSharedRef<STextBlock> Print(const FString& Label,int32 Size,FLinearColor Color=ForestTheme::Ink)
 {
  return SNew(STextBlock).Text(FText::FromString(Label)).Font(ForestWorkbenchStyle::Font(Size))
   .ColorAndOpacity(Color).LineHeightPercentage(1.13f).AutoWrapText(true);
 }
 TSharedRef<SWidget> Rule()
 {
  return SNew(SBox).HeightOverride(1)[SNew(SImage).Image(FCoreStyle::Get().GetBrush("WhiteBrush")).ColorAndOpacity(ForestTheme::Edge)];
 }
 TSharedRef<SWidget> Link(const FString& Label,FOnClicked Click,bool Active=false)
 {
  static const auto Style=[](){
   FButtonStyle S=ForestTheme::SecondaryButton();
   S.SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0,1,0,0));
   S.SetNormal(*FCoreStyle::Get().GetBrush("NoBrush"));
   return S;
  }();
  return SNew(SButton).ButtonStyle(&Style).ContentPadding(FMargin(9,5)).Cursor(EMouseCursor::Hand)
   .OnClicked(Click).HAlign(HAlign_Center)
   [SNew(SVerticalBox)
    +SVerticalBox::Slot().AutoHeight()[Print(Label,18,Active?Pine:ForestTheme::Ink)]
    +SVerticalBox::Slot().AutoHeight().Padding(0,3,0,0)
     [SNew(SBox).HeightOverride(2)[SNew(SImage).Image(FCoreStyle::Get().GetBrush("WhiteBrush"))
       .ColorAndOpacity(Active?Brass:FLinearColor::Transparent)]]];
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
 if(bDailyMajors){const auto Cards=DailyCards();if(Cards.IsEmpty())return;int32 I=Cards.IndexOfByPredicate([this](const auto& D){return D.Id==SelectedMajor;});SelectMajor(Cards[FMath::Clamp((I==INDEX_NONE?0:I)+Direction,0,Cards.Num()-1)].Id);return;}
 const int32 Index=FMath::Clamp(SelectedElement*10+SelectedStrength-1+Direction,0,29);Select(Index/10,Index%10+1);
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
 return SNew(SOverlay)+SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(24)
 [SNew(SBox).WidthOverride(448).HeightOverride(580)
  [SNew(SBorder).BorderImage(ElementBook::PagePaper()).Padding(FMargin(42,36))
   [SNew(SVerticalBox)
    +SVerticalBox::Slot().AutoHeight()[ElementBook::Text(ForestLanguage::Translate(TEXT("委托手札")),28,true)]
    +SVerticalBox::Slot().FillHeight(1).Padding(0,20,0,0)[SNew(SScrollBox)+SScrollBox::Slot()[ElementBook::Text(A?A->TaskJournal():ForestLanguage::Translate(TEXT("正在读取委托记录。")),16)]]
    +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0,18,0,0)[ElementBook::Button(ForestLanguage::Pick(TEXT("合上 · K"),TEXT("Close · K")),FOnClicked::CreateLambda([this](){if(Owner.IsValid())Owner->CloseTaskJournal();return FReply::Handled();}))]]]];
}
FReply UForestTaskJournalWidget::NativeOnPreviewKeyDown(const FGeometry& G,const FKeyEvent& E)
{if((E.GetKey()==EKeys::K || E.GetKey()==EKeys::Escape) && Owner.IsValid()){Owner->CloseTaskJournal();return FReply::Handled();}return Super::NativeOnPreviewKeyDown(G,E);}

TSharedRef<SWidget> UForestElementCodexWidget::RebuildWidget()
{
 SetIsFocusable(true);
 return SNew(SOverlay)+SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
 [SAssignNew(Frame,SBox).WidthOverride(1160).HeightOverride(760)
  [SNew(SOverlay)
   +SOverlay::Slot()[SNew(SImage).Image(ElementBook::BoundArt(false)).Visibility(EVisibility::HitTestInvisible)]
   +SOverlay::Slot().Padding(0)[SAssignNew(Body,SVerticalBox)]
   +SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0,8,18,0)
    [SNew(SBox).WidthOverride(62).HeightOverride(62)
     [SNew(SButton).ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder")).ContentPadding(0).Cursor(EMouseCursor::Hand)
      .ToolTipText(FText::FromString(ForestLanguage::Pick(TEXT("合上书  J / Esc"),TEXT("Close book  J / Esc"))))
      .OnClicked_Lambda([this](){if(Owner.IsValid())Owner->Close();return FReply::Handled();})
      [SNew(SImage).Image(ElementBook::BoundArt(true))]]]]];

}
void UForestElementCodexWidget::NativeTick(const FGeometry& G,float DT)
{
 Super::NativeTick(G,DT);if(!Frame)return;const auto Size=G.GetLocalSize();if(Size.X<=0 || Size.Y<=0)return;
 const bool Landscape=Size.X>Size.Y*1.21;
 const float W=FMath::Max(1.f,FMath::Min3(1580.f,float(Size.X)-24.f,Landscape?(float(Size.Y)-16.f)*1.79f:float(Size.X)));
 Frame->SetWidthOverride(W);Frame->SetHeightOverride(FMath::Max(1.f,FMath::Min(Landscape?W*.56f:900.f,float(Size.Y)-16.f)));
 const bool Single=W<760.f||!Landscape,Narrow=W<560.f,Short=Size.Y<720.f;
 if(Single!=bSinglePage || Narrow!=bNarrow || Short!=bShort)
 {
  bSinglePage=Single;bNarrow=Narrow;bShort=Short;
  if(!Single)bIndexOpen=false;
  Refresh();
 }
}
void UForestElementCodexWidget::StartReading(bool FromWorkbench)
{
 bShowUse=FromWorkbench;
 bIndexOpen=bElementHelp=bReadFortune=false;
 Refresh();
}

void UForestElementCodexWidget::Refresh()
{
 if(!Body || !Owner.IsValid())return;
 Body->ClearChildren();
 auto* A=Owner.Get();
 A->EnsureLanguage();
 auto* Alchemy=GetWorld()->GetSubsystem<UForestAlchemy>();
 const bool Daily=A->bDailyMajors;
 const bool Brewing=Alchemy && Alchemy->IsWorkbenchGuideSuspended();
 auto L=[](const TCHAR* Z,const TCHAR* E){return ForestLanguage::Pick(Z,E);};
 using namespace ElementBook;
 auto Index=SNew(SVerticalBox);
 auto Sheet=SNew(SVerticalBox);
 auto Right=SNew(SVerticalBox);
 auto Tabs=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(6,2));
 for(int32 I=0;I<3;++I)
  Tabs->AddSlot()[Link(ElementBook::Name(I),FOnClicked::CreateLambda([this,I](){
   bIndexOpen=false;
   if(Owner.IsValid())Owner->Select(I,Owner->SelectedElement==I?Owner->SelectedStrength:1);
   return FReply::Handled();}),!Daily && A->SelectedElement==I)];
 Tabs->AddSlot()[Link(L(TEXT("日运"),TEXT("Fortunes")),FOnClicked::CreateLambda([this](){
  bIndexOpen=false;if(Owner.IsValid())Owner->OpenTodayMajors();return FReply::Handled();
 }),Daily)];

 auto Scroll=SNew(SVerticalBox);
 auto Head=SNew(SVerticalBox);
 Head->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0,0,bSinglePage?48:0,8)[Tabs];
 if(Daily)
 {
  const auto Cards=A->DailyCards();
  if(!Cards.ContainsByPredicate([A](const auto& C){return C.Id==A->SelectedMajor;}))
   A->SelectedMajor=Cards.IsEmpty()?NAME_None:Cards[0].Id;
  int32 Seen=0;
  auto Shelf=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(7,9));
  for(const auto& D:Cards)
  {
   const bool Known=Alchemy && Alchemy->HasDiscoveredMajor(D.Id);
   const bool Current=A->SelectedMajor==D.Id;
   if(Known)++Seen;
   auto Tile=SNew(SButton).ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder"))
    .ContentPadding(0).Cursor(EMouseCursor::Hand)
    .OnClicked_Lambda([this,Id=D.Id](){bIndexOpen=false;if(Owner.IsValid())Owner->SelectMajor(Id);return FReply::Handled();});
   const TWeakPtr<SButton> WeakTile=Tile;
   Tile->SetContent(SNew(SBorder).Padding(3).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
    .BorderBackgroundColor_Lambda([WeakTile,Current](){
     const auto T=WeakTile.Pin();
     return Current?ElementBook::Pine:(T && T->IsHovered()?ForestTheme::Edge:FLinearColor::Transparent);
    })[PrintCard(D.Id,Known,bShort?106.f:135.f)]);
   Shelf->AddSlot()[Tile];
  }
  Head->AddSlot().AutoHeight()[Print(FString::Format(*L(TEXT("日运图鉴    {0} / {1}"),TEXT("Fortunes    {0} / {1}")),{Seen,Cards.Num()}),bSinglePage?23:28,Pine)];
  // One note for the whole collection. It never belongs to a selected card.
  Head->AddSlot().AutoHeight().Padding(0,9,0,14)[Print(ForestAlchemyGuide::Introduction(),17,Brass)];
  Index->AddSlot().AutoHeight().Padding(0,8,0,0)[Shelf];
  if(const auto* D=Cards.FindByPredicate([A](const auto& Item){return Item.Id==A->SelectedMajor;}))
  {
   const bool Known=Alchemy && Alchemy->HasDiscoveredMajor(D->Id);
   if(Known && !(bSinglePage && bIndexOpen))bReadFortune=true;
   const bool Use=Known && bShowUse;
   auto Summary=SNew(SVerticalBox);
   const FString Title=Known?D->Id.ToString()+TEXT("   ")+ForestAlchemyGuide::Name(D->Id,D->Name):L(TEXT("尚未遇见"),TEXT("Undiscovered"));
   Summary->AddSlot().AutoHeight()[Print(Title,bNarrow?24:30,Pine)];
   if(Known)
   {
    const bool Held=A->DailyCount(D->Id)>0;
    Summary->AddSlot().AutoHeight().Padding(0,6,0,12)[Print(Held?L(TEXT("今日持有"),TEXT("In your bag")):L(TEXT("已收录"),TEXT("Recorded")),17,Brass)];
    Summary->AddSlot().AutoHeight()[Rule()];
    if(!Use)
    {
     const FString Glance=ForestAlchemyGuide::Glance(D->Id);
     Summary->AddSlot().AutoHeight().Padding(0,16,0,12)[Print(Glance.IsEmpty()?ForestFortuneText::Verse(D->Id):Glance,21)];
    }
    Summary->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0,6)
     [Button(Use?L(TEXT("返回牌面"),TEXT("Back to card")):L(TEXT("炼药用法"),TEXT("Brewing instructions")),
      FOnClicked::CreateLambda([this](){bShowUse=!bShowUse;Refresh();return FReply::Handled();}))];
   }
   else Summary->AddSlot().AutoHeight().Padding(0,14)[Print(L(TEXT("从药瓶中抽到这张牌，它就会留在书里。"),TEXT("Draw this card from a bottle to add it to your book.")),19)];
   const float H=Use?(bNarrow?174.f:222.f):(bNarrow?258.f:bShort?332.f:446.f);
   auto Art=PrintCard(D->Id,Known,H);
   auto Feature=SNew(SHorizontalBox);
   Feature->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,bNarrow?14:32,0)[Art];
   Feature->AddSlot().FillWidth(1).VAlign(VAlign_Center)[Summary];
   Sheet->AddSlot().AutoHeight().Padding(0,Use?6:18,0,16)[Feature];
   if(Use)
   {
    FForestMajorGuide Guide;
    auto* GI=GetWorld()->GetGameInstance();
    const bool Loaded=ForestAlchemyGuide::Major(GI?GI->GetSubsystem<UAlchemyGameplaySubsystem>():nullptr,D->Id,Guide);
    Sheet->AddSlot().AutoHeight()[Rule()];
    Sheet->AddSlot().AutoHeight().Padding(0,12,0,6)
     [Print(L(TEXT("占 1 个槽位"),TEXT("Uses 1 slot")),17,Brass)];
    Sheet->AddSlot().AutoHeight()[Print(Loaded?Guide.HowToUse:L(TEXT("暂时读不到这张牌的用法。"),TEXT("The instructions are unavailable.")),20)];
    if(Loaded)
    {
     const FString Titles[]={L(TEXT("试配示例"),TEXT("Example")),L(TEXT("放置提醒"),TEXT("Placement")),L(TEXT("前面接「恶魔」时"),TEXT("After the Devil"))};
     const FString Texts[]={Guide.Example,Guide.Caution,Guide.Reverse};
     for(int32 I=0;I<3;++I)
     {
      Sheet->AddSlot().AutoHeight().Padding(0,18,0,5)[Print(Titles[I],20,Pine)];
      Sheet->AddSlot().AutoHeight()[Print(Texts[I],18)];
     }
     Sheet->AddSlot().AutoHeight().Padding(0,16,0,4)[Print(ForestAlchemyGuide::Notes(),17,Brass)];
    }
   }
  }
  else Sheet->AddSlot().AutoHeight()[Print(L(TEXT("暂时读不到日运图鉴。"),TEXT("The fortune collection is unavailable.")),19)];
 }
 else
 {
  Head->AddSlot().AutoHeight().Padding(0,0,0,12)[Print(L(TEXT("元素手札"),TEXT("Element handbook")),26,Pine)];
  auto Grid=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(5,5));
  for(const auto& E:A->Entries)if(E.Element==ElementBook::Keys[A->SelectedElement])
  {
   const int32 Level=E.Strength;
   const bool Active=Level==A->SelectedStrength;
   const auto Label=FString::Printf(TEXT("%02d  %s"),Level,*E.Title);
   Grid->AddSlot()[SNew(SBox).WidthOverride(bShort?139:191).MinDesiredHeight(bShort?44:60)
    [SNew(SButton).ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder")).ContentPadding(0)
     .OnClicked_Lambda([this,Level](){bIndexOpen=false;if(Owner.IsValid())Owner->Select(Owner->SelectedElement,Level);return FReply::Handled();})
     [SNew(SBorder).BorderImage(ForestTheme::Fill()).BorderBackgroundColor(Active?FLinearColor(.42f,.13f,.02f,.15f):FLinearColor::Transparent).Padding(3)
      [SNew(SHorizontalBox)
       +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ForestTheme::ItemIcon(A->SelectedElement,Level,bShort?33:44)]
       +SHorizontalBox::Slot().FillWidth(1).Padding(5,0).VAlign(VAlign_Center)[Print(Label,bShort?16:18,Active?Brass:ForestTheme::Ink)]]]]];
  }
  Index->AddSlot().AutoHeight()[Grid];
  if(const auto* E=A->CurrentEntry())
  {
   Sheet->AddSlot().AutoHeight().Padding(0,12,0,18)
    [SNew(SHorizontalBox)
     +SHorizontalBox::Slot().AutoWidth().Padding(0,0,14,0)[ForestTheme::ItemIcon(A->SelectedElement,E->Strength,54)]
     +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[Print(FString::Printf(TEXT("%s %d   %s"),*ElementBook::Name(A->SelectedElement),E->Strength,*E->Title),26,Pine)]];
   Sheet->AddSlot().AutoHeight().Padding(0,0,0,18)[Print(E->Description,20)];
   Sheet->AddSlot().AutoHeight().Padding(0,0,0,20)[Print(E->Reference,19)];
   Sheet->AddSlot().AutoHeight().HAlign(HAlign_Left)[Link(bElementHelp?L(TEXT("收起说明"),TEXT("Hide notes")):L(TEXT("怎样看档位？"),TEXT("How do levels work?")),
    FOnClicked::CreateLambda([this](){bElementHelp=!bElementHelp;Refresh();return FReply::Handled();}))];
   if(bElementHelp)
   {
    Sheet->AddSlot().AutoHeight().Padding(0,12)[Print(A->Introduction,18)];
    Sheet->AddSlot().AutoHeight()[Print(A->Notes,18)];
   }
  }
  else Sheet->AddSlot().AutoHeight()[Print(A->LoadError,18)];
 }
 auto Spread=SNew(SHorizontalBox);
 if(bSinglePage)
 {
  Scroll->AddSlot().AutoHeight()[Head];
  Scroll->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0,0,0,8)
   [Link(bIndexOpen?L(TEXT("返回书页"),TEXT("Back to page")):(Daily?L(TEXT("全部牌面"),TEXT("All cards")):L(TEXT("全部档位"),TEXT("All levels"))),
    FOnClicked::CreateLambda([this](){bIndexOpen=!bIndexOpen;Refresh();return FReply::Handled();}),bIndexOpen)];
  Scroll->AddSlot().AutoHeight()[bIndexOpen?Index:Sheet];
 }
 else
 {
  auto Left=SNew(SVerticalBox);
  Left->AddSlot().AutoHeight()[Head];
  Left->AddSlot().AutoHeight().Padding(0,0,0,10)[Rule()];
  Left->AddSlot().FillHeight(1)[SNew(SScrollBox)+SScrollBox::Slot()[Index]];
  Spread->AddSlot().FillWidth(1).Padding(0,0,bShort?20:35,0)[Left];
  Scroll->AddSlot().AutoHeight()[Sheet];
 }
 Right->AddSlot().FillHeight(1)[SNew(SScrollBox)+SScrollBox::Slot()[Scroll]];
 Spread->AddSlot().FillWidth(1).Padding(bSinglePage?0:bShort?20:36,0,0,0)[Right];
 auto Footer=SNew(SHorizontalBox);
 auto Turn=[this](int32 Dir){return FOnClicked::CreateLambda([this,Dir](){
  bIndexOpen=false;if(Owner.IsValid())Owner->TurnPage(Dir);return FReply::Handled();});};
 Footer->AddSlot().AutoWidth()[Link(L(TEXT("← 上一页"),TEXT("← Prev")),Turn(-1),true)];
 Footer->AddSlot().FillWidth(1).HAlign(HAlign_Center).VAlign(VAlign_Center)
  [Print(Daily?A->SelectedMajor.ToString():FString::Printf(TEXT("%d / 10"),A->SelectedStrength),17,Brass)];
 if(Brewing&&!bNarrow)Footer->AddSlot().AutoWidth()[Link(L(TEXT("回到调配"),TEXT("Back to brew")),FOnClicked::CreateLambda([this](){
  if(Owner.IsValid())Owner->Close();return FReply::Handled();}))];
 Footer->AddSlot().AutoWidth()[Link(L(TEXT("下一页 →"),TEXT("Next →")),Turn(1),true)];
 Body->AddSlot().FillHeight(1).Padding(bShort?52:91,bShort?53:80,bShort?59:99,0)[Spread];
 Body->AddSlot().AutoHeight().Padding(bNarrow?29:bShort?69:125,4,bNarrow?29:bShort?69:125,bShort?46:86)[Footer];

}

FReply UForestElementCodexWidget::NativeOnPreviewKeyDown(const FGeometry& G,const FKeyEvent& E)
{
 if(Owner.IsValid())
 {
  if(E.GetKey()==EKeys::J || E.GetKey()==EKeys::Escape){Owner->Close();return FReply::Handled();}
  if(E.GetKey()==EKeys::Left){Owner->TurnPage(-1);return FReply::Handled();}
  if(E.GetKey()==EKeys::Right){Owner->TurnPage(1);return FReply::Handled();}
 }
 return Super::NativeOnPreviewKeyDown(G,E);
}

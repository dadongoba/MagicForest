#include "ForestTutorial.h"
#include "ForestFrontEnd.h"
#include "ForestOpeningPolicy.h"
#include "ForestNarrativePanel.h"
#include "ForestUITheme.h"
#include "ForestLanguage.h"
#include "ForestNPCInteraction.h"
#include "ForestHarvestMagic.h"
#include "ForestElementCodex.h"
#include "ForestAlchemy.h"
#include "Kismet/GameplayStatics.h"
#include "Components/SceneComponent.h"
#include "EngineUtils.h"
#include "Engine/GameInstance.h"
#include "Engine/Level.h"
#include "Engine/StaticMeshActor.h"
#include "InputCoreTypes.h"
#include "GameFramework/PlayerController.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Text/SRichTextBlock.h"
#include "Styling/SlateStyle.h"
#include "Widgets/Input/SButton.h"
namespace
{
 DEFINE_LOG_CATEGORY_STATIC(LogForestTutorial, Log, All);
 struct FNote{FString Title,Body,Next,Action;};
 FNote Note(FName Id,int32 Remaining=2)
 {
  auto L=[](const TCHAR* C,const TCHAR* E){return ForestLanguage::Pick(C,E);};
  if(Id==TEXT("draw"))return {L(TEXT("林间小屋"),TEXT("The forest cabin")),L(TEXT("你在一间陌生的林间小屋中醒来。屋内陈设简单，却备齐了女巫炼药所需的器具。\n\n工作台上的药瓶正泛着微光。按照女巫的惯例，每天的第一件事，便是抽取当日的日运。"),TEXT("You wake in an unfamiliar cabin in the forest. It is simply furnished, but has everything a witch needs to brew potions.\n\nThe bottles on the worktable glow faintly. By a witch's custom, the first act of each day is to draw the day's fortunes.")),L(TEXT("靠近药瓶，按 E 抽取日运。"),TEXT("Approach a bottle and press E to draw a fortune.")),L(TEXT("看看药瓶 · Enter"),TEXT("Look at the bottles · Enter"))};
  if(Id==TEXT("more"))
  {
   const int32 Count=FMath::Max(0,Remaining);
   const FString Quantity=ForestLanguage::IsEnglish()?(Count==1?FString::Printf(TEXT("<Count>%d more fortune</>"),Count):FString::Printf(TEXT("<Count>%d more fortunes</>"),Count)):FString::Printf(TEXT("<Count>%d 张日运</>"),Count);
   return {FString(),FString::Format(*L(TEXT("工作台上还有其他药瓶。今天还可以抽取 {0}，不妨再去碰一碰运气。"),TEXT("There are other bottles on the worktable. You can draw {0} today. Why not try your luck again?")),{Quantity}),FString(),L(TEXT("继续 · Enter"),TEXT("Continue · Enter"))};
  }
  return {L(TEXT("出门看看"),TEXT("Time to head outside")),L(TEXT("接下来该出门了。女巫总要认识自己的邻居，听听他们有什么烦恼，又有什么事需要你的魔法帮忙。\n\n而且你还不知道自己身处何方，正好找个人打听一番。"),TEXT("It is time to head outside. A witch should get to know her neighbours, hear what is troubling them, and find out where her magic is needed.\n\nBesides, you still do not know where you are. This is a good chance to ask someone.")),L(TEXT("走出小屋，探索森林。"),TEXT("Leave the cabin and explore the forest.")),L(TEXT("出门看看 · Enter"),TEXT("Head outside · Enter"))};
 }
 const FSlateStyleSet& NarrativeTextStyles()
 {
  static TUniquePtr<FSlateStyleSet> Styles=[](){auto S=MakeUnique<FSlateStyleSet>(TEXT("ForestOpeningText"));
   const FTextBlockStyle Normal=FTextBlockStyle().SetFont(ForestNarrativePanel::Font(18)).SetColorAndOpacity(ForestTheme::Ink);
   S->Set(TEXT("Normal"),Normal);S->Set(TEXT("Count"),FTextBlockStyle(Normal).SetFont(ForestTheme::Font(22,true)));return S;}();return *Styles;
 }
}
TSharedRef<SWidget> UForestTutorialWidget::RebuildWidget()
{
 SetIsFocusable(true);auto Text=[](const FString& S,int Size){return SNew(STextBlock).Text(FText::FromString(S)).Font(ForestNarrativePanel::Font(Size)).ColorAndOpacity(ForestTheme::Ink).AutoWrapText(true);};
 auto Header=SNew(SVerticalBox).Visibility(Heading.IsEmpty()?EVisibility::Collapsed:EVisibility::Visible)+SVerticalBox::Slot().AutoHeight()[Text(ForestLanguage::Pick(TEXT("第一天 · 小屋里的准备"),TEXT("Day one · Before you leave")),12)]+SVerticalBox::Slot().AutoHeight().Padding(0,6)[Text(Heading,22)];
 auto Footer=SNew(SVerticalBox)+SVerticalBox::Slot().AutoHeight().Padding(0,0,0,12)[SNew(SBox).Visibility(Next.IsEmpty()?EVisibility::Collapsed:EVisibility::Visible)[Text(Next,16)]]+SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)[SNew(SButton).Tag(TEXT("TutorialContinue")).ButtonStyle(&ForestTheme::PrimaryButton()).ContentPadding(FMargin(20,10)).OnClicked_Lambda([this](){if(Owner.IsValid())Owner->Dismiss(true);return FReply::Handled();})[SNew(STextBlock).Text(FText::FromString(Action)).Font(ForestNarrativePanel::Font(16)).ColorAndOpacity(ForestTheme::OnMoss)]];
 return SNew(SOverlay)+SOverlay::Slot()[SNew(SBorder).BorderImage(ForestTheme::Fill()).BorderBackgroundColor(FLinearColor(0,0,0,.35f))]+SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(24)[SAssignNew(Frame,SBox).WidthOverride(1000).HeightOverride(580)[SNew(SForestPaperBorder).Padding(FMargin(32,30,32,42))[ForestNarrativePanel::Content(Header,SNew(SRichTextBlock).Text(FText::FromString(Prose)).TextStyle(&NarrativeTextStyles().GetWidgetStyle<FTextBlockStyle>(TEXT("Normal"))).DecoratorStyleSet(&NarrativeTextStyles()).AutoWrapText(true),Footer)]]];
}
void UForestTutorialWidget::NativeTick(const FGeometry& G,float DT){Super::NativeTick(G,DT);const auto S=G.GetLocalSize();if(Frame&&S.X>0&&S.Y>0){const float W=FMath::Max(1.f,FMath::Min(1000.f,float(S.X)-48));Frame->SetWidthOverride(W);Frame->SetHeightOverride(FMath::Max(1.f,FMath::Min(Heading.IsEmpty()?(W<700?340.f:260.f):(W<700?660.f:580.f),float(S.Y)-48)));}}
FReply UForestTutorialWidget::NativeOnPreviewKeyDown(const FGeometry& G,const FKeyEvent& E){if(E.GetKey()==EKeys::Enter || E.GetKey()==EKeys::Escape){if(Owner.IsValid())Owner->Dismiss(E.GetKey()!=EKeys::Escape);return FReply::Handled();}return Super::NativeOnPreviewKeyDown(G,E);}
bool UForestTutorial::Blocking(const UObject* Context){auto* S=Context&&Context->GetWorld()?Context->GetWorld()->GetSubsystem<UForestTutorial>():nullptr;return S&&S->Widget;}
void UForestTutorial::UpdateCabinDoor(const UForestAlchemy& Alchemy)
{
 ForestOpening::FState State;
 State.FirstDay = Alchemy.GetDay() == 1 && !Alchemy.IsCampaignCompleted();
 State.DrawCount = Alchemy.GetTodayDrawCount();
 State.DrawGoal = Alchemy.GetMaxDailyDraws();
 State.RevealOpen = Alchemy.IsMajorDrawRevealOpen();
 if (!ForestOpening::ShouldCloseCabinDoor(State))
 {
  RestoreCabinDoor();
  return;
 }

 const double Now = GetWorld()->GetRealTimeSeconds();
 if (CabinDoor.IsValid() || Now < NextCabinDoorSearch)
 {
  return;
 }
 NextCabinDoorSearch = Now + 0.25;

 // EntranceAreas_Plane_042 is an editor label. The serialized actor name also exists in cooked levels.
 static const FName DoorName(TEXT("StaticMeshActor_UAID_8045DDF8299B98F001_1241089410"));
 static const FName CabinWorldName(TEXT("Witch_House"));
 for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
 {
  AStaticMeshActor* Door = *It;
  if (Door->GetFName() != DoorName ||
      Door->GetLevel()->GetOuter()->GetFName() != CabinWorldName)
  {
   continue;
  }

  USceneComponent* Root = Door->GetRootComponent();
  CabinDoorOpenRotation = Door->GetActorRotation();
  CabinDoorOriginalMobility = Root->Mobility;
  Root->SetMobility(EComponentMobility::Movable);
  FRotator ClosedRotation = CabinDoorOpenRotation;
  ClosedRotation.Yaw = -38.460242;
  if (Door->SetActorRotation(ClosedRotation, ETeleportType::TeleportPhysics))
  {
   CabinDoor = Door;
   UE_LOG(LogForestTutorial, Display, TEXT("Closing tutorial cabin door at yaw %.6f"), Door->GetActorRotation().Yaw);
  }
  else
  {
   Root->SetMobility(CabinDoorOriginalMobility);
  }
  return;
 }
}

void UForestTutorial::RestoreCabinDoor()
{
 if (AActor* Door = CabinDoor.Get())
 {
  Door->SetActorRotation(CabinDoorOpenRotation, ETeleportType::TeleportPhysics);
  Door->GetRootComponent()->SetMobility(CabinDoorOriginalMobility);
  UE_LOG(LogForestTutorial, Display, TEXT("Restoring tutorial cabin door at yaw %.6f"), Door->GetActorRotation().Yaw);
 }
 CabinDoor.Reset();
}

void UForestTutorial::Tick(float)
{
 auto* A=GetWorld()->GetSubsystem<UForestAlchemy>();
 if(A && GetWorld()->HasBegunPlay())UpdateCabinDoor(*A);
 if(GetWorld()->IsPaused() || !UForestFrontEnd::Playing(this))return;
 if(Widget || GetWorld()->GetTimeSeconds()<ReadyAt || ForestLanguage::NeedsInitialChoice() || ForestLanguage::IsChoosing())return;
 auto* PC=UGameplayStatics::GetPlayerController(this,0);if(!PC||!PC->GetPawn()||!A||A->GetDay()!=1||A->IsCampaignCompleted()||A->GetCabinPresence()!=1)return;
 auto* B=GetWorld()->GetSubsystem<UForestElementCodex>();auto* H=GetWorld()->GetSubsystem<UForestHarvestMagic>();
 if(B&&B->IsOpen()&&B->bDailyMajors&&A->GetTodayDrawCount()>0 && A->HasDiscoveredMajor(B->SelectedMajor))
 {if(GuideVisibleSince<0)GuideVisibleSince=GetWorld()->GetTimeSeconds();if(GetWorld()->GetTimeSeconds()-GuideVisibleSince>.75)A->SaveOpeningProgress(TEXT("viewed"));}else GuideVisibleSince=-1;
 if(A->IsWorkbenchOpen() || (H&&(H->IsInventoryOpen()||H->IsNoticeVisible())) || (B&&(B->IsOpen()||B->IsTaskJournalOpen())))return;
 for(TActorIterator<AForestNPCInteraction> I(GetWorld());I;++I)if(I->IsDialogueOpen()||I->IsFinderActive())return;
 ForestOpening::FState State;State.FirstDay=true;State.Awake=A->IsCabinSpawnReady();State.Inside=true;State.DrawCount=A->GetTodayDrawCount();State.DrawGoal=A->GetMaxDailyDraws();State.RevealOpen=A->IsMajorDrawRevealOpen();
 State.GuideViewed=A->HasOpeningProgress(TEXT("viewed"));State.DrawNote=A->HasOpeningProgress(TEXT("draw"))||Dismissed.Contains(TEXT("draw"));State.RemainingNote=A->HasOpeningProgress(TEXT("more"))||Dismissed.Contains(TEXT("more"));State.LeaveNote=A->HasOpeningProgress(TEXT("leave_full"))||Dismissed.Contains(TEXT("leave_full"));
 const auto Step=ForestOpening::Next(State);if(Step==ForestOpening::ENote::None)return;
 Current=Step==ForestOpening::ENote::Draw?TEXT("draw"):Step==ForestOpening::ENote::Remaining?TEXT("more"):TEXT("leave_full");const auto N=Note(Current,FMath::Max(0,(State.DrawGoal>0?State.DrawGoal:3)-State.DrawCount));
 Widget=CreateWidget<UForestTutorialWidget>(PC);if(!Widget){Current=NAME_None;return;}Player=PC;OldCursor=PC->bShowMouseCursor;Widget->Owner=this;Widget->Heading=N.Title;Widget->Prose=N.Body;Widget->Next=N.Next;Widget->Action=N.Action;Widget->AddToViewport(450);PC->StopMovement();PC->SetIgnoreMoveInput(true);PC->SetIgnoreLookInput(true);PC->bShowMouseCursor=true;FInputModeUIOnly Mode;Mode.SetWidgetToFocus(Widget->TakeWidget());PC->SetInputMode(Mode);
}
void UForestTutorial::Dismiss(bool UseAction)
{
 const FName Id=Current;if(Widget){Dismissed.Add(Id);if(auto* A=GetWorld()->GetSubsystem<UForestAlchemy>())A->SaveOpeningProgress(Id);}Close();

}
void UForestTutorial::Close()
{
 if(!Widget)return;Widget->RemoveFromParent();Widget=nullptr;Current=NAME_None;ReadyAt=GetWorld()->GetTimeSeconds()+.6;
 if(auto* PC=Player.Get()){PC->SetIgnoreMoveInput(false);PC->SetIgnoreLookInput(false);PC->bShowMouseCursor=OldCursor;PC->SetInputMode(FInputModeGameOnly());}Player.Reset();
}
void UForestTutorial::Deinitialize(){Close();Super::Deinitialize();}
TStatId UForestTutorial::GetStatId() const{RETURN_QUICK_DECLARE_CYCLE_STAT(UForestTutorial,STATGROUP_Tickables);}
FString UForestTutorial::RunChecks()
{
 bool OK=true;int Count=0;const FString Before=ForestLanguage::Current();
 for(FName Id:{FName(TEXT("draw")),FName(TEXT("more")),FName(TEXT("leave_full"))})for(const FString Language:{TEXT("zh-Hans"),TEXT("en")})
 {
#if WITH_EDITOR
 ForestLanguage::WithPreviewLanguage(Language,[&](){const auto N=Note(Id);OK&=(Id==TEXT("more")||(!N.Title.IsEmpty()&&!N.Next.IsEmpty()))&&!N.Body.IsEmpty()&&!N.Action.IsEmpty();const auto Single=Note(TEXT("more"),1);OK&=Single.Body.Contains(ForestLanguage::IsEnglish()?TEXT("<Count>1 more fortune</>"):TEXT("<Count>1 张日运</>"));++Count;});
#endif
 }
 auto* Original=NewObject<UForestAlchemySave>();Original->Day=1;Original->OpeningTutorialProgress.Add(TEXT("draw"));Original->OpeningTutorialProgress.Add(TEXT("viewed"));TArray<uint8> Bytes;
 bool RoundTrip=UGameplayStatics::SaveGameToMemory(Original,Bytes);auto* Loaded=RoundTrip?Cast<UForestAlchemySave>(UGameplayStatics::LoadGameFromMemory(Bytes)):nullptr;RoundTrip=Loaded&&Loaded->Day==1&&Loaded->OpeningTutorialProgress.Contains(TEXT("viewed"))&&!Loaded->OpeningTutorialProgress.Contains(TEXT("leave"))&&Loaded->Brews.IsEmpty();
 return FString::Printf(TEXT("{\"passed\":%s,\"localized_notes\":%d,\"progress_save_roundtrip\":%s,\"preference_unchanged\":%s}"),OK&&RoundTrip&&Before==ForestLanguage::Current()?TEXT("true"):TEXT("false"),Count,RoundTrip?TEXT("true"):TEXT("false"),Before==ForestLanguage::Current()?TEXT("true"):TEXT("false"));
}
#if WITH_EDITOR
#include "ForestMajorDrawWidget.h"
#include "Slate/WidgetRenderer.h"
#include "Framework/Application/SlateApplication.h"
#include "Interfaces/ISlateRHIRendererModule.h"
#include "Modules/ModuleManager.h"
#include "Engine/TextureRenderTarget2D.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"
#include "RHI.h"
#include "Widgets/SNullWidget.h"
#endif
FString UForestTutorial::CaptureChecks()
{
#if WITH_EDITOR
 if(GUsingNullRHI)return TEXT("{\"passed\":false,\"error\":\"real RHI required\"}");
 if(!FSlateApplication::IsInitialized()){auto& M=FModuleManager::LoadModuleChecked<ISlateRHIRendererModule>(TEXT("SlateRHIRenderer"));FSlateApplication::InitializeAsStandaloneApplication(M.CreateSlateRHIRenderer());}
 auto* W=UWorld::CreateWorld(EWorldType::Game,false);W->SetGameInstance(NewObject<UGameInstance>());FWidgetRenderer Renderer(false);const FString Dir=FPaths::ProjectSavedDir()/TEXT("OpeningTutorialPreview");IFileManager::Get().MakeDirectory(*Dir,true);bool OK=true;TArray<TSharedPtr<FJsonValue>> Rows;const FString Before=ForestLanguage::Current();
 for(const FString Locale:{TEXT("zh-Hans"),TEXT("en")})ForestLanguage::WithPreviewLanguage(Locale,[&](){for(FVector2D Size:{FVector2D(1280,800),FVector2D(720,900)})for(FName Id:{FName(TEXT("draw")),FName(TEXT("more")),FName(TEXT("leave_full")),FName(TEXT("first_card"))})
 {
  TSharedRef<SWidget> Slate=SNullWidget::NullWidget;
  if(Id==TEXT("first_card")){auto* Widget=NewObject<UForestMajorDrawWidget>(W);Widget->Configure(TEXT("0"),ForestLanguage::Pick(TEXT("愚者"),TEXT("The Fool")),TEXT("MUST_NOT_APPEAR_IN_FIRST_DRAW"),1,1,1,3,true);Widget->Initialize();Slate=Widget->TakeWidget();Widget->NativeTick(FGeometry::MakeRoot(FVector2f(Size),FSlateLayoutTransform()),.7);}
  else{const auto N=Note(Id);auto* Widget=NewObject<UForestTutorialWidget>(W);Widget->Heading=N.Title;Widget->Prose=N.Body;Widget->Next=N.Next;Widget->Action=N.Action;Widget->Initialize();Slate=Widget->TakeWidget();Widget->NativeTick(FGeometry::MakeRoot(FVector2f(Size),FSlateLayoutTransform()),0);}
  auto* RT=FWidgetRenderer::CreateTargetFor(Size,TF_Bilinear,true);for(int Pass=0;Pass<4;++Pass){Slate->SlatePrepass();Renderer.DrawWidget(RT,Slate,Size,0);FlushRenderingCommands();}
  TArray<FColor> Pixels;RT->GameThread_GetRenderTargetResource()->ReadPixels(Pixels);TArray64<uint8> PNG;FImageUtils::PNGCompressImageArray(Size.X,Size.Y,Pixels,PNG);const FString File=FString::Printf(TEXT("%s_%s_%d_%d.png"),*Locale,*Id.ToString(),int(Size.X),int(Size.Y));bool Passed=FFileHelper::SaveArrayToFile(PNG,*(Dir/File));
  TFunction<TSharedPtr<SWidget>(TSharedRef<SWidget>)> Find=[&](TSharedRef<SWidget> Node)->TSharedPtr<SWidget>{if(Node->GetTag()==(Id==TEXT("first_card")?TEXT("FirstFortuneGuide"):TEXT("TutorialContinue")))return Node;auto* Children=Node->GetChildren();for(int I=0;I<Children->Num();++I)if(auto R=Find(Children->GetChildAt(I)))return R;return nullptr;};
  auto Button=Find(Slate);Passed&=Button.IsValid();
  if(Id==TEXT("first_card")){TFunction<bool(TSharedRef<SWidget>)> NoDuplicate=[&](TSharedRef<SWidget> Node){if(Node->GetTypeAsString()==TEXT("STextBlock")&&StaticCastSharedRef<STextBlock>(Node)->GetText().ToString().Contains(TEXT("MUST_NOT_APPEAR_IN_FIRST_DRAW")))return false;auto* Children=Node->GetChildren();for(int I=0;I<Children->Num();++I)if(!NoDuplicate(Children->GetChildAt(I)))return false;return true;};Passed&=NoDuplicate(Slate);}if(Button){const auto G=Button->GetCachedGeometry();const auto P=G.GetAbsolutePosition(),S=G.GetAbsoluteSize();Passed&=P.X>=0&&P.Y>=0&&P.X+S.X<=Size.X&&P.Y+S.Y<=Size.Y;}
  OK&=Passed;auto Row=MakeShared<FJsonObject>();Row->SetStringField(TEXT("file"),File);Row->SetBoolField(TEXT("rendered_and_button_visible"),Passed);Rows.Add(MakeShared<FJsonValueObject>(Row));
 }});
 W->DestroyWorld(false);auto O=MakeShared<FJsonObject>();O->SetBoolField(TEXT("passed"),OK&&Before==ForestLanguage::Current());O->SetStringField(TEXT("scope"),TEXT("Actual Slate note widgets, authoring fixtures; no player saves or map traversal"));O->SetArrayField(TEXT("frames"),Rows);FString Out;FJsonSerializer::Serialize(O,TJsonWriterFactory<>::Create(&Out));return Out;
#else
 return TEXT("{\"passed\":false}");
#endif
}

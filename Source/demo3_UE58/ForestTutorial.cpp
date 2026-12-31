#include "ForestTutorial.h"
#include "ForestFrontEnd.h"
#include "ForestOpeningPolicy.h"
#include "ForestMorningStyle.h"
#include "ForestFortuneText.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "ForestWorkbenchStyle.h"
#include "ForestUITheme.h"
#include "ForestLanguage.h"
#include "ForestNPCInteraction.h"
#include "ForestHarvestMagic.h"
#include "ForestElementCodex.h"
#include "ForestAlchemy.h"
#include "ForestIsometricPlayer.h"
#include "Kismet/GameplayStatics.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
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
#include "Widgets/Layout/SScaleBox.h"
namespace
{
 DEFINE_LOG_CATEGORY_STATIC(LogForestTutorial, Log, All);
 struct FNote{FString Title,Body,Next;};
 FNote Note(FName Id,int32 Remaining=2)
 {
  auto L=[](const TCHAR* C,const TCHAR* E){return ForestLanguage::Pick(C,E);};
  if(Id==TEXT("draw"))return {L(TEXT("林间小屋"),TEXT("The forest cabin")),
   L(TEXT("你在一间陌生的林间小屋中醒来。\n晨光透过窗子，照在工作台上。\n有只药瓶在微微发亮。"),TEXT("You wake in an unfamiliar cabin in the woods. Morning light falls across the worktable. One of the bottles has a faint glow of its own.")),
   L(TEXT("走近发光的药瓶"),TEXT("Approach the glowing bottle"))};
  if(Id==TEXT("touch"))return {L(TEXT("晨间占卜"),TEXT("Morning fortunes")),
   L(TEXT("按照女巫的惯例，每天清晨都要占卜一回。\n每只发光的药瓶里都藏着一张日运牌。"),TEXT("A witch begins each morning by telling her fortune. Each bottle holds a single card."))+
   (Remaining==3?L(TEXT("\n今天，命运会赋予你哪三种力量呢？"),TEXT("\nWhat three powers will be yours today?")):FString()),FString()};
  if(Id==TEXT("next"))return {L(TEXT("晨间占卜"),TEXT("Morning fortunes")),
   L(TEXT("刚才那只药瓶已经暗了下去。\n"),TEXT("The bottle you touched has gone dark."))+
   (Remaining==1?L(TEXT("还差最后一张日运。"),TEXT(" Just one more fortune to draw.")):
    FString::Format(*L(TEXT("今天还可以抽 {0} 张日运。"),TEXT(" You can draw {0} more fortunes today.")),{Remaining})),
   L(TEXT("走近另一只发光的药瓶"),TEXT("Approach another glowing bottle"))};
  if(Id==TEXT("more"))
  {
   const int32 Count=FMath::Max(0,Remaining);
   const FString Quantity=ForestLanguage::IsEnglish()?(Count==1?FString::Printf(TEXT("<Count>%d more fortune</>"),Count):FString::Printf(TEXT("<Count>%d more fortunes</>"),Count)):FString::Printf(TEXT("<Count>%d 张日运</>"),Count);
   return {L(TEXT("晨间占卜"),TEXT("Morning fortunes")),FString::Format(*L(TEXT("工作台上还有其他药瓶。\n今天还可以抽取 {0}，\n不妨再去碰一碰运气。"),TEXT("There are other bottles on the worktable. You can draw {0} today. Why not try your luck again?")),{Quantity}),L(TEXT("走近另一只发光的药瓶"),TEXT("Approach another glowing bottle"))};
  }
  return {L(TEXT("出门看看"),TEXT("Time to head outside")),
   L(TEXT("晨间的占卜结束了。\n你还不认识这片森林里的居民。初来乍到，也该出门和邻居们打声招呼了。"),TEXT("Your morning reading is over. You haven't met anyone in these woods yet. Even a witch ought to go out and say hello to her neighbours.")),
   L(TEXT("走出小屋，探索森林"),TEXT("Step outside and explore the forest"))};
 }
 const FSlateStyleSet& NarrativeTextStyles()
 {
  static TUniquePtr<FSlateStyleSet> Styles=[](){auto S=MakeUnique<FSlateStyleSet>(TEXT("ForestOpeningText"));
   const FTextBlockStyle Normal=FTextBlockStyle().SetFont(ForestWorkbenchStyle::Font(20)).SetColorAndOpacity(ForestMorning::Cream).SetShadowOffset(FVector2D(0,1)).SetShadowColorAndOpacity(FLinearColor(0,0,0,.7f));
   S->Set(TEXT("Normal"),Normal);S->Set(TEXT("Count"),FTextBlockStyle(Normal).SetFont(ForestWorkbenchStyle::Font(22)).SetColorAndOpacity(ForestMorning::Gold));return S;}();return *Styles;
 }
}
TSharedRef<SWidget> UForestTutorialWidget::RebuildWidget()
{
 using namespace ForestMorning;
 SetIsFocusable(false);
 TitleText=Label(Heading,36);
 return SNew(SOverlay)
 +SOverlay::Slot()[SNew(SMark).Art(EArt::Horizon)]
 +SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top)
 [SAssignNew(Frame,SBox).WidthOverride(512)
  [SNew(SVerticalBox)
   +SVerticalBox::Slot().AutoHeight().Padding(64,54,0,12)
    [SAssignNew(Caption,SBox)[Sunrise(ForestLanguage::Pick(TEXT("第一日　清晨"),TEXT("DAY ONE   ·   DAWN")))]]
   +SVerticalBox::Slot().AutoHeight().Padding(64,0,0,14)[TitleText.ToSharedRef()]
   +SVerticalBox::Slot().AutoHeight().Padding(64,0,0,0)
    [SAssignNew(BodyText,SRichTextBlock).Text(FText::FromString(Prose)).TextStyle(&NarrativeTextStyles().GetWidgetStyle<FTextBlockStyle>(TEXT("Normal")))
     .DecoratorStyleSet(&NarrativeTextStyles()).LineHeightPercentage(1.23f).WrapTextAt(446)]
   +SVerticalBox::Slot().AutoHeight().Padding(64,16,0,0)
    [SAssignNew(NextText,STextBlock).Tag(TEXT("TutorialNext")).Text(FText::FromString(Next)).WrapTextAt(442)
     .Visibility(Next.IsEmpty()?EVisibility::Collapsed:EVisibility::HitTestInvisible)
     .Font(ForestWorkbenchStyle::Font(19)).ColorAndOpacity(Gold)
     .ShadowOffset(FVector2D(0,1)).ShadowColorAndOpacity(FLinearColor(0,0,0,.7f))]
  ]]
 +SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top)
  [SAssignNew(Beacon,SBox).WidthOverride(32).HeightOverride(42).Visibility(EVisibility::Hidden)
   [SNew(SMark).Art(EArt::Pointer)]];
}
void UForestTutorialWidget::UpdateNote()
{
 if(!BodyText)return;
 Caption->SetContent(ForestMorning::Sunrise(ForestLanguage::Pick(TEXT("第一日　清晨"),TEXT("DAY ONE   ·   DAWN"))));
 TitleText->SetText(FText::FromString(Heading));
 BodyText->SetText(FText::FromString(Prose));
 NextText->SetText(FText::FromString(Next));
 NextText->SetVisibility(Next.IsEmpty()?EVisibility::Collapsed:EVisibility::HitTestInvisible);
 Beacon->SetVisibility(EVisibility::Hidden);
}
void UForestTutorialWidget::NativeTick(const FGeometry& G,float DT)
{
 Super::NativeTick(G,DT);
 const auto Size=G.GetLocalSize();
 if(!Frame || Size.X<=0 || Size.Y<=0)return;
 const float Target=FMath::Clamp(float(Size.X)/1400.f,.80f,1.32f);
 const float Height=FMath::Max(1.f,float(Frame->GetDesiredSize().Y));
 const float Scale=FMath::Clamp(FMath::Min((float(Size.X)-32.f)/512.f,(float(Size.Y)-136.f)/Height),.25f,Target);
 Frame->SetRenderTransformPivot(FVector2D::ZeroVector);
 Frame->SetRenderTransform(FSlateRenderTransform(Scale));
 auto* PC=GetOwningPlayer();
 auto* A=PC?PC->GetWorld()->GetSubsystem<UForestAlchemy>():nullptr;
 FVector Location;FVector2D Point;bool Reachable=false;
 const bool Visible=A && Drawn<Goal && A->TutorialBottle(Location,Reachable) &&
  UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(PC,Location,Point,true) &&
  Point.X>14 && Point.X<Size.X-14 && Point.Y>52 && Point.Y<Size.Y &&
  (Point.X>18+512*Scale || Point.Y>10+Height*Scale);
 Beacon->SetVisibility(Visible?EVisibility::HitTestInvisible:EVisibility::Hidden);
 if(Visible)
 {
  // The pointer follows the bottle, but intermittent line of sight doesn't pulse it.
  Beacon->SetRenderTransform(FSlateRenderTransform(Point-FVector2D(16,50)));
 }
}
bool UForestTutorial::Blocking(const UObject* Context)
{
 const auto* S=Context&&Context->GetWorld()?Context->GetWorld()->GetSubsystem<UForestTutorial>():nullptr;
 return S && S->HasFieldNote() && S->Widget->GetVisibility()==ESlateVisibility::Visible;
}
bool UForestTutorial::CabinEntrance(const FVector& Inside,FVector& Threshold,FVector& Outside) const
{
 // Use the closed leaf, not the hinge pivot or a map-specific world coordinate.
 const auto* Door=Cast<AStaticMeshActor>(CabinDoor.Get());
 const auto* Mesh=Door?Door->GetStaticMeshComponent():nullptr;
 if(!Mesh)return false;
 FVector Min,Max;
 Mesh->GetLocalBounds(Min,Max);
 const FVector Size=Max-Min;
 const auto& Transform=Mesh->GetComponentTransform();
 FVector Across=FVector::ZeroVector;
 for(const FVector Axis:{FVector(Size.X,0,0),FVector(0,Size.Y,0),FVector(0,0,Size.Z)})
 {
  const FVector Edge=Transform.TransformVector(Axis);
  if(Edge.SizeSquared2D()>Across.SizeSquared2D())Across=Edge;
 }
 Threshold=Mesh->Bounds.Origin;
 Threshold.Z-=Mesh->Bounds.BoxExtent.Z;
 Outside=FVector::CrossProduct(Across,FVector::UpVector).GetSafeNormal2D();
 const double Side=FVector::DotProduct(Threshold-Inside,Outside);
 if(FMath::Abs(Side)<30.)return false;
 if(Side<0.)Outside=-Outside;
 return true;
}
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
 if(!A || GetWorld()->IsPaused() || !UForestFrontEnd::Playing(this) || ForestLanguage::NeedsInitialChoice() || ForestLanguage::IsChoosing()
    || A->GetDay()!=1 || A->IsCampaignCompleted()){Close();return;}
 auto* PC=UGameplayStatics::GetPlayerController(this,0);
 if(!PC || !PC->GetPawn()){Close();return;}
 const int32 Count=A->GetTodayDrawCount();
 const int32 Presence=A->GetCabinPresence();
 if(Count>0 && !A->HasOpeningProgress(TEXT("draw")))A->SaveOpeningProgress(TEXT("draw"));
 if(Presence==0 && ForestOpening::FortuneQuotaMet(Count,A->GetMaxDailyDraws()) && !A->HasOpeningProgress(TEXT("leave_full")))A->SaveOpeningProgress(TEXT("leave_full"));
 if(Presence!=1 || A->HasOpeningProgress(TEXT("leave_full"))){Close();return;}
 auto* B=GetWorld()->GetSubsystem<UForestElementCodex>();auto* H=GetWorld()->GetSubsystem<UForestHarvestMagic>();
 const auto* View=PC->GetPawn()->FindComponentByClass<UForestIsometricPlayer>();
 if(A->IsWorkbenchOpen() || (View && View->IsOverviewOpen()) ||
    (H&&(H->IsInventoryOpen()||H->IsNoticeVisible())) || (B&&(B->IsOpen()||B->IsTaskJournalOpen()))){Close();return;}
 if(const auto* NPC=Cast<AForestNPCInteraction>(UGameplayStatics::GetActorOfClass(GetWorld(),AForestNPCInteraction::StaticClass()));
    NPC && (NPC->IsDialogueOpen() || NPC->IsFinderActive())){Close();return;}
 ForestOpening::FState State;
 State.Awake=A->IsCabinSpawnReady();State.Inside=true;State.DrawCount=Count;State.DrawGoal=A->GetMaxDailyDraws();State.RevealOpen=A->IsMajorDrawRevealOpen();
 State.GuideViewed=A->HasOpeningProgress(TEXT("viewed"));State.DrawNote=A->HasOpeningProgress(TEXT("draw"));State.RemainingNote=A->HasOpeningProgress(TEXT("more"));State.LeaveNote=A->HasOpeningProgress(TEXT("leave_full"));
 Presentation.Update(State,A->HasBottleFocus());
 FName Id=NAME_None;
 switch(Presentation.Note)
 {
  case ForestOpening::ENote::Draw: Id=TEXT("draw");break;
  case ForestOpening::ENote::Touch: Id=TEXT("touch");break;
  case ForestOpening::ENote::MoreDraws: Id=TEXT("next");break;
  case ForestOpening::ENote::Remaining: Id=TEXT("more");break;
  case ForestOpening::ENote::Leave: Id=TEXT("leave_full");break;
  default:
   if(HasFieldNote()){Widget->SetVisibility(ESlateVisibility::Collapsed);Current=NAME_None;}
   return;
 }
 if(HasFieldNote() && Widget->Drawn==Presentation.Draws && Current==Id && bEnglishNote==ForestLanguage::IsEnglish())return;
 if(!Widget){Widget=CreateWidget<UForestTutorialWidget>(PC);if(!Widget)return;}
 Current=Id;bEnglishNote=ForestLanguage::IsEnglish();
 const auto N=Note(Id,FMath::Max(0,(State.DrawGoal>0?State.DrawGoal:3)-Presentation.Draws));
 Widget->Heading=N.Title;
 Widget->Drawn=Presentation.Draws;Widget->Goal=State.DrawGoal>0?State.DrawGoal:3;
 Widget->Prose=N.Body;Widget->Next=N.Next;
 if(Widget->IsInViewport())Widget->UpdateNote();
 else Widget->AddToViewport(15);
 Widget->SetVisibility(ESlateVisibility::HitTestInvisible);
}
void UForestTutorial::Close()
{
 Presentation.Dismiss();
 if(!HasFieldNote())return;
 Widget->SetVisibility(ESlateVisibility::Collapsed);Current=NAME_None;
}
void UForestTutorial::Deinitialize()
{
 if(Widget){Widget->RemoveFromParent();Widget=nullptr;}
 RestoreCabinDoor();Super::Deinitialize();
}
TStatId UForestTutorial::GetStatId() const{RETURN_QUICK_DECLARE_CYCLE_STAT(UForestTutorial,STATGROUP_Tickables);}
FString UForestTutorial::RunChecks()
{
 bool OK=true;int Count=0;const FString Before=ForestLanguage::Current();
 for(FName Id:{FName(TEXT("draw")),FName(TEXT("touch")),FName(TEXT("next")),FName(TEXT("more")),FName(TEXT("leave_full"))})for(const FString Language:{TEXT("zh-Hans"),TEXT("en")})
 {
#if WITH_EDITOR
 ForestLanguage::WithPreviewLanguage(Language,[&](){const auto N=Note(Id);OK&=!N.Title.IsEmpty()&&(Id==TEXT("touch")||!N.Next.IsEmpty())&&!N.Body.IsEmpty();const auto Single=Note(TEXT("more"),1);OK&=Single.Body.Contains(ForestLanguage::IsEnglish()?TEXT("<Count>1 more fortune</>"):TEXT("<Count>1 张日运</>"));++Count;});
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
 for(const FString Locale:{TEXT("zh-Hans"),TEXT("en")})ForestLanguage::WithPreviewLanguage(Locale,[&](){for(FVector2D Size:{FVector2D(1280,800),FVector2D(720,900)})for(FName Id:{FName(TEXT("draw")),FName(TEXT("touch")),FName(TEXT("next")),FName(TEXT("more")),FName(TEXT("leave_full")),FName(TEXT("first_card"))})
 {
  TSharedRef<SWidget> Slate=SNullWidget::NullWidget;
  if(Id==TEXT("first_card")){auto* Widget=NewObject<UForestMajorDrawWidget>(W);Widget->Configure(TEXT("0"),ForestLanguage::Pick(TEXT("愚者"),TEXT("The Fool")),1,3,true);Widget->Initialize();Slate=Widget->TakeWidget();Widget->NativeTick(FGeometry::MakeRoot(FVector2f(Size),FSlateLayoutTransform()),.7f);}
  else{auto* Widget=NewObject<UForestTutorialWidget>(W);Widget->Drawn=(Id==TEXT("draw")||Id==TEXT("touch"))?0:Id==TEXT("more")?1:Id==TEXT("next")?2:3;const auto N=Note(Id,3-Widget->Drawn);Widget->Heading=N.Title;Widget->Prose=N.Body;Widget->Next=N.Next;Widget->Initialize();Slate=Widget->TakeWidget();Widget->NativeTick(FGeometry::MakeRoot(FVector2f(Size),FSlateLayoutTransform()),0);}
  auto* RT=FWidgetRenderer::CreateTargetFor(Size,TF_Bilinear,true);for(int Pass=0;Pass<4;++Pass){Slate->SlatePrepass();Renderer.DrawWidget(RT,Slate,Size,0);FlushRenderingCommands();}
  TArray<FColor> Pixels;RT->GameThread_GetRenderTargetResource()->ReadPixels(Pixels);TArray64<uint8> PNG;FImageUtils::PNGCompressImageArray(Size.X,Size.Y,Pixels,PNG);const FString File=FString::Printf(TEXT("%s_%s_%d_%d.png"),*Locale,*Id.ToString(),int(Size.X),int(Size.Y));bool Passed=FFileHelper::SaveArrayToFile(PNG,*(Dir/File));
  TFunction<TSharedPtr<SWidget>(TSharedRef<SWidget>)> Find=[&](TSharedRef<SWidget> Node)->TSharedPtr<SWidget>{if(Node->GetTag()==(Id==TEXT("first_card")?TEXT("FirstFortuneGuide"):TEXT("TutorialNext")))return Node;auto* Children=Node->GetChildren();for(int I=0;I<Children->Num();++I)if(auto R=Find(Children->GetChildAt(I)))return R;return nullptr;};
  auto Button=Find(Slate);Passed&=Button.IsValid();
  if(Id==TEXT("first_card"))
  {
   const auto Verse=ForestFortuneText::Verse(TEXT("0"));
   TFunction<bool(TSharedRef<SWidget>)> FoundVerse=[&](TSharedRef<SWidget> Node){
    if(Node->GetTypeAsString()==TEXT("STextBlock") && StaticCastSharedRef<STextBlock>(Node)->GetText().ToString()==Verse)return true;
    auto* Children=Node->GetChildren();for(int I=0;I<Children->Num();++I)if(FoundVerse(Children->GetChildAt(I)))return true;
    return false;
   };
   Passed&=FoundVerse(Slate);
  }
  if(Button && Id!=TEXT("touch")){const auto G=Button->GetCachedGeometry();const auto P=G.GetAbsolutePosition(),S=G.GetAbsoluteSize();Passed&=P.X>=0&&P.Y>=0&&P.X+S.X<=Size.X&&P.Y+S.Y<=Size.Y;}
  OK&=Passed;auto Row=MakeShared<FJsonObject>();Row->SetStringField(TEXT("file"),File);Row->SetBoolField(TEXT("rendered_and_next_step_visible"),Passed);Rows.Add(MakeShared<FJsonValueObject>(Row));
 }});
 W->DestroyWorld(false);auto O=MakeShared<FJsonObject>();O->SetBoolField(TEXT("passed"),OK&&Before==ForestLanguage::Current());O->SetStringField(TEXT("scope"),TEXT("Actual Slate note widgets, authoring fixtures; no player saves or map traversal"));O->SetArrayField(TEXT("frames"),Rows);FString Out;FJsonSerializer::Serialize(O,TJsonWriterFactory<>::Create(&Out));return Out;
#else
 return TEXT("{\"passed\":false}");
#endif
}

#include "ForestTutorial.h"
#include "ForestOpeningPolicy.h"
#include "ForestNarrativePanel.h"
#include "ForestUITheme.h"
#include "ForestLanguage.h"
#include "ForestNPCInteraction.h"
#include "ForestHarvestMagic.h"
#include "ForestElementCodex.h"
#include "ForestAlchemy.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"
#include "Engine/GameInstance.h"
#include "InputCoreTypes.h"
#include "GameFramework/PlayerController.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SButton.h"
namespace
{
 struct FNote{FString Title,Body,Next,Action;};
 FNote Note(FName Id)
 {
  auto L=[](const TCHAR* C,const TCHAR* E){return ForestLanguage::Pick(C,E);};
  if(Id==TEXT("draw"))return {L(TEXT("先抽取今天的日运"),TEXT("Draw today's fortunes first")),L(TEXT("靠近工作台上的药瓶，按 E 抽一张日运牌。\n\n日运可以放进今晚的配方，改变元素如何合成。它不能代替材料，材料要出门采集。\n\n每天抽取次数有限；今天没用掉的牌，换天就会失效。"),TEXT("Today's fortunes are hidden in the bottles on the worktable. Approach a bottle and press E to reveal a card.\n\nThese cards can help with tonight's brewing by changing how elements combine. They are not ingredients; you will still need to gather those in the forest. Daily draws are limited, and unused fortunes expire when a new day begins.")),L(TEXT("下一步：走到工作台药瓶旁，按 E 抽取日运。"),TEXT("Next: approach a bottle on the worktable and press E.")),L(TEXT("去抽日运 · Enter"),TEXT("Let's draw · Enter"))};
  if(Id==TEXT("guide"))return {L(TEXT("看看这张日运怎样使用"),TEXT("Learn how to use your fortune")),L(TEXT("按 B 打开背包，在「今日大牌」里查看你抽到的牌。\n\n按 J 打开魔法书，再选「日运牌图鉴」，点击已解锁的牌，阅读完整用法。没见过的牌会压暗。\n\n下方按钮可以直接打开图鉴。"),TEXT("Your fortune is in your bag. Press B and select Daily Fortunes to view its art and instructions.\n\nFor the full guide, press J to open the spellbook, then choose the fortune section. Discovered cards can be read; undiscovered cards are dimmed. Or use the button below to open the fortune guide now.")),L(TEXT("下一步：打开日运图鉴，点击已解锁的牌查看用法。"),TEXT("Next: open the fortune guide and select a discovered card.")),L(TEXT("打开日运图鉴 · Enter"),TEXT("Open fortune guide · Enter"))};
  return {L(TEXT("现在，去森林里看看"),TEXT("Now explore the forest")),L(TEXT("日运的用法可以随时回来查，不必一次记住。今晚你会在合成台用到它们。\n\n先走出小屋吧。Fawnia 会来找你，向你介绍她今天需要什么。你可以继续追问，听明白之后再答应帮忙。"),TEXT("You can return to the fortune guide whenever you need it; there is no need to memorise everything now. You will use these cards at the brewing table tonight.\n\nStep outside the cabin. Fawnia will come to meet you and explain what she needs today. Ask her follow-up questions, and agree to help once you understand.")),L(TEXT("下一步：走出小屋，与 Fawnia 交谈。"),TEXT("Next: leave the cabin and speak with Fawnia.")),L(TEXT("出门看看 · Enter"),TEXT("Let's head outside · Enter"))};
 }
}
TSharedRef<SWidget> UForestTutorialWidget::RebuildWidget()
{
 SetIsFocusable(true);auto Text=[](const FString& S,int Size){return SNew(STextBlock).Text(FText::FromString(S)).Font(ForestNarrativePanel::Font(Size)).ColorAndOpacity(ForestTheme::Ink).AutoWrapText(true);};
 auto Header=SNew(SVerticalBox)+SVerticalBox::Slot().AutoHeight()[Text(ForestLanguage::Pick(TEXT("第一天 · 小屋里的准备"),TEXT("Day one · Before you leave")),12)]+SVerticalBox::Slot().AutoHeight().Padding(0,6)[Text(Heading,22)];
 auto Footer=SNew(SVerticalBox)+SVerticalBox::Slot().AutoHeight().Padding(0,0,0,12)[Text(Next,16)]+SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)[SNew(SButton).Tag(TEXT("TutorialContinue")).ButtonStyle(&ForestTheme::PrimaryButton()).ContentPadding(FMargin(20,10)).OnClicked_Lambda([this](){if(Owner.IsValid())Owner->Dismiss(true);return FReply::Handled();})[SNew(STextBlock).Text(FText::FromString(Action)).Font(ForestNarrativePanel::Font(16)).ColorAndOpacity(ForestTheme::OnMoss)]];
 return SNew(SOverlay)+SOverlay::Slot()[SNew(SBorder).BorderImage(ForestTheme::Fill()).BorderBackgroundColor(FLinearColor(0,0,0,.35f))]+SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(24)[SAssignNew(Frame,SBox).WidthOverride(1000).HeightOverride(580)[SNew(SForestPaperBorder).Padding(FMargin(32,30,32,42))[ForestNarrativePanel::Content(Header,Text(Prose,18),Footer)]]];
}
void UForestTutorialWidget::NativeTick(const FGeometry& G,float DT){Super::NativeTick(G,DT);const auto S=G.GetLocalSize();if(Frame&&S.X>0&&S.Y>0){const float W=FMath::Max(1.f,FMath::Min(1000.f,float(S.X)-48));Frame->SetWidthOverride(W);Frame->SetHeightOverride(FMath::Max(1.f,FMath::Min(W<700?660.f:580.f,float(S.Y)-48)));}}
FReply UForestTutorialWidget::NativeOnPreviewKeyDown(const FGeometry& G,const FKeyEvent& E){if(E.GetKey()==EKeys::Enter || E.GetKey()==EKeys::Escape){if(Owner.IsValid())Owner->Dismiss(E.GetKey()!=EKeys::Escape);return FReply::Handled();}return Super::NativeOnPreviewKeyDown(G,E);}
bool UForestTutorial::Blocking(const UObject* Context){auto* S=Context&&Context->GetWorld()?Context->GetWorld()->GetSubsystem<UForestTutorial>():nullptr;return S&&S->Widget;}
void UForestTutorial::Tick(float)
{
 if(Widget || GetWorld()->GetTimeSeconds()<ReadyAt || ForestLanguage::NeedsInitialChoice() || ForestLanguage::IsChoosing())return;
 auto* PC=UGameplayStatics::GetPlayerController(this,0);auto* A=GetWorld()->GetSubsystem<UForestAlchemy>();if(!PC||!PC->GetPawn()||!A||A->GetDay()!=1||A->IsCampaignCompleted()||A->GetCabinPresence()!=1)return;
 auto* B=GetWorld()->GetSubsystem<UForestElementCodex>();auto* H=GetWorld()->GetSubsystem<UForestHarvestMagic>();
 if(B&&B->IsOpen()&&B->bDailyMajors&&A->GetTodayDrawCount()>0 && A->HasDiscoveredMajor(B->SelectedMajor))
 {if(GuideVisibleSince<0)GuideVisibleSince=GetWorld()->GetTimeSeconds();if(GetWorld()->GetTimeSeconds()-GuideVisibleSince>.75)A->SaveOpeningProgress(TEXT("viewed"));}else GuideVisibleSince=-1;
 if(A->IsWorkbenchOpen() || (H&&(H->IsInventoryOpen()||H->IsNoticeVisible())) || (B&&(B->IsOpen()||B->IsTaskJournalOpen())))return;
 for(TActorIterator<AForestNPCInteraction> I(GetWorld());I;++I)if(I->IsDialogueOpen()||I->IsFinderActive())return;
 ForestOpening::FState State;State.FirstDay=true;State.Awake=A->IsCabinSpawnReady();State.Inside=true;State.Drawn=A->GetTodayDrawCount()>0;State.RevealOpen=A->IsMajorDrawRevealOpen();
 State.GuideViewed=A->HasOpeningProgress(TEXT("viewed"));State.DrawNote=A->HasOpeningProgress(TEXT("draw"))||Dismissed.Contains(TEXT("draw"));State.GuideNote=A->HasOpeningProgress(TEXT("guide"))||Dismissed.Contains(TEXT("guide"));State.LeaveNote=A->HasOpeningProgress(TEXT("leave"))||Dismissed.Contains(TEXT("leave"));
 const auto Step=ForestOpening::Next(State);if(Step==ForestOpening::ENote::None)return;
 Current=Step==ForestOpening::ENote::Draw?TEXT("draw"):Step==ForestOpening::ENote::Guide?TEXT("guide"):TEXT("leave");const auto N=Note(Current);
 Widget=CreateWidget<UForestTutorialWidget>(PC);if(!Widget){Current=NAME_None;return;}Player=PC;OldCursor=PC->bShowMouseCursor;Widget->Owner=this;Widget->Heading=N.Title;Widget->Prose=N.Body;Widget->Next=N.Next;Widget->Action=N.Action;Widget->AddToViewport(450);PC->StopMovement();PC->SetIgnoreMoveInput(true);PC->SetIgnoreLookInput(true);PC->bShowMouseCursor=true;FInputModeUIOnly Mode;Mode.SetWidgetToFocus(Widget->TakeWidget());PC->SetInputMode(Mode);
}
void UForestTutorial::Dismiss(bool UseAction)
{
 const FName Id=Current;if(Widget){Dismissed.Add(Id);if(auto* A=GetWorld()->GetSubsystem<UForestAlchemy>())A->SaveOpeningProgress(Id);}Close();
 if(UseAction&&Id==TEXT("guide"))if(auto* B=GetWorld()->GetSubsystem<UForestElementCodex>()){if(auto* A=GetWorld()->GetSubsystem<UForestAlchemy>()){const auto Cards=A->GetTodayMajors();if(!Cards.IsEmpty())B->SelectMajor(Cards[0].CardId);}B->OpenTodayMajors();}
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
 for(FName Id:{FName(TEXT("draw")),FName(TEXT("guide")),FName(TEXT("leave"))})for(const FString Language:{TEXT("zh-Hans"),TEXT("en")})
 {
#if WITH_EDITOR
 ForestLanguage::WithPreviewLanguage(Language,[&](){const auto N=Note(Id);OK&=!N.Title.IsEmpty()&&!N.Body.IsEmpty()&&!N.Next.IsEmpty()&&!N.Action.IsEmpty();++Count;});
#endif
 }
 auto* Original=NewObject<UForestAlchemySave>();Original->Day=1;Original->OpeningTutorialProgress.Add(TEXT("draw"));Original->OpeningTutorialProgress.Add(TEXT("viewed"));TArray<uint8> Bytes;
 bool RoundTrip=UGameplayStatics::SaveGameToMemory(Original,Bytes);auto* Loaded=RoundTrip?Cast<UForestAlchemySave>(UGameplayStatics::LoadGameFromMemory(Bytes)):nullptr;RoundTrip=Loaded&&Loaded->Day==1&&Loaded->OpeningTutorialProgress.Contains(TEXT("viewed"))&&!Loaded->OpeningTutorialProgress.Contains(TEXT("leave"))&&Loaded->Brews.IsEmpty();
 return FString::Printf(TEXT("{\"passed\":%s,\"localized_notes\":%d,\"progress_save_roundtrip\":%s,\"preference_unchanged\":%s}"),OK&&RoundTrip&&Before==ForestLanguage::Current()?TEXT("true"):TEXT("false"),Count,RoundTrip?TEXT("true"):TEXT("false"),Before==ForestLanguage::Current()?TEXT("true"):TEXT("false"));
}
#if WITH_EDITOR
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
#endif
FString UForestTutorial::CaptureChecks()
{
#if WITH_EDITOR
 if(GUsingNullRHI)return TEXT("{\"passed\":false,\"error\":\"real RHI required\"}");
 if(!FSlateApplication::IsInitialized()){auto& M=FModuleManager::LoadModuleChecked<ISlateRHIRendererModule>(TEXT("SlateRHIRenderer"));FSlateApplication::InitializeAsStandaloneApplication(M.CreateSlateRHIRenderer());}
 auto* W=UWorld::CreateWorld(EWorldType::Game,false);W->SetGameInstance(NewObject<UGameInstance>());FWidgetRenderer Renderer(false);const FString Dir=FPaths::ProjectSavedDir()/TEXT("OpeningTutorialPreview");IFileManager::Get().MakeDirectory(*Dir,true);bool OK=true;TArray<TSharedPtr<FJsonValue>> Rows;const FString Before=ForestLanguage::Current();
 for(const FString Locale:{TEXT("zh-Hans"),TEXT("en")})ForestLanguage::WithPreviewLanguage(Locale,[&](){for(FVector2D Size:{FVector2D(1280,800),FVector2D(720,900)})for(FName Id:{FName(TEXT("draw")),FName(TEXT("guide")),FName(TEXT("leave"))})
 {
  const auto N=Note(Id);auto* Widget=NewObject<UForestTutorialWidget>(W);Widget->Heading=N.Title;Widget->Prose=N.Body;Widget->Next=N.Next;Widget->Action=N.Action;Widget->Initialize();auto Slate=Widget->TakeWidget();Widget->NativeTick(FGeometry::MakeRoot(FVector2f(Size),FSlateLayoutTransform()),0);
  auto* RT=FWidgetRenderer::CreateTargetFor(Size,TF_Bilinear,true);for(int Pass=0;Pass<4;++Pass){Slate->SlatePrepass();Renderer.DrawWidget(RT,Slate,Size,0);FlushRenderingCommands();}
  TArray<FColor> Pixels;RT->GameThread_GetRenderTargetResource()->ReadPixels(Pixels);TArray64<uint8> PNG;FImageUtils::PNGCompressImageArray(Size.X,Size.Y,Pixels,PNG);const FString File=FString::Printf(TEXT("%s_%s_%d_%d.png"),*Locale,*Id.ToString(),int(Size.X),int(Size.Y));bool Passed=FFileHelper::SaveArrayToFile(PNG,*(Dir/File));
  TFunction<TSharedPtr<SWidget>(TSharedRef<SWidget>)> Find=[&](TSharedRef<SWidget> Node)->TSharedPtr<SWidget>{if(Node->GetTag()==TEXT("TutorialContinue"))return Node;auto* Children=Node->GetChildren();for(int I=0;I<Children->Num();++I)if(auto R=Find(Children->GetChildAt(I)))return R;return nullptr;};
  auto Button=Find(Slate);Passed&=Button.IsValid();if(Button){const auto G=Button->GetCachedGeometry();const auto P=G.GetAbsolutePosition(),S=G.GetAbsoluteSize();Passed&=P.X>=0&&P.Y>=0&&P.X+S.X<=Size.X&&P.Y+S.Y<=Size.Y;}
  OK&=Passed;auto Row=MakeShared<FJsonObject>();Row->SetStringField(TEXT("file"),File);Row->SetBoolField(TEXT("rendered_and_button_visible"),Passed);Rows.Add(MakeShared<FJsonValueObject>(Row));
 }});
 W->DestroyWorld(false);auto O=MakeShared<FJsonObject>();O->SetBoolField(TEXT("passed"),OK&&Before==ForestLanguage::Current());O->SetStringField(TEXT("scope"),TEXT("Actual Slate note widgets, authoring fixtures; no player saves or map traversal"));O->SetArrayField(TEXT("frames"),Rows);FString Out;FJsonSerializer::Serialize(O,TJsonWriterFactory<>::Create(&Out));return Out;
#else
 return TEXT("{\"passed\":false}");
#endif
}

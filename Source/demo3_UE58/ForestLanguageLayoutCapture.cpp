#include "ForestLanguage.h"
#if WITH_EDITOR
#include "ForestAlchemy.h"
#include "ForestNPCInteraction.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SButton.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Slate/WidgetRenderer.h"
#include "Framework/Application/SlateApplication.h"
#include "Interfaces/ISlateRHIRendererModule.h"
#include "Interfaces/ISlateNullRendererModule.h"
#include "Modules/ModuleManager.h"
#include "RenderingThread.h"
#include "RHI.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "Widgets/SNullWidget.h"
#endif
FString UForestLanguageChecks::CaptureLayoutChecks()
{
#if WITH_EDITOR
 if(GUsingNullRHI)return TEXT("{\"passed\":false,\"error\":\"real RHI required\"}");
 if(!FSlateApplication::IsInitialized()){
 auto& Module=FModuleManager::LoadModuleChecked<ISlateRHIRendererModule>(TEXT("SlateRHIRenderer"));FSlateApplication::InitializeAsStandaloneApplication(Module.CreateSlateRHIRenderer());}
 auto* W=UWorld::CreateWorld(EWorldType::Game,false,FName(TEXT("LanguageLayoutFixture")));
 W->SetGameInstance(NewObject<UGameInstance>()); // No subsystem Init, save load or gameplay tick.
 auto* A=NewObject<UForestAlchemy>(W);auto* Widget=NewObject<UForestBrewWidget>(W);Widget->Owner=A;
 if(!Widget->Initialize()){W->DestroyWorld(false);return TEXT("{\"passed\":false,\"error\":\"widget init failed\"}");}
 auto Slate=Widget->TakeWidget();FWidgetRenderer Renderer(false);
 const FString Dir=FPaths::ProjectSavedDir()/TEXT("LanguageLayoutChecks");IFileManager::Get().MakeDirectory(*Dir,true);
 bool Passed=true;TArray<TSharedPtr<FJsonValue>> Rows;const FString Before=ForestLanguage::Current();
 TFunction<TSharedPtr<SWidget>(TSharedRef<SWidget>,FName)> Find=[&](TSharedRef<SWidget> Node,FName Tag)->TSharedPtr<SWidget>{if(Node->GetTag()==Tag)return Node;auto* Children=Node->GetChildren();for(int I=0;I<Children->Num();++I)if(auto Match=Find(Children->GetChildAt(I),Tag))return Match;return nullptr;};
 // Exercise the live, unselected first-open branch before installing the six-slot
 // render fixture. It used to be impossible for those screenshots to catch an
 // intro accidentally gated on having a selected commission.
 bool IntroOK=true;
 for(const FString Locale:{FString(TEXT("zh-Hans")),FString(TEXT("en"))})
 {
  ForestLanguage::WithPreviewLanguage(Locale,[&](){
   auto* First=NewObject<UForestBrewWidget>(W);
   First->Owner=A;
   if(!First->Initialize()){IntroOK=false;return;}
   auto FirstTree=First->TakeWidget();
   First->BeginWorkbenchVisit();First->Refresh();
   auto Begin=Find(FirstTree,TEXT("BrewGuideBegin"));
   if(!Begin || !Find(FirstTree,TEXT("BrewGuideIntro"))){IntroOK=false;return;}
   auto* Children=Begin->GetChildren();
   if(!Children || Children->Num()!=1){IntroOK=false;return;}
   auto Button=Children->GetChildAt(0);
   if(Button->GetType()!=FName(TEXT("SButton"))){IntroOK=false;return;}
   StaticCastSharedRef<SButton>(Button)->SimulateClick();
   First->BeginWorkbenchVisit();First->Refresh();
   IntroOK&=!Find(FirstTree,TEXT("BrewGuideIntro")).IsValid();
  });
 }
 Passed&=IntroOK;
 for(const FString Locale:{FString(TEXT("zh-Hans")),FString(TEXT("en"))})ForestLanguage::WithPreviewLanguage(Locale,[&](){
 for(FVector2D Size:{FVector2D(1620,1250),FVector2D(1000,1000),FVector2D(720,900)}){
 TArray<float> Baseline;
 for(bool Stress:{false,true}){
 Widget->SetWorkbenchLayoutPreview(Size,Stress);FPlatformProcess::Sleep(.9f);auto* RT=FWidgetRenderer::CreateTargetFor(Size,TF_Bilinear,true);
 for(int Pass=0;Pass<4;++Pass){Slate->SlatePrepass();Renderer.DrawWidget(RT,Slate,Size,0);FlushRenderingCommands();}
 TArray<FColor> Pixels;RT->GameThread_GetRenderTargetResource()->ReadPixels(Pixels);TArray64<uint8> PNG;
 const FString Name=FString::Printf(TEXT("%s_%d_%d%s.png"),*Locale,int32(Size.X),int32(Size.Y),Stress?TEXT("_long"):TEXT(""));
 bool OK=Pixels.Num()==int32(Size.X*Size.Y);
 if(OK){FImageUtils::PNGCompressImageArray(Size.X,Size.Y,Pixels,PNG);OK=FFileHelper::SaveArrayToFile(PNG,*(Dir/Name));}
 TArray<float> Positions;for(int I=0;I<6;++I){auto Node=Find(Slate,FName(*FString::Printf(TEXT("SlotTools%d"),I)));OK&=Node.IsValid();Positions.Add(Node?Node->GetCachedGeometry().GetAbsolutePosition().Y:-10000);}
 auto Actions=Find(Slate,TEXT("WorkbenchActions"));OK&=Actions.IsValid();Positions.Add(Actions?Actions->GetCachedGeometry().GetAbsolutePosition().Y:-10000);
 for(int I=1;I<6;++I)OK&=FMath::Abs(Positions[I]-Positions[0])<1.f;
 if(!Stress)Baseline=Positions;else for(int I=0;I<Positions.Num();++I)OK&=FMath::Abs(Positions[I]-Baseline[I])<1.f;
 Passed&=OK;auto R=MakeShared<FJsonObject>();R->SetStringField(TEXT("file"),Name);R->SetBoolField(TEXT("rendered_and_buttons_fixed"),OK);R->SetBoolField(TEXT("long_text"),Stress);R->SetNumberField(TEXT("width"),Size.X);R->SetNumberField(TEXT("height"),Size.Y);Rows.Add(MakeShared<FJsonValueObject>(R));
 }}});
 Passed&=Before==ForestLanguage::Current();Slate=SNullWidget::NullWidget;Widget=nullptr;W->DestroyWorld(false);
 auto R=MakeShared<FJsonObject>();R->SetBoolField(TEXT("passed"),Passed);R->SetBoolField(TEXT("first_night_intro"),IntroOK);R->SetBoolField(TEXT("player_locale_unchanged"),Before==ForestLanguage::Current());R->SetStringField(TEXT("type"),TEXT("actual Slate workbench with authoring fixture, not gameplay"));R->SetArrayField(TEXT("frames"),Rows);
 FString Out;auto Writer=TJsonWriterFactory<>::Create(&Out);FJsonSerializer::Serialize(R,Writer);return Out;
#else
 return TEXT("{\"passed\":false}");
#endif
}

FString UForestLanguageChecks::CaptureNpcLayoutChecks()
{
#if WITH_EDITOR
 // Explicitly separate state-only tests from screenshot acceptance.
 if(GUsingNullRHI && FParse::Param(FCommandLine::Get(),TEXT("ForestCheckPanelState")))
 {
  auto& NullModule=FModuleManager::LoadModuleChecked<ISlateNullRendererModule>(TEXT("SlateNullRenderer"));
  if(!FSlateApplication::IsInitialized())FSlateApplication::InitializeAsStandaloneApplication(NullModule.CreateSlateNullRenderer());
  else if(!FSlateApplication::Get().GetRenderer())FSlateApplication::Get().InitializeRenderer(NullModule.CreateSlateNullRenderer());
  auto* TestWorld=UWorld::CreateWorld(EWorldType::Game,false,FName(TEXT("NpcPanelStateFixture")));
  TestWorld->SetGameInstance(NewObject<UGameInstance>());
  bool Valid=true;
  for(const FString Lang:{FString(TEXT("zh-Hans")),FString(TEXT("en"))})
   ForestLanguage::WithPreviewLanguage(Lang,[&](){
    auto* PanelWidget=NewObject<UForestNPCInteractionWidget>(TestWorld);
    if(!PanelWidget->Initialize()){Valid=false;return;}
    const auto SlateRoot=PanelWidget->TakeWidget();
    auto Hidden=[&](){return PanelWidget->Root.IsValid() && PanelWidget->Root->GetVisibility()==EVisibility::Collapsed;};
    Valid &= Hidden();
    auto CheckClose=[&](){
     Valid &= !Hidden();
     PanelWidget->HidePanel();
     PanelWidget->HidePanel();
     Valid &= Hidden();
    };
    PanelWidget->ShowFinderSelection();CheckClose();
    PanelWidget->ShowFinderConfirmation(TEXT("Natta"),{});CheckClose();
    PanelWidget->ShowTravel(TEXT("Natta"),TEXT("Test"),TEXT("Test"));CheckClose();
    PanelWidget->ShowConversation(TEXT("Natta"),TEXT("Test"),TEXT(""),false);
    PanelWidget->ShowHistory(TEXT("Natta"),TEXT("Test"));
    Valid &= PanelWidget->IsReadingHistory() && PanelWidget->HistoryText->GetText().ToString()==TEXT("Test");
    PanelWidget->ShowConversation(TEXT("Natta"),TEXT("Test"),TEXT(""),false);
    Valid &= !PanelWidget->IsReadingHistory();CheckClose();
    PanelWidget->ShowFinderNotice(TEXT("Test"));CheckClose();
   });
  TestWorld->DestroyWorld(false);
  return Valid?TEXT("{\"passed\":true,\"state_only\":true}"):TEXT("{\"passed\":false,\"state_only\":true}");
 }
 if(GUsingNullRHI)return TEXT("{\"passed\":false,\"error\":\"real RHI required\"}");
 if(!FSlateApplication::IsInitialized()){auto& Module=FModuleManager::LoadModuleChecked<ISlateRHIRendererModule>(TEXT("SlateRHIRenderer"));FSlateApplication::InitializeAsStandaloneApplication(Module.CreateSlateRHIRenderer());}
 auto* W=UWorld::CreateWorld(EWorldType::Game,false,FName(TEXT("NpcLanguageLayoutFixture")));W->SetGameInstance(NewObject<UGameInstance>());
 const FString Before=ForestLanguage::Current(),Dir=FPaths::ProjectSavedDir()/TEXT("NpcLanguageLayoutChecks");IFileManager::Get().MakeDirectory(*Dir,true);FWidgetRenderer Renderer(false);bool Passed=true;TArray<TSharedPtr<FJsonValue>> Rows;
 for(const FString Locale:{FString(TEXT("zh-Hans")),FString(TEXT("en"))})ForestLanguage::WithPreviewLanguage(Locale,[&](){for(FVector2D Size:{FVector2D(1280,800),FVector2D(720,900)})for(int32 Panel=0;Panel<4;++Panel){
  auto* Widget=NewObject<UForestNPCInteractionWidget>(W);if(!Widget->Initialize()){Passed=false;continue;}auto Slate=Widget->TakeWidget();FString Long;
  const bool IdleHidden=Widget->Root.IsValid() && Widget->Root->GetVisibility()==EVisibility::Collapsed;
  for(int I=0;I<12;++I)Long+=ForestLanguage::Pick(TEXT("这是一段用于检查滚动区域的长文本，按钮应当保留在固定位置。"),TEXT("This deliberately long passage checks scrolling while the controls stay in their reserved positions. "));
  if(Panel==0)Widget->ShowFinderSelection();
  if(Panel==1){TArray<FString> Items;for(int32 I=0;I<13;++I)Items.Add(FString::Printf(TEXT("Sample ingredient %d"),I+1));Widget->ShowFinderConfirmation(TEXT("Fawnia"),Items);Widget->ShowSelectedFee(Items[0]);Widget->FinderItemDescription->SetText(FText::FromString(Long));}
  if(Panel==2)Widget->ShowTravel(TEXT("Natta"),TEXT("Hearthfire Button"),Long);
  if(Panel==3)Widget->ShowConversation(TEXT("Morganna"),Long,TEXT(""),false);
  Widget->NativeTick(FGeometry::MakeRoot(FVector2f(Size),FSlateLayoutTransform()),0.f);
  auto* RT=FWidgetRenderer::CreateTargetFor(Size,TF_Bilinear,true);for(int32 Pass=0;Pass<4;++Pass){Slate->SlatePrepass();Renderer.DrawWidget(RT,Slate,Size,0);FlushRenderingCommands();}
  TArray<FColor> Pixels;RT->GameThread_GetRenderTargetResource()->ReadPixels(Pixels);bool OK=Pixels.Num()==int32(Size.X*Size.Y);TArray64<uint8> PNG;FString File=FString::Printf(TEXT("%s_%d_%d_panel%d.png"),*Locale,int32(Size.X),int32(Size.Y),Panel);if(OK){FImageUtils::PNGCompressImageArray(Size.X,Size.Y,Pixels,PNG);OK=FFileHelper::SaveArrayToFile(PNG,*(Dir/File));}
  TFunction<TSharedPtr<SWidget>(TSharedRef<SWidget>,FName)> Find=[&](TSharedRef<SWidget> Node,FName Tag)->TSharedPtr<SWidget>{if(Node->GetTag()==Tag)return Node;auto* Children=Node->GetChildren();for(int I=0;I<Children->Num();++I)if(auto Match=Find(Children->GetChildAt(I),Tag))return Match;return nullptr;};
  if(Panel==1||Panel==3){auto Button=Find(Slate,Panel==1?FName(TEXT("NpcFinderConfirm")):FName(TEXT("NpcDialogueSend")));OK&=Button.IsValid();if(Button){const auto G=Button->GetCachedGeometry();const auto P=G.GetAbsolutePosition(),S=G.GetAbsoluteSize();OK&=P.Y>=0 && P.Y+S.Y<=Size.Y && P.X>=0 && P.X+S.X<=Size.X;}}
  const bool ActiveVisible=Widget->Root.IsValid() && Widget->Root->GetVisibility().IsVisible();
  Widget->HidePanel();
  const bool HiddenAfterClose=Widget->Root.IsValid() && Widget->Root->GetVisibility()==EVisibility::Collapsed;
  Passed&=OK && IdleHidden && ActiveVisible && HiddenAfterClose;
  auto Row=MakeShared<FJsonObject>();
  Row->SetBoolField(TEXT("hidden_on_start_and_close"),IdleHidden && HiddenAfterClose);
  Row->SetBoolField(TEXT("opened"),ActiveVisible);
  Row->SetStringField(TEXT("file"),File);Row->SetBoolField(TEXT("rendered_and_controls_in_view"),OK);Rows.Add(MakeShared<FJsonValueObject>(Row));Slate=SNullWidget::NullWidget;
 }});
 W->DestroyWorld(false);auto Result=MakeShared<FJsonObject>();Result->SetBoolField(TEXT("passed"),Passed && Before==ForestLanguage::Current());Result->SetStringField(TEXT("type"),TEXT("actual NPC Slate, synthetic text/items, no gameplay or saves"));Result->SetArrayField(TEXT("frames"),Rows);FString Out;FJsonSerializer::Serialize(Result,TJsonWriterFactory<>::Create(&Out));return Out;
#else
 return TEXT("{\"passed\":false}");
#endif
}

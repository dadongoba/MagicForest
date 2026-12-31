#include "ForestLanguage.h"
#if WITH_EDITOR
#include "ForestAlchemy.h"
#include "ForestElementCodex.h"
#include "ForestMinimap.h"
#include "ForestBrewGraph.h"
#include "Engine/Texture2D.h"
#include "ForestDawnJournal.h"
#include "ForestHarvestMagic.h"
#include "ForestNPCInteraction.h"
#include "ForestFieldStyle.h"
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
 for(FVector2D Size:{FVector2D(1280,720),FVector2D(1620,1250),FVector2D(1000,1000),FVector2D(720,900)}){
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
 auto Pot=Find(Slate,TEXT("BrewLayoutPot")),Items=Find(Slate,TEXT("BrewLayoutItems"));
 if(Pot && Items && Actions && Widget->BrewGraph)
 {
  const auto& PG=Pot->GetCachedGeometry();
  const auto& IG=Items->GetCachedGeometry();
  const auto& AG=Actions->GetCachedGeometry();
  const auto Center=PG.LocalToAbsolute(PG.GetLocalSize()*.5f);
  const auto Target=Widget->BrewGraph->GetCachedGeometry().LocalToAbsolute(FVector2D(734,398.5));
  const auto Fits=[Size](const FGeometry& G){
   const auto P=G.GetAbsolutePosition(),S=G.GetAbsoluteSize();
   return P.X>=-1 && P.Y>=-1 && S.X>1 && S.Y>1 && P.X+S.X<=Size.X+1 && P.Y+S.Y<=Size.Y+1;
  };
  OK&=Fits(PG) && Fits(IG) && Fits(AG) && FVector2D(Center).Equals(FVector2D(Target),1.5f);
  if(Size.X<=Size.Y)OK&=IG.GetAbsolutePosition().Y>AG.GetAbsolutePosition().Y+AG.GetAbsoluteSize().Y;
  else OK&=IG.GetAbsolutePosition().X+IG.GetAbsoluteSize().X<PG.GetAbsolutePosition().X;
 }
 else OK=false;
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
  const auto Caption=ForestField::LiveText(TEXT("发送"),TEXT("Send"));
  for(const FString Lang:{FString(TEXT("zh-Hans")),FString(TEXT("en"))})
   ForestLanguage::WithPreviewLanguage(Lang,[&](){
    Valid &= Caption.Get().ToString()==(Lang==TEXT("en")?TEXT("Send"):TEXT("发送"));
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
    const FString Broken=ForestLanguage::Pick(TEXT("  到了。\r\n \t\n等我。\n"),TEXT("  Wait\r\n \t\nfor\u2028me.\n"));
    const FString Expected=ForestLanguage::Pick(TEXT("到了。等我。"),TEXT("Wait for me."));
    PanelWidget->ShowConversation(TEXT("Fawnia"),Broken,TEXT(""),false);
    Valid &= PanelWidget->Message->GetText().ToString()==Expected &&
     PanelWidget->LessonLeadIn->GetVisibility()==EVisibility::Collapsed &&
     PanelWidget->LessonHint->GetVisibility()==EVisibility::Collapsed &&
     PanelWidget->DialogueNote->GetVisibility()==EVisibility::Collapsed;
    PanelWidget->ShowHistory(TEXT("Fawnia"),TEXT("Test\r\n \nTest"));
    Valid &= PanelWidget->IsReadingHistory() && PanelWidget->HistoryText->GetText().ToString()==TEXT("Test\nTest");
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
 for(const FString Locale:{FString(TEXT("zh-Hans")),FString(TEXT("en"))})ForestLanguage::WithPreviewLanguage(Locale,[&](){for(FVector2D Size:{FVector2D(1280,800),FVector2D(720,900)}){
 auto* RT=FWidgetRenderer::CreateTargetFor(Size,TF_Bilinear,true);
 if(!RT){Passed=false;continue;}
 const FGeometry Geometry=FGeometry::MakeRoot(FVector2f(Size),FSlateLayoutTransform());
 for(int32 Panel=0;Panel<8;++Panel){
  auto* Widget=Panel<5?NewObject<UForestNPCInteractionWidget>(W):nullptr;
  auto* Notice=Panel==5?NewObject<UForestHarvestNoticeWidget>(W):nullptr;
  auto* Brew=Panel>=6?NewObject<UForestBrewWidget>(W):nullptr;
  UUserWidget* Screen=Widget;
  if(Notice)Screen=Notice;
  if(Brew)Screen=Brew;
  if(!Screen || !Screen->Initialize()){Passed=false;continue;}
  auto Slate=Screen->TakeWidget();
  TSharedPtr<SWidget> Root=Slate;
  if(Widget)Root=Widget->Root;
  if(!Root){Passed=false;continue;}
  if(!Widget)Root->SetVisibility(EVisibility::Collapsed);
  const bool IdleHidden=Root->GetVisibility()==EVisibility::Collapsed;
  if(!Widget)Root->SetVisibility(EVisibility::Visible);
  FString Long;
  for(int I=0;I<12;++I)Long+=ForestLanguage::Pick(TEXT("这是一段用于检查滚动区域的长文本，按钮应当保留在固定位置。"),TEXT("This deliberately long passage checks scrolling while the controls stay in their reserved positions. "));
  if(Panel==0)Widget->ShowFinderSelection();
  if(Panel==1){TArray<FString> Items;for(int32 I=0;I<13;++I)Items.Add(FString::Printf(TEXT("Sample ingredient %d"),I+1));Widget->ShowFinderConfirmation(TEXT("Fawnia"),Items);Widget->ShowSelectedFee(Items[0]);Widget->FinderItemDescription->SetText(FText::FromString(Long));}
  if(Panel==2)
  {
   // Accepted travel limits: 180 characters in Chinese, 85 words in English.
   const FString Travel=ForestLanguage::Pick(
    TEXT("炉火纽扣从你手心滚下，黄铜的边沿在林间的小径上磕磕绊绊，每到岔路，中央的火苗就向一侧歪去。你跟着那一点火光，绕过潮湿的树根，踏过覆满落叶的石头，趟过一条藏在草丛里的小溪，脚步稍一放慢，它也停下来等你。雨滴落在铜面上，发出细小的嘶声，你俯身伸手一拢，火苗便在掌心的阴影下重新亮起来。直到你看见前方的 Natta，纽扣才在她脚边晃了两下，倒向一侧，熄成了一小撮灰。"),
    TEXT("The Hearthfire Button tumbles from your palm, spins on its edge, and rolls ahead, its little flame leaning toward a gap between the trees. You follow the bright brass rim as it turns at each fork and waits whenever you slow down. A few drops of rain hiss on the metal, and the tiny flame dances back to life when you cup your hands around it. As soon as you spot Natta, the button rocks to a stop at her feet and crumbles into ash."));
   Widget->ShowTravel(TEXT("Natta"),ForestLanguage::Pick(TEXT("炉火纽扣"),TEXT("Hearthfire Button")),Travel);
  }
  if(Panel==3)Widget->ShowConversation(TEXT("Fawnia"),TEXT("…"),TEXT(""),false);
  if(Panel==4)
  {
   Widget->ShowConversation(TEXT("Fawnia"),Long,TEXT(""),false);
   Widget->ShowHistory(TEXT("Fawnia"),ForestLanguage::Pick(
    TEXT("你：今天能过河吗？\r\n \nFawnia：风还没起来。\n你：信都带了吗？\nFawnia：都在这儿。"),
    TEXT("You: Can we cross today?\r\n \nFawnia: There’s still no wind.\nYou: Did you bring the letters?\nFawnia: Every last one.")));
  }
  if(Widget)Widget->NativeTick(Geometry,0.f);
  if(Notice)
  {
   FForestMagicItem Item;
   Item.Name=TEXT("炉火\n纽扣");Item.EnglishName=TEXT("Hearthfire\r\nButton");
   Item.Description=TEXT("一枚黄铜纽扣，\n \n小火苗从磨旧的边缘探出头来。");
   Item.EnglishDescription=TEXT("A brass button shelters\r\n \n a tiny flame that leans out through its worn rim.");
   Item.PipValue=5;Item.Element=EAlchemyElement::Fire;
   Notice->NativeTick(Geometry,0.f);Notice->ShowItem(Item);
  }
  if(Brew)
  {
   // No subsystem Init, load, save, request or advancement. Only this new
   // object sees the synthetic receipt. Supply both translations up front.
   auto* A=NewObject<UForestAlchemy>(W);Brew->Owner=A;
   A->Save=NewObject<UForestAlchemySave>(A);A->Save->Day=1;
   A->Save->AcceptedCommissions={1,4,7};
   for(int32 Id:{1,4,7})
   {
    FForestBrewRecord R;R.Day=1;R.CommissionId=Id;R.Result.bValid=true;
    R.ReceiptId=FString::Printf(TEXT("layout-%d"),Id);
    R.Result.Target.Fire=Id==1?6:Id==7?3:0;R.Result.Target.Wind=Id==4?5:0;
    R.Result.Actual=R.Result.Target;R.WorldOutcome.Revision=1;
    R.WorldOutcome.Region=Id==1?TEXT("fire"):Id==4?TEXT("wind"):TEXT("water");
    R.Narrative=TEXT("天还没亮，炉砖就干透了。\r\n \n\nNatta 摸了摸炉壁，划亮了火柴。");
    R.EnglishNarrative=TEXT("The bricks dried before dawn.\r\n \n\nNatta felt the furnace wall and struck a match.");
    A->Save->Brews.Add(R);A->Save->PendingResultId=R.ReceiptId;
    if(Panel==6)break;
   }
   Brew->Refresh();Brew->NativeTick(Geometry,0.f);
   if(Panel==7)Brew->DawnJournal->Tick(Geometry,0.,0.f);
  }
  for(int32 Pass=0;Pass<4;++Pass){
   if(Panel==3 && Pass==1)Widget->ShowConversation(TEXT("Fawnia"),TEXT("\n \r\n")+Long+TEXT("\r\n ")+Long,TEXT(""),false);
   Slate->SlatePrepass();Renderer.DrawWidget(RT,Slate,Size,0);FlushRenderingCommands();}
  TArray<FColor> Pixels;RT->GameThread_GetRenderTargetResource()->ReadPixels(Pixels);bool OK=Pixels.Num()==int32(Size.X*Size.Y);TArray64<uint8> PNG;FString File=FString::Printf(TEXT("%s_%d_%d_panel%d.png"),*Locale,int32(Size.X),int32(Size.Y),Panel);if(OK){FImageUtils::PNGCompressImageArray(Size.X,Size.Y,Pixels,PNG);OK=FFileHelper::SaveArrayToFile(PNG,*(Dir/File));}
  if(Panel==3)
  {
   const FString Visible=Widget->Message->GetText().ToString();
   const auto Extent=Widget->Message->GetDesiredSize();
   OK &= Visible==(Long+Long).TrimStartAndEnd() && Extent.X>400 && Extent.Y<5200;
  }
  TFunction<TSharedPtr<SWidget>(TSharedRef<SWidget>,FName)> Find=[&](TSharedRef<SWidget> Node,FName Tag)->TSharedPtr<SWidget>{if(Node->GetTag()==Tag)return Node;auto* Children=Node->GetChildren();for(int I=0;Children && I<Children->Num();++I)if(auto Match=Find(Children->GetChildAt(I),Tag))return Match;return nullptr;};
  if(Panel==1||Panel==3){auto Button=Find(Slate,Panel==1?FName(TEXT("NpcFinderConfirm")):FName(TEXT("NpcDialogueSend")));OK&=Button.IsValid();if(Button){const auto G=Button->GetCachedGeometry();const auto P=G.GetAbsolutePosition(),S=G.GetAbsoluteSize();OK&=P.Y>=0 && P.Y+S.Y<=Size.Y && P.X>=0 && P.X+S.X<=Size.X;}}
  if(Panel==1)
  {
   auto Label=Find(Slate,TEXT("NpcFinderItemName"));
   OK &= Label.IsValid() && Label->GetCachedGeometry().GetLocalSize().X>0 &&
    Label->GetDesiredSize().X<=Label->GetCachedGeometry().GetLocalSize().X+1.f;
  }
  if(Panel==2)
  {
   const auto Fee=Widget->TravelFee->GetCachedGeometry(),Hint=Widget->TravelHint->GetCachedGeometry();
   OK &= Fee.GetAbsoluteSize().Y>=12.f && Hint.GetAbsoluteSize().Y>=12.f &&
    Fee.GetAbsolutePosition().Y+Fee.GetAbsoluteSize().Y<=Hint.GetAbsolutePosition().Y+1.f &&
    Hint.GetAbsolutePosition().Y+Hint.GetAbsoluteSize().Y<=Size.Y;
  }
  if(Panel==4)
   OK &= Widget->IsReadingHistory() && Widget->HistoryText->GetDesiredSize().X>100 &&
    !Widget->HistoryText->GetText().ToString().Contains(TEXT("\n\n"));
  if(Notice)
   OK &= Notice->ItemName->GetText().ToString()==ForestLanguage::Pick(TEXT("炉火纽扣"),TEXT("Hearthfire Button")) &&
    !Notice->Text->GetText().ToString().Contains(TEXT("\n")) && Notice->Text->GetDesiredSize().X>260;
  if(Brew)
  {
   const bool Daily=Panel==7;
   OK &= Brew->DawnJournal->GetVisibility().IsVisible()==Daily && Brew->Owner->IsDayResolved(1)==Daily;
   if(!Daily)OK &= Find(Slate,TEXT("BrewDeliveryProgress")).IsValid() && Find(Slate,TEXT("BrewNextRequest")).IsValid();
   else
   {
    const FString Task=SForestDawnJournal::TaskLabel(1);
    TFunction<bool(TSharedRef<SWidget>)> HasTask=[&](TSharedRef<SWidget> Node){
     if(Node->GetType()==FName(TEXT("STextBlock")) && StaticCastSharedRef<STextBlock>(Node)->GetText().ToString()==Task)
      return Node->GetCachedGeometry().GetLocalSize().X>0;
     auto* Children=Node->GetChildren();
     for(int32 I=0;Children && I<Children->Num();++I)if(HasTask(Children->GetChildAt(I)))return true;
     return false;
    };
    OK &= HasTask(Slate);
   }
  }
  const bool ActiveVisible=Root->GetVisibility().IsVisible();
  if(Widget)Widget->HidePanel();else Root->SetVisibility(EVisibility::Collapsed);
  const bool HiddenAfterClose=Root->GetVisibility()==EVisibility::Collapsed;
  Passed&=OK && IdleHidden && ActiveVisible && HiddenAfterClose;
  auto Row=MakeShared<FJsonObject>();
  Row->SetBoolField(TEXT("hidden_on_start_and_close"),IdleHidden && HiddenAfterClose);
  Row->SetBoolField(TEXT("opened"),ActiveVisible);
  Row->SetStringField(TEXT("file"),File);Row->SetBoolField(TEXT("rendered_and_controls_in_view"),OK);Rows.Add(MakeShared<FJsonValueObject>(Row));Slate=SNullWidget::NullWidget;
 }
 // Reuse the game's captured minimap, without streaming the level or interacting with its actors.
 auto* Map=NewObject<UForestMinimapWidget>(W);
 if(Map->Initialize() && Map->MapTexture)
 {
  auto Page=Map->TakeWidget();
  Map->PlayerLocation=FVector(45900,45900,0);
  Map->HomeLocation=FVector(44820,13210,-8950);Map->bHasHome=true;
  Map->PlayerHeading=45;
  Map->Markers.Add({FVector(47900,44500,0),TEXT("Fawnia"),FLinearColor(.79f,.5f,.2f)});
  int32 PreviousArea=0;
  for(int32 Mode=0;Mode<2;++Mode)
  {
   if(Mode)Map->ToggleOverview();
   for(int32 Pass=0;Pass<4;++Pass)
   {
    Page->SlatePrepass();Renderer.DrawWidget(RT,Page,Size,0);FlushRenderingCommands();
   }
   const FString File=FString::Printf(TEXT("%s_%d_%d_%s.png"),*Locale,int32(Size.X),int32(Size.Y),Mode?TEXT("map"):TEXT("minimap"));
   TArray<FColor> Pixels;
   bool Saved=RT->GameThread_GetRenderTargetResource()->ReadPixels(Pixels) && Pixels.Num()==int32(Size.X*Size.Y);
   int32 Area=0;
   if(Saved)
   {
    for(const FColor Pixel:Pixels)Area+=(Pixel.R>15 || Pixel.G>15 || Pixel.B>15)?1:0;
    TArray64<uint8> PNG;FImageUtils::PNGCompressImageArray(Size.X,Size.Y,Pixels,PNG);
    Saved=PNG.Num()>0 && FFileHelper::SaveArrayToFile(PNG,*(Dir/File));
   }
   const bool OK=Saved && Area>500 && (!Mode || Area>PreviousArea) && Map->bOverview==bool(Mode)
    && Map->WorldToMapUV(Map->PlayerLocation).Equals(FVector2D(.5,.5),.001);
   auto Row=MakeShared<FJsonObject>();
   Row->SetStringField(TEXT("file"),File);Row->SetBoolField(TEXT("rendered_and_map_mode_correct"),OK);
   Row->SetNumberField(TEXT("painted_pixels"),Area);Rows.Add(MakeShared<FJsonValueObject>(Row));Passed&=OK;
   PreviousArea=Area;
  }
 }
 else Passed=false;
 {
  auto CapturePage=[&](const TCHAR* Id,TSharedRef<SWidget> Page,const FString& Content,
                       const FString& Control1,const FString& Control2,bool Ready)
  {
   for(int32 Pass=0;Pass<4;++Pass)
   {
    Page->SlatePrepass();Renderer.DrawWidget(RT,Page,Size,0.f);FlushRenderingCommands();
   }
   bool BodyFound=false,FirstFound=false,LastFound=false;
   TFunction<void(TSharedRef<SWidget>)> Visit=[&](TSharedRef<SWidget> Node)
   {
    if(!Node->GetVisibility().IsVisible())return;
    if(Node->GetType()==FName(TEXT("STextBlock")))
    {
     const FString Text=StaticCastSharedRef<STextBlock>(Node)->GetText().ToString();
     const auto G=Node->GetCachedGeometry();
     const auto P=G.GetAbsolutePosition(),S=G.GetAbsoluteSize();
     const bool Valid=S.X>1 && S.Y>1;
     const bool Fits=Valid && P.X>=-1 && P.Y>=-1 && P.X+S.X<=Size.X+1 && P.Y+S.Y<=Size.Y+1;
     BodyFound|=Valid && !Content.IsEmpty() && Text==Content;
     FirstFound|=Fits && Text==Control1;
     LastFound|=Fits && Text==Control2;
    }
    auto* Children=Node->GetChildren();
    for(int32 I=0;Children && I<Children->Num();++I)Visit(Children->GetChildAt(I));
   };
   Visit(Page);
   const FString File=FString::Printf(TEXT("%s_%d_%d_%s.png"),*Locale,int32(Size.X),int32(Size.Y),Id);
   TArray<FColor> Pixels;
   auto* Resource=RT->GameThread_GetRenderTargetResource();
   bool Saved=Resource && Resource->ReadPixels(Pixels) && Pixels.Num()==int32(Size.X*Size.Y);
   if(Saved)
   {
    TArray64<uint8> PNG;FImageUtils::PNGCompressImageArray(Size.X,Size.Y,Pixels,PNG);
    Saved=PNG.Num()>0 && FFileHelper::SaveArrayToFile(PNG,*(Dir/File));
   }
   const bool OK=Saved && Ready && BodyFound && FirstFound && LastFound;
   auto Row=MakeShared<FJsonObject>();
   Row->SetStringField(TEXT("file"),File);Row->SetBoolField(TEXT("rendered_and_controls_in_view"),OK);
   Row->SetBoolField(TEXT("fixture_ready"),Ready);Row->SetBoolField(TEXT("content_found"),BodyFound);
   Row->SetBoolField(TEXT("first_control_in_view"),FirstFound);Row->SetBoolField(TEXT("last_control_in_view"),LastFound);
   Row->SetBoolField(TEXT("saved"),Saved);Rows.Add(MakeShared<FJsonValueObject>(Row));Passed&=OK;
  };
  const auto Pick=[](const TCHAR* Z,const TCHAR* E){return ForestLanguage::Pick(Z,E);};
  auto* Codex=NewObject<UForestElementCodex>(W);
  auto* Book=NewObject<UForestElementCodexWidget>(W);Book->Owner=Codex;
  if(Book->Initialize())
  {
   auto Page=Book->TakeWidget();Book->StartReading(false);Book->NativeTick(Geometry,0.f);
   const auto* Entry=Codex->CurrentEntry();
   const bool Loaded=Entry && Codex->Entries.Num()==30 && Codex->LoadError.IsEmpty();
   const FString Prev=Pick(TEXT("上一页"),TEXT("Prev")),Next=Pick(TEXT("下一页"),TEXT("Next"));
   CapturePage(TEXT("book"),Page,Entry?Entry->Title:FString(),Prev,Next,Loaded);
   if(Book->bSinglePage)
   {
    Book->bIndexOpen=true;Book->Refresh();
    const FString Label=Entry?FString::Printf(TEXT("%02d   %s"),Entry->Strength,*Entry->Title):FString();
    CapturePage(TEXT("book_index"),Page,Label,Prev,Next,Loaded);
   }
  }
  else Passed=false;

  // Never create a player or touch their Backpack. Translations are present before Refresh().
  auto* Harvest=NewObject<UForestHarvestMagic>(W);
  Harvest->Ledger=NewObject<UForestMagicItemSave>(Harvest);
  Harvest->bLayoutBag=true;
  auto AddItem=[&](EAlchemyElement Element,int32 Pip,const TCHAR* Z,const TCHAR* E,const TCHAR* ZD,const TCHAR* ED)
  {
   auto& Item=Harvest->Ledger->Items.AddDefaulted_GetRef();
   Item.Id=FString::Printf(TEXT("layout-item-%d"),Harvest->Ledger->Items.Num());
   Item.InventoryKey=Item.Id;Item.Name=Z;Item.Description=ZD;Item.EnglishName=E;Item.EnglishDescription=ED;
   Item.Element=Element;Item.PipValue=Pip;Item.HarvestDay=1;
  };
  AddItem(EAlchemyElement::Fire,5,TEXT("炉火纽扣"),TEXT("Hearthfire Button"),
   TEXT("一枚黄铜纽扣，小火苗从磨旧的边缘探出头来。"),TEXT("A tiny flame peeks over the worn rim of a brass button."));
  AddItem(EAlchemyElement::Wind,3,TEXT("风铃草"),TEXT("Bellflower"),
   TEXT("风一吹，花瓣就轻轻作响。"),TEXT("Its petals chime in the breeze."));
  AddItem(EAlchemyElement::Water,4,TEXT("潮汐贝壳"),TEXT("Tidal Shell"),
   TEXT("壳里藏着一小片海。"),TEXT("A little sea rests inside the shell."));
  auto* Bag=NewObject<UForestMagicInventoryWidget>(W);Bag->Owner=Harvest;
  if(Bag->Initialize())
  {
   auto Page=Bag->TakeWidget();Bag->NativeTick(Geometry,0.f);
   const FString Key=Harvest->Ledger->Items[0].InventoryKey;
   Bag->OpenGatheredItem(Key);
   CapturePage(TEXT("bag"),Page,Pick(TEXT("炉火纽扣"),TEXT("Hearthfire Button")),
    Pick(TEXT("J   翻开魔法书"),TEXT("J   Spellbook")),Pick(TEXT("B / Esc   合上背包"),TEXT("B / Esc   Close bag")),
    Bag->DisplayOrder.Num()==3 && Bag->Selected==Key && Harvest->ElementCount()==3 && Harvest->Requests.IsEmpty());
  }
  else Passed=false;

  // The journal fetches its subsystem from W in RebuildWidget(). Only seed this isolated world's copy.
  auto* FixtureAlchemy=W->GetSubsystem<UForestAlchemy>();
  if(FixtureAlchemy && !FixtureAlchemy->Save)
  {
   FixtureAlchemy->Save=NewObject<UForestAlchemySave>(FixtureAlchemy);
   FixtureAlchemy->Save->Day=1;FixtureAlchemy->Save->AcceptedCommissions={1,4,7};
   auto* Journal=NewObject<UForestTaskJournalWidget>(W);Journal->Owner=Codex;
   if(Journal->Initialize())
   {
    auto Page=Journal->TakeWidget();Journal->NativeTick(Geometry,0.f);
    const FString Prev=Pick(TEXT("上一份"),TEXT("Prev")),Next=Pick(TEXT("下一份"),TEXT("Next"));
    const FString Note=FixtureAlchemy->CommissionNote(1);
    const bool Loaded=Journal->EntryId==1 && !Note.IsEmpty();
    CapturePage(TEXT("journal"),Page,Journal->bSinglePage?Pick(TEXT("委托手札"),TEXT("Commission journal")):Note,Prev,Next,Loaded);
    if(Journal->bSinglePage)
    {
     Journal->bList=false;Journal->Refresh();
     CapturePage(TEXT("journal_entry"),Page,Note,Prev,Next,Loaded);
    }
   }
   else Passed=false;
   FixtureAlchemy->Save=nullptr;
  }
  else Passed=false;
 }
 }});
 W->DestroyWorld(false);auto Result=MakeShared<FJsonObject>();Result->SetBoolField(TEXT("passed"),Passed && Before==ForestLanguage::Current());Result->SetStringField(TEXT("type"),TEXT("actual Slate panels with synthetic items and commissions, no gameplay or saves"));Result->SetArrayField(TEXT("frames"),Rows);FString Out;FJsonSerializer::Serialize(Result,TJsonWriterFactory<>::Create(&Out));return Out;
#else
 return TEXT("{\"passed\":false}");
#endif
}

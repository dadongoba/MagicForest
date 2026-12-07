#include "ForestLanguage.h"
#if WITH_EDITOR
#include "ForestAlchemy.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Slate/WidgetRenderer.h"
#include "Framework/Application/SlateApplication.h"
#include "Interfaces/ISlateRHIRendererModule.h"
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
 TFunction<TSharedPtr<SWidget>(TSharedRef<SWidget>,FName)> Find=[&](TSharedRef<SWidget> Node,FName Tag)->TSharedPtr<SWidget>{if(Node->GetTag()==Tag)return Node;auto* Children=Node->GetChildren();for(int I=0;I<Children->Num();++I)if(auto Match=Find(Children->GetChildAt(I),Tag))return Match;return nullptr;};
 TArray<float> Positions;for(int I=0;I<6;++I){auto Node=Find(Slate,FName(*FString::Printf(TEXT("SlotTools%d"),I)));OK&=Node.IsValid();Positions.Add(Node?Node->GetCachedGeometry().GetAbsolutePosition().Y:-10000);}
 auto Actions=Find(Slate,TEXT("WorkbenchActions"));OK&=Actions.IsValid();Positions.Add(Actions?Actions->GetCachedGeometry().GetAbsolutePosition().Y:-10000);
 for(int I=1;I<6;++I)OK&=FMath::Abs(Positions[I]-Positions[0])<1.f;
 if(!Stress)Baseline=Positions;else for(int I=0;I<Positions.Num();++I)OK&=FMath::Abs(Positions[I]-Baseline[I])<1.f;
 Passed&=OK;auto R=MakeShared<FJsonObject>();R->SetStringField(TEXT("file"),Name);R->SetBoolField(TEXT("rendered_and_buttons_fixed"),OK);R->SetBoolField(TEXT("long_text"),Stress);R->SetNumberField(TEXT("width"),Size.X);R->SetNumberField(TEXT("height"),Size.Y);Rows.Add(MakeShared<FJsonValueObject>(R));
 }}});
 Passed&=Before==ForestLanguage::Current();Slate=SNullWidget::NullWidget;Widget=nullptr;W->DestroyWorld(false);
 auto R=MakeShared<FJsonObject>();R->SetBoolField(TEXT("passed"),Passed);R->SetBoolField(TEXT("player_locale_unchanged"),Before==ForestLanguage::Current());R->SetStringField(TEXT("type"),TEXT("actual Slate workbench with authoring fixture, not gameplay"));R->SetArrayField(TEXT("frames"),Rows);
 FString Out;auto Writer=TJsonWriterFactory<>::Create(&Out);FJsonSerializer::Serialize(R,Writer);return Out;
#else
 return TEXT("{\"passed\":false}");
#endif
}

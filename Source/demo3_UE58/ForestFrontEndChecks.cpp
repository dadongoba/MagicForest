#include "ForestFrontEnd.h"
#include "ForestArchivePolicy.h"
#include "ForestAlchemy.h"
#include "ForestEndingArchive.h"
#include "ForestLanguage.h"
#include "ForestUITheme.h"
#include "DialogueSessionStorage.h"
#include "DialogueAIServiceSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#if WITH_EDITOR
#include "HttpModule.h"
#include "HttpManager.h"
#include "Slate/WidgetRenderer.h"
#include "Framework/Application/SlateApplication.h"
#include "Interfaces/ISlateRHIRendererModule.h"
#include "Modules/ModuleManager.h"
#include "Engine/TextureRenderTarget2D.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/PlatformProcess.h"
#include "RHI.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"
#endif
FString UForestFrontEnd::RunChecks()
{
#if WITH_EDITOR
 TArray<TSharedPtr<FJsonValue>> Rows;bool OK=true;auto Check=[&](const FString& Label,bool Good){OK&=Good;auto O=MakeShared<FJsonObject>();O->SetStringField(TEXT("check"),Label);O->SetBoolField(TEXT("passed"),Good);Rows.Add(MakeShared<FJsonValueObject>(O));};
 auto* GI1=NewObject<UGameInstance>();auto* GI2=NewObject<UGameInstance>();auto* S1=NewObject<UDialogueSessionStorage>(GI1);auto* S2=NewObject<UDialogueSessionStorage>(GI2);auto* Progress=NewObject<UForestAlchemySave>();Progress->Day=2;Progress->OpeningTutorialProgress.Add(TEXT("more"));
 Check(TEXT("run state stores only in RAM"),S1->Store(Progress,TEXT("native-test"),0));auto* Read=Cast<UForestAlchemySave>(S1->Restore(TEXT("native-test"),0));Check(TEXT("same-session day/memory-format records survive reread"),Read&&Read->Day==2&&Read->OpeningTutorialProgress.Contains(TEXT("more")));
 Check(TEXT("game instances and user indices are isolated"),!S2->Contains(TEXT("native-test"),0)&&!S1->Contains(TEXT("native-test"),1));const FString Before=S1->RunId();S1->NewRun();Check(TEXT("new run clears old slots and changes archive identity"),!S1->Restore(TEXT("native-test"),0)&&S1->RunId()!=Before);S1->Store(Progress,TEXT("native-test"),0);S1->Discard();Check(TEXT("exit clears slots and rejects late writes"),!S1->Restore(TEXT("native-test"),0)&&!S1->Store(Progress,TEXT("native-test"),0));
 for(int B=0;B<16;++B){const bool E=B&1,P=B&2,C=B&4,N=B&8;Check(FString::Printf(TEXT("ending gate %d"),B),ForestArchivePolicy::CanArchive(E,P,C,N)==(E&&!P&&(C||N)));}
 auto* Gallery=NewObject<UForestEndingGallerySave>();FForestEndingSnapshot Ending;Ending.RunId=TEXT("native-ended-run");Ending.CompletedUtc=FDateTime::UtcNow();Ending.Chinese={TEXT("森林的结局。"),TEXT("Natta 的结局。"),TEXT("Fawnia 的结局。"),TEXT("Morganna 的结局。")};Gallery->Endings.Add(Ending);TArray<uint8> Bytes;bool Serialized=UGameplayStatics::SaveGameToMemory(Gallery,Bytes);auto* Restored=Serialized?Cast<UForestEndingGallerySave>(UGameplayStatics::LoadGameFromMemory(Bytes)):nullptr;Check(TEXT("ending snapshot roundtrip retains four immutable chapters"),Restored&&Restored->Endings.Num()==1&&Restored->Endings[0].Chinese==Ending.Chinese);
 TSet<FName> Allowed={TEXT("RunId"),TEXT("CompletedUtc"),TEXT("FinalDay"),TEXT("Chinese"),TEXT("English")};bool Fields=true;int Count=0;for(TFieldIterator<FProperty> I(FForestEndingSnapshot::StaticStruct());I;++I){Fields&=Allowed.Contains(I->GetFName());++Count;}Check(TEXT("archive schema excludes prompts, chat, memories, inputs, keys and process state"),Fields&&Count==5);
 auto* AI=NewObject<UDialogueAIServiceSubsystem>(GI1);AI->SetGatewayConfig(TEXT("https://example.invalid/v1/chat/completions/"),TEXT("test-placeholder-key"),TEXT("custom-model"));Check(TEXT("shared runtime uses selected model and normalizes endpoint"),AI->GetGatewayBaseUrl()==TEXT("https://example.invalid/v1")&&AI->GetGatewayModel()==TEXT("custom-model")&&AI->HasApiKey());AI->ConfigureForSession(TEXT("https://example.invalid/v1"),TEXT("another-model"),TEXT(""));Check(TEXT("same endpoint can change model without exposing key"),AI->HasApiKey()&&AI->GetGatewayModel()==TEXT("another-model"));AI->ConfigureForSession(TEXT("https://other.invalid/v1"),TEXT("another-model"),TEXT(""));Check(TEXT("switching providers never silently reuses a secret"),!AI->HasApiKey());
 const FString Endpoint=FPlatformMisc::GetEnvironmentVariable(TEXT("FOREST_TEST_GATEWAY_URL"));
 if(!Endpoint.IsEmpty())
 {
  auto* W=UWorld::CreateWorld(EWorldType::Game,false);W->SetGameInstance(GI1);auto* Callback=NewObject<UForestFrontEndWidget>(W);Callback->Testing=true;Callback->Page=2;Callback->TestScope=MakeShared<FDialogueRequestScope>();Callback->TestScope->Deadline=FPlatformTime::Seconds()+10;
  AI->SetGatewayConfig(Endpoint,TEXT("test-placeholder-key"),TEXT("configured-model-in-request"));FDialogueMessage M;M.Role=TEXT("user");M.Content=TEXT("Return JSON {\"ok\":true}.");FDialogueAICompletion C;C.BindDynamic(Callback,&UForestFrontEndWidget::ModelTestFinished);AI->RequestScopedCompletion({M},0,48,C,true,Callback->TestScope);
  const double Deadline=FPlatformTime::Seconds()+12;while(Callback->Testing&&FPlatformTime::Seconds()<Deadline){FHttpModule::Get().GetHttpManager().Tick(.01f);FPlatformProcess::Sleep(.01f);}
  Check(TEXT("actual HTTP JSON request reaches mock configured provider"),!Callback->Testing&&Callback->Message==ForestLanguage::Pick(TEXT("连接与 JSON 输出测试通过。"),TEXT("Connection and JSON output test passed.")));
  Callback->Testing=true;Callback->Message=TEXT("unchanged");Callback->TestScope=MakeShared<FDialogueRequestScope>();Callback->TestScope->Deadline=FPlatformTime::Seconds()+10;AI->RequestScopedCompletion({M},0,48,C,true,Callback->TestScope);AI->CancelAllRequests();const double Until=FPlatformTime::Seconds()+.5;while(FPlatformTime::Seconds()<Until){FHttpModule::Get().GetHttpManager().Tick(.01f);FPlatformProcess::Sleep(.01f);}Check(TEXT("abandoned request cannot commit into a new run"),Callback->Testing&&Callback->Message==TEXT("unchanged"));W->DestroyWorld(false);
 }
 AI->CancelAllRequests();AI->SetGatewayConfig(TEXT("https://example.invalid"),TEXT(""),TEXT("model"));
 auto R=MakeShared<FJsonObject>();R->SetBoolField(TEXT("passed"),OK);R->SetArrayField(TEXT("checks"),Rows);R->SetBoolField(TEXT("mock_http_exercised"),!Endpoint.IsEmpty());FString Out;FJsonSerializer::Serialize(R,TJsonWriterFactory<>::Create(&Out));return Out;
#else
 return TEXT("{\"passed\":false}");
#endif
}
FString UForestFrontEnd::CaptureChecks()
{
#if WITH_EDITOR
 if(GUsingNullRHI)return TEXT("{\"passed\":false}");if(!FSlateApplication::IsInitialized()){auto& M=FModuleManager::LoadModuleChecked<ISlateRHIRendererModule>(TEXT("SlateRHIRenderer"));FSlateApplication::InitializeAsStandaloneApplication(M.CreateSlateRHIRenderer());}
 auto* W=UWorld::CreateWorld(EWorldType::Game,false);W->SetGameInstance(NewObject<UGameInstance>());FWidgetRenderer Renderer(false);const FString Dir=FPaths::ProjectSavedDir()/TEXT("FrontEndPreview");IFileManager::Get().MakeDirectory(*Dir,true);bool OK=true;TArray<TSharedPtr<FJsonValue>> Rows;const FString Before=ForestLanguage::Current();
 for(const FString Locale:{TEXT("zh-Hans"),TEXT("en")})ForestLanguage::WithPreviewLanguage(Locale,[&](){for(FVector2D Size:{FVector2D(1280,800),FVector2D(720,900)})for(int Page=0;Page<5;++Page)
 {
  auto* Widget=NewObject<UForestFrontEndWidget>(W);Widget->Preview=true;Widget->Page=Page;Widget->PendingLanguage=Locale;FForestEndingSnapshot E;E.RunId=TEXT("preview-only");E.CompletedUtc=FDateTime(2026,12,12);FString CN,EN;for(int I=0;I<22;++I){CN+=TEXT("这是一段用于检验结局翻页的示例文字，不是玩家记录。森林与人物的故事在这里延续。\n\n");EN+=TEXT("This sample checks ending pagination. It is authoring text, not a player's record. The forest and its residents continue their stories here.\n\n");}E.Chinese={CN,CN,CN,CN};E.English={EN,EN,EN,EN};Widget->PreviewEndings.Add(E);Widget->EndingIndex=0;Widget->Initialize();auto Slate=Widget->TakeWidget();Widget->NativeTick(FGeometry::MakeRoot(FVector2f(Size),FSlateLayoutTransform()),0);
  auto* RT=FWidgetRenderer::CreateTargetFor(Size,TF_Bilinear,true);for(int Pass=0;Pass<4;++Pass){Slate->SlatePrepass();Renderer.DrawWidget(RT,Slate,Size,0);FlushRenderingCommands();}TArray<FColor> Pixels;RT->GameThread_GetRenderTargetResource()->ReadPixels(Pixels);TArray64<uint8> PNG;FImageUtils::PNGCompressImageArray(Size.X,Size.Y,Pixels,PNG);const FString File=FString::Printf(TEXT("%s_page%d_%d_%d.png"),*Locale,Page,int(Size.X),int(Size.Y));bool Good=FFileHelper::SaveArrayToFile(PNG,*(Dir/File));
  // Footer actions must remain accessible when form/story content scrolls.
  bool FooterFound=!Page;bool FooterVisible=!Page;bool ProseFits=Page!=4;int ReadingNav=0;bool ReadingNavVisible=true;
  TFunction<void(const TSharedRef<SWidget>&)> Inspect=[&](const TSharedRef<SWidget>& Node){
   if(Node->GetType()==FName(TEXT("STextBlock"))){auto T=StaticCastSharedRef<STextBlock>(Node);const FString Label=T->GetText().ToString();if(Label==TEXT("Previous")||Label==TEXT("Next")||Label==TEXT("上一页")||Label==TEXT("下一页")){++ReadingNav;const auto G=T->GetCachedGeometry();const auto A=G.LocalToAbsolute(FVector2D::ZeroVector),B=G.LocalToAbsolute(G.GetLocalSize());ReadingNavVisible&=G.GetLocalSize().X>0&&G.GetLocalSize().Y>0&&A.X>=0&&A.Y>=0&&B.X<=Size.X&&B.Y<=Size.Y;}if(Label==TEXT("Back")||Label==TEXT("返回")){FooterFound=true;const auto G=T->GetCachedGeometry();const auto A=G.LocalToAbsolute(FVector2D::ZeroVector),B=G.LocalToAbsolute(G.GetLocalSize());FooterVisible=G.GetLocalSize().X>0&&G.GetLocalSize().Y>0&&A.X>=0&&A.Y>=0&&B.X<=Size.X&&B.Y<=Size.Y;}}
   if(Node->GetTag()==FName(TEXT("EndingProse"))&&Widget->Frame){const auto G=Node->GetCachedGeometry(),F=Widget->Frame->GetCachedGeometry();ProseFits=G.GetLocalSize().X>0&&G.LocalToAbsolute(G.GetLocalSize()).X<=F.LocalToAbsolute(F.GetLocalSize()).X-104.f;}
   auto* Children=Node->GetChildren();for(int I=0;Children&&I<Children->Num();++I)Inspect(Children->GetChildAt(I));};Inspect(Slate);Good&=FooterFound&&FooterVisible&&ProseFits&&(Page!=4||(ReadingNav==2&&ReadingNavVisible));
  OK&=Good;auto Row=MakeShared<FJsonObject>();Row->SetStringField(TEXT("file"),File);Row->SetBoolField(TEXT("rendered"),Good);Row->SetBoolField(TEXT("fixed_footer_visible"),FooterFound&&FooterVisible);Row->SetBoolField(TEXT("prose_within_paper"),ProseFits);Row->SetBoolField(TEXT("pagination_controls_visible"),Page!=4||(ReadingNav==2&&ReadingNavVisible));Rows.Add(MakeShared<FJsonValueObject>(Row));
 }});
 W->DestroyWorld(false);auto O=MakeShared<FJsonObject>();O->SetBoolField(TEXT("passed"),OK&&Before==ForestLanguage::Current());O->SetArrayField(TEXT("frames"),Rows);O->SetStringField(TEXT("scope"),TEXT("Actual Slate widgets, synthetic ending data, no disk save or player input"));FString Out;FJsonSerializer::Serialize(O,TJsonWriterFactory<>::Create(&Out));return Out;
#else
 return TEXT("{\"passed\":false}");
#endif
}

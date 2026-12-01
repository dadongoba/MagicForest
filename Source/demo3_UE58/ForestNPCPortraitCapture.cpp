#include "ForestNPCPortraitCapture.h"
#if WITH_EDITOR
#include "Engine/World.h"
#include "ForestNPCInteraction.h"
#include "ForestAlchemy.h"
#include "ForestNPCPortraits.h"
#include "Slate/WidgetRenderer.h"
#include "Framework/Application/SlateApplication.h"
#include "Interfaces/ISlateRHIRendererModule.h"
#include "Modules/ModuleManager.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "GameFramework/Character.h"
#include "Animation/AnimSequence.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ShaderCompiler.h"
#include "AssetCompilingManager.h"
#include "RenderingThread.h"
#include "RHI.h"
#include "ImageUtils.h"
#include "Widgets/SNullWidget.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#endif

FString UForestNPCPortraitCapture::CapturePortraits()
{
#if WITH_EDITOR
 if(GUsingNullRHI)return TEXT("{\"passed\":false,\"error\":\"real RHI required\"}");
 struct FSubject {const TCHAR* Id;const TCHAR* Blueprint;const TCHAR* Idle;};
 const FSubject Subjects[]={
  {TEXT("Novelist"),TEXT("/Game/NPC/AI/BP_NPC_WanderTest.BP_NPC_WanderTest_C"),TEXT("/Game/KindWitch/Demo/Animations/ThirdPersonIdle.ThirdPersonIdle")},
  {TEXT("Blacksmith"),TEXT("/Game/NPC/AI/BP_NPC_Natta_Wander.BP_NPC_Natta_Wander_C"),TEXT("/Game/Natta/Demo/ThirdPersonIdle.ThirdPersonIdle")},
  {TEXT("Operator"),TEXT("/Game/NPC/AI/BP_NPC_Fawnia_Wander.BP_NPC_Fawnia_Wander_C"),TEXT("/Game/Fawnia/Demo/Animations/MF_Idle.MF_Idle")}
 };
 auto* W=UWorld::CreateWorld(EWorldType::Game,false,FName(TEXT("ForestPortraitAuthoring")));
 if(!W)return TEXT("{\"passed\":false,\"error\":\"world creation failed\"}");
 const FString Directory=FPaths::ProjectContentDir()/TEXT("UI/Textures/NPCPortraits");IFileManager::Get().MakeDirectory(*Directory,true);
 const auto AddLight=[&](FRotator Rotation,float Intensity,FLinearColor Color)
 {
  auto* A=W->SpawnActor<AActor>();auto* L=NewObject<UDirectionalLightComponent>(A);A->SetRootComponent(L);
  L->SetMobility(EComponentMobility::Movable);L->SetIntensity(Intensity);L->SetLightColor(Color);L->SetCastShadows(false);L->RegisterComponent();A->SetActorRotation(Rotation);
 };
 AddLight(FRotator(-35,155,0),4,FLinearColor(1,.94f,.83f));
 AddLight(FRotator(-15,-140,0),1.5f,FLinearColor(.77f,.86f,1));
 AddLight(FRotator(-30,-15,0),2,FLinearColor(.95f,1,.85f));
 auto* Camera=W->SpawnActor<AActor>();auto* Capture=NewObject<USceneCaptureComponent2D>(Camera);Camera->SetRootComponent(Capture);
 Capture->bCaptureEveryFrame=false;Capture->bCaptureOnMovement=false;Capture->ProjectionType=ECameraProjectionMode::Orthographic;
 Capture->CaptureSource=ESceneCaptureSource::SCS_FinalColorLDR;
 Capture->ShowFlags.SetTemporalAA(false);Capture->ShowFlags.SetMotionBlur(false);Capture->ShowFlags.SetFog(false);Capture->ShowFlags.SetAtmosphere(false);
 Capture->PostProcessSettings.bOverride_AutoExposureMethod=true;Capture->PostProcessSettings.AutoExposureMethod=EAutoExposureMethod::AEM_Manual;
 Capture->RegisterComponent();
 auto* RT=NewObject<UTextureRenderTarget2D>();RT->InitCustomFormat(1024,1152,PF_B8G8R8A8,false);RT->UpdateResourceImmediate(true);Capture->TextureTarget=RT;
 auto* Back=W->SpawnActor<AActor>();auto* BackMesh=NewObject<UStaticMeshComponent>(Back);Back->SetRootComponent(BackMesh);
 BackMesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane")));
 auto* BackBase=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineMaterials/EmissiveMeshMaterial.EmissiveMeshMaterial"));
 auto* BackMat=UMaterialInstanceDynamic::Create(BackBase,BackMesh);BackMat->SetVectorParameterValue(TEXT("Color"),FLinearColor(.035f,.055f,.038f));BackMesh->SetMaterial(0,BackMat);
 BackMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);BackMesh->SetCastShadow(false);BackMesh->RegisterComponent();BackMesh->SetWorldScale3D(FVector(10));
 TArray<TSharedPtr<FJsonValue>> Rows;bool Passed=true;
 for(const auto& S:Subjects)
 {
  auto Row=MakeShared<FJsonObject>();Row->SetStringField(TEXT("id"),S.Id);Row->SetStringField(TEXT("blueprint"),S.Blueprint);
  auto* Class=LoadClass<ACharacter>(nullptr,S.Blueprint);
  if(!Class){Row->SetStringField(TEXT("error"),TEXT("Blueprint class not found"));Rows.Add(MakeShared<FJsonValueObject>(Row));Passed=false;continue;}
  FActorSpawnParameters Spawn;Spawn.bDeferConstruction=true;Spawn.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
  auto* Actor=W->SpawnActor<ACharacter>(Class,FTransform::Identity,Spawn);
  Actor->AutoPossessAI=EAutoPossessAI::Disabled;Actor->AutoPossessPlayer=EAutoReceiveInput::Disabled;Actor->FinishSpawning(FTransform::Identity);
  auto* Mesh=Actor->GetMesh();
  if(!Mesh || !Mesh->GetSkeletalMeshAsset()){Row->SetStringField(TEXT("error"),TEXT("Actual character has no skeletal mesh"));Rows.Add(MakeShared<FJsonValueObject>(Row));Passed=false;Actor->Destroy();continue;}
  Row->SetStringField(TEXT("skeletal_mesh"),Mesh->GetSkeletalMeshAsset()->GetPathName());
  TArray<USkeletalMeshComponent*> Parts;Actor->GetComponents(Parts);
  if(auto* Idle=LoadObject<UAnimSequence>(nullptr,S.Idle))
  {Mesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);Mesh->SetAnimation(Idle);Mesh->SetPosition(.7f,false);}
  for(auto* Part:Parts)
  {
   Part->SetComponentTickEnabled(false);Part->SetTextureForceResidentFlag(true);Part->bEnableUpdateRateOptimizations=false;
   Part->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
   Part->TickAnimation(0,false);Part->RefreshBoneTransforms();Part->UpdateComponentToWorld();Part->UpdateBounds();
   for(int32 Slot=0;Slot<Part->GetNumMaterials();++Slot)if(auto* Mat=Part->GetMaterial(Slot))Mat->CacheShaders(EMaterialShaderPrecompileMode::Synchronous);
  }
  FAssetCompilingManager::Get().FinishAllCompilation();if(GShaderCompilingManager)GShaderCompilingManager->FinishAllCompilation();
  FName Head=NAME_None;TArray<FName> Bones;Mesh->GetBoneNames(Bones);
  for(auto Bone:Bones){const FString Name=Bone.ToString().ToLower();if(Name==TEXT("head") || Name.EndsWith(TEXT(":head"))){Head=Bone;break;}}
  const FVector HeadPoint=Head.IsNone()?Mesh->Bounds.Origin+FVector(0,0,Mesh->Bounds.BoxExtent.Z*.7):Mesh->GetSocketLocation(Head);
  const bool IsBlacksmith=FString(S.Id)==TEXT("Blacksmith");
  const FVector Center=HeadPoint+FVector(0,0,IsBlacksmith?-5:3);const float Width=IsBlacksmith?56:FString(S.Id)==TEXT("Novelist")?88:82;
  Capture->OrthoWidth=Width;
  const FVector CameraPoint=Center+FVector(160,-32,8);Camera->SetActorLocationAndRotation(CameraPoint,(Center-CameraPoint).Rotation());
  BackMesh->SetWorldLocation(Center-FVector(40,-8,2));BackMesh->SetWorldRotation((CameraPoint-Center).Rotation()+FRotator(90,0,0));
  Row->SetStringField(TEXT("head_bone"),Head.ToString());Row->SetStringField(TEXT("head_position"),HeadPoint.ToString());Row->SetNumberField(TEXT("ortho_width"),Width);
  W->SendAllEndOfFrameUpdates();FlushRenderingCommands();Capture->CaptureScene();FlushRenderingCommands();
  TArray<FColor> Pixels;RT->GameThread_GetRenderTargetResource()->ReadPixels(Pixels);
  const bool Valid=Pixels.Num()==1024*1152;bool Saved=false;
  if(Valid){TArray<FColor> Downsampled;FImageUtils::ImageResize(1024,1152,Pixels,512,576,Downsampled,true);TArray64<uint8> PNG;FImageUtils::PNGCompressImageArray(512,576,Downsampled,PNG);Saved=FFileHelper::SaveArrayToFile(PNG,*(Directory/(FString(S.Id)+TEXT(".png"))));}
  Row->SetBoolField(TEXT("saved"),Saved);Row->SetNumberField(TEXT("width"),512);Row->SetNumberField(TEXT("height"),576);Passed&=Saved;
  Rows.Add(MakeShared<FJsonValueObject>(Row));Actor->Destroy();W->SendAllEndOfFrameUpdates();FlushRenderingCommands();
 }
 W->DestroyWorld(false);auto Report=MakeShared<FJsonObject>();Report->SetBoolField(TEXT("passed"),Passed);Report->SetArrayField(TEXT("portraits"),Rows);
 FString Result;auto Writer=TJsonWriterFactory<>::Create(&Result);FJsonSerializer::Serialize(Report,Writer);return Result;
#else
 return TEXT("{\"passed\":false,\"error\":\"editor authoring only\"}");
#endif
}

FString UForestNPCPortraitCapture::CaptureUIPreview()
{
#if WITH_EDITOR
 if(GUsingNullRHI)return TEXT("{\"passed\":false,\"error\":\"real RHI required\"}");
 if(!FSlateApplication::IsInitialized())
 {
  auto& Module=FModuleManager::LoadModuleChecked<ISlateRHIRendererModule>(TEXT("SlateRHIRenderer"));
  FSlateApplication::InitializeAsStandaloneApplication(Module.CreateSlateRHIRenderer());
 }
 auto* W=UWorld::CreateWorld(EWorldType::Game,false,FName(TEXT("ForestPortraitUIPreview")));
 auto* Widget=NewObject<UForestNPCInteractionWidget>(W);
 if(!Widget->Initialize()){W->DestroyWorld(false);return TEXT("{\"passed\":false,\"error\":\"widget initialization failed\"}");}
 auto Slate=Widget->TakeWidget();Widget->ShowFinderSelection();
 // The target is sRGB; let its hardware conversion encode once, without a second Slate gamma pass.
 FWidgetRenderer Renderer(false);const FString Directory=FPaths::ProjectSavedDir()/TEXT("NPCPortraitUI");IFileManager::Get().MakeDirectory(*Directory,true);
 auto Render=[&](const TCHAR* Name,FVector2D Size)
 {
  auto* RT=FWidgetRenderer::CreateTargetFor(Size,TF_Bilinear,true);
  Renderer.DrawWidget(RT,Slate,Size,0);Renderer.DrawWidget(RT,Slate,Size,0);
  FlushRenderingCommands();TArray<FColor> Pixels;RT->GameThread_GetRenderTargetResource()->ReadPixels(Pixels);
  if(Pixels.Num()!=int32(Size.X*Size.Y))return false;
  TArray64<uint8> PNG;FImageUtils::PNGCompressImageArray(Size.X,Size.Y,Pixels,PNG);return FFileHelper::SaveArrayToFile(PNG,*(Directory/(FString(Name)+TEXT(".png"))));
 };
 bool Passed=Render(TEXT("Finder_1100"),FVector2D(1100,760));
 Passed&=Render(TEXT("Finder_620"),FVector2D(620,760));
 const FSlateBrush* N=ForestNPCPortraits::BrushFor(TEXT("forest_witch"));const FSlateBrush* B=ForestNPCPortraits::BrushFor(TEXT("natta"));const FSlateBrush* O=ForestNPCPortraits::BrushFor(TEXT("fawnia"));
 Passed&=N && B && O && N!=B && N!=O && B!=O;
 Passed&=ForestNPCPortraits::BrushFor(TEXT("novelist"))==N && ForestNPCPortraits::BrushFor(TEXT("blacksmith"))==B && ForestNPCPortraits::BrushFor(TEXT("operator"))==O;
 Widget->ShowFinderConfirmation(TEXT("Natta"),{});Passed&=Render(TEXT("Confirm_Blacksmith"),FVector2D(1100,760));
 Widget->ShowFinderConfirmation(TEXT("Fawnia"),{});Passed&=Render(TEXT("Confirm_Operator"),FVector2D(1100,760));
 Widget->ShowFinderConfirmation(TEXT("Morganna"),{});Passed&=Render(TEXT("Confirm_Novelist"),FVector2D(1100,760));
 Slate=SNullWidget::NullWidget;Widget=nullptr;W->DestroyWorld(false);
 return FString::Printf(TEXT("{\"passed\":%s,\"source\":\"actual Slate widget offscreen\",\"aliases_and_distinct_images\":%s}"),Passed?TEXT("true"):TEXT("false"),Passed?TEXT("true"):TEXT("false"));
#else
 return TEXT("{\"passed\":false,\"error\":\"editor authoring only\"}");
#endif
}

FString UForestNPCPortraitCapture::CaptureEndingUIPreview()
{
#if WITH_EDITOR
 if(GUsingNullRHI)return TEXT("{\"passed\":false}");
 if(!FSlateApplication::IsInitialized()) {
  auto& M=FModuleManager::LoadModuleChecked<ISlateRHIRendererModule>(TEXT("SlateRHIRenderer"));
  FSlateApplication::InitializeAsStandaloneApplication(M.CreateSlateRHIRenderer());
 }
 auto* W=UWorld::CreateWorld(EWorldType::Game,false,FName(TEXT("ForestEndingUIPreview")));
 auto* Owner=NewObject<UForestAlchemy>(W);auto* Widget=NewObject<UForestBrewWidget>(W);Widget->Owner=Owner;
 if(!Widget->Initialize()){W->DestroyWorld(false);return TEXT("{\"passed\":false}");}
 auto Slate=Widget->TakeWidget();TArray<FForestBrewRecord> Records;
 const TCHAR* Ids[]={TEXT("blacksmith"),TEXT("operator"),TEXT("novelist")};
 const TCHAR* Names[]={TEXT("Natta"),TEXT("Fawnia"),TEXT("Morganna")};
 const TCHAR* Facts[]={TEXT("炉壁已经烘透，铁匠可以开炉。"),TEXT("旧铁件经过校正，仍有局部需要处理。"),TEXT("旧铁件重新接成可用的东西。"),TEXT("小舟平稳赶路，信袋保持完好。"),TEXT("药粉没有完好送到，后续安排中断。"),TEXT(""),TEXT("受潮旧纸与墨迹收干，纸边完整。"),TEXT("墨迹收干，纸页可以收存。"),TEXT("纸浆均匀，木封面留下清楚的字迹。")};
 for(int P=0;P<3;++P)for(int D=1;D<=3;++D){if(P==1 && D==3)continue;
  FForestBrewRecord R;R.Day=D;R.CommissionId=P*3+D;R.Customer=Names[P];R.Result.bValid=true;
  R.WorldOutcome.Revision=1;R.WorldOutcome.Persona=Ids[P];R.WorldOutcome.Grade=P==1 && D==2?4:P==0 && D==2?2:1;
  R.WorldOutcome.bDisconnected=P==1 && D==2;R.WorldOutcome.PreviousState=0;R.WorldOutcome.NextState=R.WorldOutcome.Grade>=2?2:0;
  R.Result.Verdict=ForestOutcome::GradeName(R.WorldOutcome.Grade);R.WorldOutcome.TaskFact=Facts[P*3+D-1];Records.Add(R);
 }
 FWidgetRenderer Renderer(false);FVector2D Size(1280,800);bool Passed=true;
 const FString Dir=FPaths::ProjectSavedDir()/TEXT("EndingUI");IFileManager::Get().MakeDirectory(*Dir,true);
 for(int Page=0;Page<4;++Page){Widget->SetEndingPreview(Records,Page);
  auto* RT=FWidgetRenderer::CreateTargetFor(Size,TF_Bilinear,true);
  Renderer.DrawWidget(RT,Slate,Size,0);Renderer.DrawWidget(RT,Slate,Size,0);FlushRenderingCommands();
  TArray<FColor> Pixels;RT->GameThread_GetRenderTargetResource()->ReadPixels(Pixels);TArray64<uint8> PNG;
  FImageUtils::PNGCompressImageArray(Size.X,Size.Y,Pixels,PNG);Passed&=FFileHelper::SaveArrayToFile(PNG,*(Dir/FString::Printf(TEXT("Ending_%d.png"),Page+1)));
 }
 Slate=SNullWidget::NullWidget;W->DestroyWorld(false);
 return Passed?TEXT("{\"passed\":true,\"fixture\":true}"):TEXT("{\"passed\":false}");
#else
 return TEXT("{\"passed\":false}");
#endif
}

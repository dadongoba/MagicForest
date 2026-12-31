#include "ForestNPCPerformance.h"
#include "ForestGesture.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Animation/AnimSequence.h"
#include "Engine/SkeletalMesh.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "Engine/World.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#if WITH_EDITOR
#include "Animation/AnimData/IAnimationDataController.h"
#include "Animation/AnimData/IAnimationDataModel.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "UObject/SavePackage.h"
#include "Misc/PackageName.h"
#endif
namespace
{
 struct FSubject{const TCHAR* Name;const TCHAR* BP;const TCHAR* Idle;};
 const FSubject Subjects[]={
 {TEXT("Morganna"),TEXT("/Game/NPC/AI/BP_NPC_WanderTest.BP_NPC_WanderTest_C"),TEXT("/Game/KindWitch/Demo/Animations/ThirdPersonIdle.ThirdPersonIdle")},
 {TEXT("Natta"),TEXT("/Game/NPC/AI/BP_NPC_Natta_Wander.BP_NPC_Natta_Wander_C"),TEXT("/Game/Natta/Demo/ThirdPersonIdle.ThirdPersonIdle")},
 {TEXT("Fawnia"),TEXT("/Game/NPC/AI/BP_NPC_Fawnia_Wander.BP_NPC_Fawnia_Wander_C"),TEXT("/Game/Fawnia/Demo/Animations/MF_Idle.MF_Idle")}};
 const TArray<FString> Actions={TEXT("greet"),TEXT("explain"),TEXT("think"),TEXT("inspect"),TEXT("warm"),TEXT("firm")};
 FString Result(bool Passed,const TArray<TSharedPtr<FJsonValue>>& Rows){auto O=MakeShared<FJsonObject>();O->SetBoolField(TEXT("passed"),Passed);O->SetArrayField(TEXT("checks"),Rows);FString S;FJsonSerializer::Serialize(O,TJsonWriterFactory<>::Create(&S));return S;}
}
FString UForestNPCPerformance::BuildPerformanceAssets()
{
#if WITH_EDITOR
 bool OK=true;TArray<TSharedPtr<FJsonValue>> Rows;
 for(const auto& S:Subjects)
 {
  auto* Idle=LoadObject<UAnimSequence>(nullptr,S.Idle);if(!Idle || !Idle->GetDataModel())return Result(false,Rows);
  auto* Model=Idle->GetDataModel();TArray<FName> Bones;Model->GetBoneTrackNames(Bones);
  for(const auto& Action:Actions)
  {
   const FString Package=FString(TEXT("/Game/Characters/Dialogue/"))+S.Name+TEXT("/AS_")+Action;
   if(FindObject<UObject>(nullptr,*(Package+TEXT(".AS_")+Action)))return Result(false,Rows); // new-only authoring
   auto* P=CreatePackage(*Package);auto* A=NewObject<UAnimSequence>(P,FName(*(TEXT("AS_")+Action)),RF_Public|RF_Standalone);A->SetSkeleton(Idle->GetSkeleton());
   auto& C=A->GetController();C.InitializeModel();C.OpenBracket(FText::FromString(TEXT("Forest dialogue gesture")),false);C.SetFrameRate(FFrameRate(30,1),false);C.SetNumberOfFrames(FFrameNumber(48),false);
   const float Personality=FString(S.Name)==TEXT("Natta")?.8f:FString(S.Name)==TEXT("Fawnia")?1.1f:1.f;
   for(const FName Bone:Bones)
   {
    const auto Base=Model->GetBoneTrackTransform(Bone,FFrameNumber(0));TArray<FVector3f> T,Scale;TArray<FQuat4f> Q;
    for(int I=0;I<=48;++I)
    {
     const float Phase=float(I)/48,Envelope=FMath::Square(FMath::Sin(PI*Phase));FRotator Delta=FRotator::ZeroRotator;
     if(Bone==TEXT("head"))
     {
      if(Action==TEXT("greet"))Delta.Pitch=9*FMath::Sin(2*PI*Phase)*Envelope;
      if(Action==TEXT("think")){Delta.Yaw=-8*Envelope;Delta.Pitch=4*Envelope;}
      if(Action==TEXT("inspect"))Delta.Pitch=12*Envelope;
      if(Action==TEXT("warm"))Delta.Roll=4*Envelope;
      if(Action==TEXT("firm"))Delta.Pitch=-3*Envelope;
     }
     const bool Left=Bone==TEXT("lowerarm_l"),Right=Bone==TEXT("lowerarm_r");
     if(Left||Right){if(Action==TEXT("explain"))Delta.Yaw=(Left?18:-12)*Envelope;if(Action==TEXT("inspect")&&Left)Delta.Yaw=22*Envelope;}
     if(Bone==TEXT("clavicle_r") && Action==TEXT("explain"))Delta.Roll=4*Envelope;
     Delta*=Personality;T.Add(FVector3f(Base.GetTranslation()));Scale.Add(FVector3f(Base.GetScale3D()));Q.Add(FQuat4f((Base.GetRotation()*Delta.Quaternion()).GetNormalized()));
    }
    C.AddBoneCurve(Bone,false);OK&=C.SetBoneTrackKeys(Bone,T,Q,Scale,false);
   }
   C.NotifyPopulated();C.CloseBracket(false);FAssetRegistryModule::AssetCreated(A);A->MarkPackageDirty();
   FSavePackageArgs Args;Args.TopLevelFlags=RF_Public|RF_Standalone;Args.SaveFlags=SAVE_NoError;
   const bool Saved=UPackage::SavePackage(P,A,*FPackageName::LongPackageNameToFilename(Package,FPackageName::GetAssetPackageExtension()),Args);OK&=Saved;
   auto R=MakeShared<FJsonObject>();R->SetStringField(TEXT("asset"),Package);R->SetBoolField(TEXT("saved"),Saved);R->SetStringField(TEXT("skeleton"),A->GetSkeleton()->GetPathName());Rows.Add(MakeShared<FJsonValueObject>(R));
  }
 }
 return Result(OK,Rows);
#else
 return TEXT("{\"passed\":false}");
#endif
}
FString UForestNPCPerformance::CheckPerformance()
{
#if WITH_EDITOR
 bool OK=true;TArray<TSharedPtr<FJsonValue>> Rows;auto* W=UWorld::CreateWorld(EWorldType::Game,false);
 for(const auto& S:Subjects)
 {
  auto* Class=LoadClass<ACharacter>(nullptr,S.BP);if(!Class){OK=false;continue;}
  FActorSpawnParameters P;P.bDeferConstruction=true;P.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
  auto* Actor=W->SpawnActor<ACharacter>(Class,FTransform::Identity,P);Actor->AutoPossessAI=EAutoPossessAI::Disabled;Actor->FinishSpawning(FTransform::Identity);
  auto* M=Actor->GetMesh();const auto Position=Actor->GetActorTransform();auto* Idle=LoadObject<UAnimSequence>(nullptr,S.Idle);
  auto Check=[&](FString Name,bool Passed){OK&=Passed;auto R=MakeShared<FJsonObject>();R->SetStringField(TEXT("check"),FString(S.Name)+TEXT(": ")+Name);R->SetBoolField(TEXT("passed"),Passed);Rows.Add(MakeShared<FJsonValueObject>(R));};
  auto* Component=Ensure(Actor);M->SetAnimationMode(EAnimationMode::AnimationBlueprint);const auto Mode=M->GetAnimationMode();
  Component->BeginConversation();Check(TEXT("greeting plays on actual skeleton"),Component->Playing && Component->Playing->GetSkeleton()==M->GetSkeletalMeshAsset()->GetSkeleton());
  Component->Cue(TEXT("inspect"));Check(TEXT("presentation queues without cutting greeting"),Component->Pending==TEXT("inspect"));
  Component->EndConversation();Check(TEXT("close clears queue and restores animation mode"),!Component->Playing && Component->Pending.IsNone() && M->GetAnimationMode()==Mode);
  Component->Cue(TEXT("explain"));Check(TEXT("closed session cannot animate"),!Component->Playing);
  Component->Active=true;Component->Cue(TEXT("teleport"));Check(TEXT("unknown cue ignored"),!Component->Playing);
  for(const auto& Action:Actions)
  {
   auto* A=LoadObject<UAnimSequence>(nullptr,*(FString(TEXT("/Game/Characters/Dialogue/"))+S.Name+TEXT("/AS_")+Action+TEXT(".AS_")+Action));
   bool Valid=A && A->GetSkeleton()==M->GetSkeletalMeshAsset()->GetSkeleton() && FMath::IsNearlyEqual(A->GetPlayLength(),1.6f);
   if(Valid)
   {
    const FName MotionBone=Action==TEXT("explain")?FName(TEXT("lowerarm_l")):FName(TEXT("head"));
    const FQuat BaseRotation=Idle->GetDataModel()->GetBoneTrackTransform(MotionBone,FFrameNumber(0)).GetRotation();float MaxAngle=0;
    for(int Frame:{12,24,36})MaxAngle=FMath::Max(MaxAngle,float(BaseRotation.AngularDistance(A->GetDataModel()->GetBoneTrackTransform(MotionBone,FFrameNumber(Frame)).GetRotation())));
    Valid&=MaxAngle>.02f;
    for(FName Bone:{FName(TEXT("root")),FName(TEXT("pelvis")),FName(TEXT("foot_l")),FName(TEXT("foot_r"))})
    if(A->GetDataModel()->IsValidBoneTrackName(Bone))for(int Frame:{0,24,48})Valid&=A->GetDataModel()->GetBoneTrackTransform(Bone,FFrameNumber(Frame)).Equals(Idle->GetDataModel()->GetBoneTrackTransform(Bone,FFrameNumber(0)),.001);
    Component->Last=NAME_None;Component->NextCueAt=0;Component->Cue(FName(*Action));Valid&=Component->Playing==A;
    if(Action==TEXT("greet") || Action==TEXT("inspect") || Action==TEXT("explain"))
    {
     auto* Node=M->GetSingleNodeInstance();
     Check(Action+TEXT(" pose callback is owned by dialogue"), Node && Node->PostEvaluateAnimEvent.IsBoundToObject(Component));
     // Compare the evaluated component pose, not the authored source keys.
     if(Node)
     {
      auto SampleAt=[&](float Time)
      {
       M->SetPosition(Time,false);
       M->TickAnimation(0,false);
       M->RefreshBoneTransforms();
      };
      SampleAt(0);
      const FQuat Head=M->GetBoneQuaternion(TEXT("head"),EBoneSpaces::WorldSpace);
      const FVector Foot=M->GetBoneLocation(TEXT("foot_l"),EBoneSpaces::WorldSpace);
      const float Time=Action==TEXT("greet")?.5f:.8f;
      SampleAt(Time);
      const auto Pose=ForestGesture::Sample(Time/A->GetPlayLength(),Component->Accent,Action==TEXT("greet"),Action==TEXT("inspect"),Action==TEXT("explain"),Component->bWideBrim);
      const FQuat Aim=FQuat(Actor->GetActorRightVector(),FMath::DegreesToRadians(Pose.Bow))*Head;
      const FQuat Measured=M->GetBoneQuaternion(TEXT("head"),EBoneSpaces::WorldSpace);
      Check(Action+TEXT(" nods in actor plane"),Aim.AngularDistance(Measured)<FMath::DegreesToRadians(1.5));
      Check(Action+TEXT(" feet stay planted"),Foot.Equals(M->GetBoneLocation(TEXT("foot_l"),EBoneSpaces::WorldSpace),.15));
      SampleAt(A->GetPlayLength());
      Check(Action+TEXT(" releases head pose"),Head.AngularDistance(M->GetBoneQuaternion(TEXT("head"),EBoneSpaces::WorldSpace))<FMath::DegreesToRadians(.5));
     }
    }
    Component->TickComponent(0,LEVELTICK_All,nullptr);Component->EndsAt=-1;Component->TickComponent(0,LEVELTICK_All,nullptr);Valid&=!Component->Playing && M->GetAnimationMode()==Mode;
   }
   Check(Action+TEXT(" compatible, feet/root fixed, timer restores"),Valid);
  }
  Check(TEXT("actor transform unchanged"),Actor->GetActorTransform().Equals(Position));Component->EndConversation();Actor->Destroy();
 }
 W->DestroyWorld(false);return Result(OK,Rows);
#else
 return TEXT("{\"passed\":false}");
#endif
}
#if WITH_EDITOR
#include "Components/DirectionalLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ShaderCompiler.h"
#include "AssetCompilingManager.h"
#include "Materials/MaterialInterface.h"
#include "RHI.h"
#endif
FString UForestNPCPerformance::RenderPerformance()
{
#if WITH_EDITOR
 if(GUsingNullRHI)return TEXT("{\"passed\":false,\"error\":\"real RHI required\"}");
 auto* W=UWorld::CreateWorld(EWorldType::Game,false);const FString Dir=FPaths::ProjectSavedDir()/TEXT("NpcPerformancePreview");IFileManager::Get().MakeDirectory(*Dir,true);
 auto* Light=W->SpawnActor<AActor>();auto* L=NewObject<UDirectionalLightComponent>(Light);Light->SetRootComponent(L);L->SetIntensity(5);L->SetCastShadows(false);L->RegisterComponent();Light->SetActorRotation(FRotator(-30,160,0));
 auto* Camera=W->SpawnActor<AActor>();auto* Capture=NewObject<USceneCaptureComponent2D>(Camera);Camera->SetRootComponent(Capture);Capture->bCaptureEveryFrame=false;Capture->bCaptureOnMovement=false;Capture->ProjectionType=ECameraProjectionMode::Orthographic;Capture->OrthoWidth=160;Capture->CaptureSource=ESceneCaptureSource::SCS_FinalColorLDR;Capture->ShowFlags.SetTemporalAA(false);Capture->ShowFlags.SetMotionBlur(false);Capture->RegisterComponent();
 auto* RT=NewObject<UTextureRenderTarget2D>();RT->InitCustomFormat(512,640,PF_B8G8R8A8,false);RT->UpdateResourceImmediate(true);Capture->TextureTarget=RT;
 bool OK=true;TArray<TSharedPtr<FJsonValue>> Rows;
 for(const auto& S:Subjects)
 {
  auto* Class=LoadClass<ACharacter>(nullptr,S.BP);if(!Class){OK=false;continue;}FActorSpawnParameters P;P.bDeferConstruction=true;P.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
  auto* Actor=W->SpawnActor<ACharacter>(Class,FTransform::Identity,P);Actor->AutoPossessAI=EAutoPossessAI::Disabled;Actor->FinishSpawning(FTransform::Identity);auto* Mesh=Actor->GetMesh();TArray<USkeletalMeshComponent*> Parts;Actor->GetComponents(Parts);
  for(auto* Part:Parts){Part->SetDisablePostProcessBlueprint(true);Part->SetTextureForceResidentFlag(true);Part->SetComponentTickEnabled(false);Part->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;for(int I=0;I<Part->GetNumMaterials();++I)if(auto* M=Part->GetMaterial(I))M->CacheShaders(EMaterialShaderPrecompileMode::Synchronous);}
  FAssetCompilingManager::Get().FinishAllCompilation();if(GShaderCompilingManager)GShaderCompilingManager->FinishAllCompilation();
  const FVector Center=Actor->GetActorLocation()+FVector(0,0,45);const FVector Eye=Center+FVector(260,-55,20);Camera->SetActorLocationAndRotation(Eye,(Center-Eye).Rotation());
  auto* Performance=Ensure(Actor);
  for(const FString& Action:Actions)for(int Frame=0;Frame<5;++Frame)
  {
   auto* A=LoadObject<UAnimSequence>(nullptr,*(FString(TEXT("/Game/Characters/Dialogue/"))+S.Name+TEXT("/AS_")+Action+TEXT(".AS_")+Action));if(!A){OK=false;continue;}
   if(Frame==0)
   {
    Performance->EndConversation();Performance->Active=true;Performance->Cue(FName(*Action));
   }
   if(Performance->Playing!=A){OK=false;continue;}
   Mesh->SetPosition(float(Frame)*.4f,false);for(auto* Part:Parts){Part->TickAnimation(0,false);Part->RefreshBoneTransforms();Part->UpdateComponentToWorld();Part->UpdateBounds();}
   W->SendAllEndOfFrameUpdates();FlushRenderingCommands();Capture->CaptureScene();FlushRenderingCommands();TArray<FColor> Pixels;RT->GameThread_GetRenderTargetResource()->ReadPixels(Pixels);TArray64<uint8> PNG;FImageUtils::PNGCompressImageArray(512,640,Pixels,PNG);
   const FString File=FString::Printf(TEXT("%s_%s_%d.png"),S.Name,*Action,Frame);const bool Saved=FFileHelper::SaveArrayToFile(PNG,*(Dir/File));OK&=Saved;auto R=MakeShared<FJsonObject>();R->SetStringField(TEXT("file"),File);R->SetBoolField(TEXT("saved"),Saved);Rows.Add(MakeShared<FJsonValueObject>(R));
  }
  Performance->EndConversation();Actor->Destroy();W->SendAllEndOfFrameUpdates();FlushRenderingCommands();
 }
 W->DestroyWorld(false);return Result(OK,Rows);
#else
 return TEXT("{\"passed\":false}");
#endif
}

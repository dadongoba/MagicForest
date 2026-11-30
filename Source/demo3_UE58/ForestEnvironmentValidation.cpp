#include "ForestEnvironmentValidation.h"
#if WITH_EDITOR
#include "MaterialEditingLibrary.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionGetMaterialAttributes.h"
#include "Materials/MaterialExpressionSetMaterialAttributes.h"
#endif
#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "ForestWorldZones.h"
#include "ForestZoneEnvironment.h"
#include "ForestElementRegions.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "GameFramework/Pawn.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInstanceConstant.h"
#include "Materials/MaterialExpressionCustom.h"
#include "MaterialShared.h"
#include "ShaderCompiler.h"
#include "AssetCompilingManager.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "JsonObjectConverter.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "RenderingThread.h"
#include "RHI.h"

namespace
{
 struct FChecks
 {
  TArray<TSharedPtr<FJsonValue>> Rows;bool Passed=true;
  void Check(const FString& Name,bool OK){Passed&=OK;auto R=MakeShared<FJsonObject>();R->SetStringField(TEXT("check"),Name);R->SetBoolField(TEXT("passed"),OK);Rows.Add(MakeShared<FJsonValueObject>(R));}
  FString Report(){auto O=MakeShared<FJsonObject>();O->SetBoolField(TEXT("passed"),Passed);O->SetArrayField(TEXT("checks"),Rows);FString S;auto W=TJsonWriterFactory<>::Create(&S);FJsonSerializer::Serialize(O,W);return S;}
 };
 UTexture2D* Texture(FColor Value,int32 Size=4)
 {
  auto* T=UTexture2D::CreateTransient(Size,Size,PF_B8G8R8A8);T->SRGB=false;T->NeverStream=true;T->Filter=TF_Nearest;
  auto* P=static_cast<FColor*>(T->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE));
  for(int32 I=0;I<Size*Size;++I)P[I]=Value;
  T->GetPlatformData()->Mips[0].BulkData.Unlock();T->UpdateResource();return T;
 }
 UInstancedStaticMeshComponent* Mesh(UWorld* W,UMaterialInterface* M,const FVector& P=FVector::ZeroVector,AActor* Owner=nullptr)
 {
  if(!Owner)Owner=W->SpawnActor<AActor>();
  auto* C=NewObject<UInstancedStaticMeshComponent>(Owner);Owner->AddInstanceComponent(C);Owner->SetRootComponent(C);
  C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane")));
  C->SetMaterial(0,M);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->RegisterComponent();
  C->AddInstance(FTransform(FQuat::Identity,P,FVector(4)));return C;
 }
 const TCHAR* Grass=TEXT("/Game/DreamscapeSeries/DreamscapeTower/Materials/Foliage/MI_GrassMedium.MI_GrassMedium");
 const TCHAR* Water=TEXT("/Game/DreamscapeSeries/DreamscapeTower/Materials/Water/MI_River_Base.MI_River_Base");
}
#endif
FString UForestEnvironmentValidation::RunChecks()
{
#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
 FChecks C;
 auto* W=UWorld::CreateWorld(EWorldType::Game,false,FName(TEXT("ForestEnvironmentIsolatedTest")));
 if(!W)return TEXT("{\"passed\":false,\"error\":\"world creation failed\"}");
 auto* Original=LoadObject<UMaterialInterface>(nullptr,Grass);
 C.Check(TEXT("Actual grass material loaded"),Original!=nullptr);
 if(!Original){W->DestroyWorld(false);return C.Report();}
 float DefaultEnable=-1;Original->GetScalarParameterValue(FMaterialParameterInfo(TEXT("ForestZoneEnabled")),DefaultEnable);
 C.Check(TEXT("Patched material defaults to disabled"),DefaultEnable==0);
 auto* M=Mesh(W,Original);M->AddInstance(FTransform(FVector(2000,0,0)));FTransform Before;M->GetInstanceTransform(1,Before,true);
 auto* Protected=W->SpawnActor<AActor>();Protected->Tags.Add(TEXT("Forest.ZoneProtected"));auto* ProtectedMesh=Mesh(W,Original,FVector::ZeroVector,Protected);
 auto* Pawn=W->SpawnActor<APawn>();auto* PawnMesh=Mesh(W,Original,FVector::ZeroVector,Pawn);
 auto* E=W->SpawnActor<AForestZoneEnvironment>();auto* Mask=Texture(FColor(255,255,255,255));E->Configure(Mask,FLinearColor(-100,-100,400,0));
 auto* MID=Cast<UMaterialInstanceDynamic>(M->GetMaterial(0));
 C.Check(TEXT("Actual component bound to dynamic material"),MID!=nullptr && MID!=Original);
 C.Check(TEXT("Protected actor excluded"),ProtectedMesh->GetMaterial(0)==Original);
 C.Check(TEXT("Player/NPC pawn excluded"),PawnMesh->GetMaterial(0)==Original);
 C.Check(TEXT("Instance count and collision unchanged"),M->GetInstanceCount()==2 && M->GetCollisionEnabled()==ECollisionEnabled::NoCollision);
 FTransform After;M->GetInstanceTransform(1,After,true);C.Check(TEXT("Cross-region instance transforms unchanged"),Before.Equals(After));
 E->BindLoadedMeshes();C.Check(TEXT("Repeated bind does not stack materials"),M->GetMaterial(0)==MID);
 auto* Mask2=Texture(FColor(0,0,0,0));E->Configure(Mask2,FLinearColor(-100,-100,400,0));
 C.Check(TEXT("Field update reuses MID and switches texture"),MID && MID->K2_GetTextureParameterValue(TEXT("ForestZoneMask"))==Mask2 && M->GetMaterial(0)==MID);
 auto* Late=Mesh(W,Original,FVector(300,0,0));E->BindLoadedMeshes();C.Check(TEXT("Late-loaded mesh receives field"),Late->GetMaterial(0)!=Original);
 auto* External=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));Late->SetMaterial(0,External);
 E->Destroy();C.Check(TEXT("Destroy restores original materials"),M->GetMaterial(0)==Original);
 C.Check(TEXT("Restore preserves another system's replacement"),Late->GetMaterial(0)==External);
 // Exercise production atlas generation with synthetic region anchors, never real SaveGame.
 auto* Z=W->GetSubsystem<UForestWorldZones>();auto* R=W->GetSubsystem<UForestElementRegions>();
 C.Check(TEXT("Production world subsystems present"),Z && R);
 if(Z && R)
 {
  FString Config;FFileHelper::LoadFileToString(Config,*(FPaths::ProjectConfigDir()/TEXT("ForestZones.json")));
  C.Check(TEXT("Production preset table parses"),FJsonObjectConverter::JsonObjectStringToUStruct(Config,&Z->Layout,0,0));
  Z->Layout.Controls.Reset();Z->Layout.PolygonOverrides.Reset();Z->Layout.HomeCenter=FVector::ZeroVector;Z->Layout.HomeProtectionRadius=200;Z->Save=nullptr;
  Z->Zones.Reset();R->FireRadius=800;R->WaterRadius=800;
  FForestWorldZone Home;Home.ZoneId=TEXT("home_safe");Home.bProtected=true;Z->Zones.Add(Home);
  for(int32 Region=0;Region<2;++Region)for(int32 Part=0;Part<3;++Part)
  {
   FForestWorldZone Row;FString Root=Region?TEXT("water"):TEXT("fire");
   Row.ZoneId=FName(*(Root+(Part==0?TEXT("_entry_safe"):Part==1?TEXT("_gather_a"):TEXT("_gather_b"))));
   Row.ProductionAnchorId=Root;Row.Center=FVector(Region?3200:1200,0,0);Row.EntryDirection=FVector2D(-1,0);Row.bProtected=Part==0;Z->Zones.Add(Row);
  }
  Z->ApplyEnvironment();C.Check(TEXT("Normal state allocates no environment actor"),!IsValid(Z->Environment));
  TArray<FColor> Previous;int32 Painted[4]={};bool Boundary=true,WaterOnly=true,Monotone=true,ProtectedPixels=true;
  for(int32 Grade=1;Grade<=3;++Grade)
  {
   Z->Layout.Controls.Reset();
   for(const TCHAR* Zone:{TEXT("fire_gather_a"),TEXT("water_gather_a")})
   {FForestZoneControlRow Row;Row.ZoneId=Zone;Row.TargetDay=1;Row.bEnabled=true;Row.State.MapStateId=FName(*FString::Printf(TEXT("weakened_s%d"),Grade));Z->Layout.Controls.Add(Row);}
   Z->ApplyEnvironment();auto* Env=Z->Environment.Get();
   if(!Env || !Env->Mask){C.Check(TEXT("Field generated"),false);break;}
   auto* T=Env->Mask.Get();const int32 Size=T->GetSizeX();
   auto* Pixels=static_cast<const FColor*>(T->GetPlatformData()->Mips[0].BulkData.LockReadOnly());
   for(int32 Y=0;Y<Size;++Y)for(int32 X=0;X<Size;++X)
   {
    const int32 I=Y*Size+X;const auto V=Pixels[I];const FVector P(Env->Bounds.R+(X+.5)*Env->Bounds.B/Size,Env->Bounds.G+(Y+.5)*Env->Bounds.B/Size,0);
    const FName Id=Z->Locate(P);const bool NonZero=V.R||V.G||V.B||V.A;
    if(NonZero){++Painted[Grade];Boundary&=(Id==TEXT("fire_gather_a")||Id==TEXT("water_gather_a"));}
    if(Id==TEXT("home_safe") || Id.ToString().EndsWith(TEXT("entry_safe")))ProtectedPixels&=!NonZero;
    WaterOnly&=(!V.B && !V.A)||Id==TEXT("water_gather_a");
    if(Previous.Num()==Size*Size)Monotone&=V.R>=Previous[I].R && V.G>=Previous[I].G && V.B>=Previous[I].B && V.A>=Previous[I].A;
   }
   Previous.SetNumUninitialized(Size*Size);FMemory::Memcpy(Previous.GetData(),Pixels,Size*Size*sizeof(FColor));T->GetPlatformData()->Mips[0].BulkData.Unlock();
   auto* Existing=T;Z->ApplyEnvironment();C.Check(FString::Printf(TEXT("Grade %d unchanged state reuses texture"),Grade),Env->Mask==Existing);
  }
  C.Check(TEXT("No field leaks into adjacent/protected zones"),Boundary&&ProtectedPixels);
  C.Check(TEXT("Water channels never affect fire region"),WaterOnly);
  C.Check(TEXT("Three grades monotonically expand and intensify"),Monotone&&Painted[1]>0&&Painted[2]>Painted[1]&&Painted[3]>Painted[2]);
  Z->Layout.Controls.Reset();Z->ApplyEnvironment();C.Check(TEXT("Reset removes environment actor"),!IsValid(Z->Environment));
 }
 W->DestroyWorld(false);return C.Report();
#else
 return TEXT("{\"passed\":false,\"error\":\"development checks unavailable\"}");
#endif
}
FString UForestEnvironmentValidation::RenderChecks()
{
#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
 FChecks C;
 if(GUsingNullRHI)return TEXT("{\"passed\":false,\"error\":\"real RHI required\"}");
 const TCHAR* Masters[]={TEXT("Foliage/M_Tree_GlobalWind_Master"),TEXT("Foliage/M_Plants_Master"),TEXT("Foliage/M_Grass_Master"),TEXT("Foliage/M_FoliageBillboard_Master"),TEXT("Water/M_RiverMaster"),TEXT("Water/M_Water_Base")};
 TArray<UMaterial*> Materials;
 for(auto* Name:Masters)
 {
  auto* M=LoadObject<UMaterial>(nullptr,*(FString(TEXT("/Game/DreamscapeSeries/SharedResources/Materials/"))+Name));
  C.Check(FString(TEXT("Load actual master "))+Name,M!=nullptr);if(M)Materials.Add(M);
 }
 FAssetCompilingManager::Get().FinishAllCompilation();
 if(GShaderCompilingManager)GShaderCompilingManager->FinishAllCompilation();
 for(auto* M:Materials)
 {
  const auto* Resource=M->GetMaterialResource(GMaxRHIShaderPlatform);
  C.Check(M->GetName()+TEXT(" compiled shader map, no fallback"),Resource && Resource->GetCompileErrors().IsEmpty() && Resource->GetGameThreadShaderMap());
  if(Resource)for(const auto& Error:Resource->GetCompileErrors())C.Check(M->GetName()+TEXT(": ")+Error,false);
 }
 if(!C.Passed)return C.Report();
 auto* W=UWorld::CreateWorld(EWorldType::Game,false,FName(TEXT("ForestEnvironmentRenderTest")));
 if(!W)return TEXT("{\"passed\":false,\"error\":\"render world creation failed\"}");
 const FString Directory=FPaths::ProjectSavedDir()/TEXT("ForestEnvironmentRender");IFileManager::Get().MakeDirectory(*Directory,true);
 auto* LightActor=W->SpawnActor<AActor>();auto* Light=NewObject<UDirectionalLightComponent>(LightActor);
 LightActor->SetRootComponent(Light);Light->SetMobility(EComponentMobility::Movable);Light->SetIntensity(5.f);Light->SetCastShadows(false);Light->RegisterComponent();LightActor->SetActorRotation(FRotator(-60,15,0));
 auto* Camera=W->SpawnActor<AActor>();auto* Capture=NewObject<USceneCaptureComponent2D>(Camera);Camera->SetRootComponent(Capture);
 Capture->bCaptureEveryFrame=false;Capture->bCaptureOnMovement=false;Capture->ProjectionType=ECameraProjectionMode::Orthographic;Capture->OrthoWidth=500;
 Capture->CaptureSource=ESceneCaptureSource::SCS_FinalColorLDR;
 Capture->ShowFlags.SetTemporalAA(false);Capture->ShowFlags.SetMotionBlur(false);Capture->ShowFlags.SetFog(false);Capture->ShowFlags.SetAtmosphere(false);Capture->ShowFlags.SetScreenSpaceReflections(false);
 Capture->PostProcessSettings.bOverride_AutoExposureMethod=true;Capture->PostProcessSettings.AutoExposureMethod=EAutoExposureMethod::AEM_Manual;
 Capture->PostProcessSettings.bOverride_AutoExposureBias=true;Capture->PostProcessSettings.AutoExposureBias=0;
 Capture->RegisterComponent();Camera->SetActorLocationAndRotation(FVector(0,0,600),FRotator(-90,-90,0));
 auto* RT=NewObject<UTextureRenderTarget2D>();RT->InitCustomFormat(128,128,PF_B8G8R8A8,false);RT->UpdateResourceImmediate(true);Capture->TextureTarget=RT;
 auto* Plane=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
 auto* SubjectActor=W->SpawnActor<AActor>();auto* Subject=NewObject<UStaticMeshComponent>(SubjectActor);SubjectActor->SetRootComponent(Subject);
 Subject->SetStaticMesh(Plane);Subject->SetCollisionEnabled(ECollisionEnabled::NoCollision);Subject->RegisterComponent();Subject->SetWorldScale3D(FVector(4));
 auto* FloorActor=W->SpawnActor<AActor>();auto* Floor=NewObject<UStaticMeshComponent>(FloorActor);FloorActor->SetRootComponent(Floor);Floor->SetStaticMesh(Plane);
 Floor->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")));Floor->RegisterComponent();Floor->SetWorldLocation(FVector(0,0,-40));Floor->SetWorldScale3D(FVector(4));
 auto SaveCapture=[&](const FString& Name)
 {
  FAssetCompilingManager::Get().FinishAllCompilation();if(GShaderCompilingManager)GShaderCompilingManager->FinishAllCompilation();
  W->SendAllEndOfFrameUpdates();FlushRenderingCommands();Capture->CaptureScene();FlushRenderingCommands();
  TArray<FColor> Pixels;RT->GameThread_GetRenderTargetResource()->ReadPixels(Pixels);
  if(Pixels.Num()==128*128){TArray64<uint8> PNG;FImageUtils::PNGCompressImageArray(128,128,Pixels,PNG);FFileHelper::SaveArrayToFile(PNG,*(Directory/(Name+TEXT(".png"))));}
  return Pixels;
 };
 auto Difference=[](const TArray<FColor>& A,const TArray<FColor>& B,int32 X0,int32 X1)
 {
  double Total=0;int32 Count=0;if(A.Num()!=128*128 || B.Num()!=128*128)return -1.0;
  for(int32 Y=24;Y<104;++Y)for(int32 X=X0;X<X1;++X){const int32 I=Y*128+X;Total+=FMath::Abs(int32(A[I].R)-int32(B[I].R))+FMath::Abs(int32(A[I].G)-int32(B[I].G))+FMath::Abs(int32(A[I].B)-int32(B[I].B));++Count;}
  return Total/(Count*3);
 };
 const TCHAR* Fixtures[]={Grass,TEXT("/Game/DreamscapeSeries/DreamscapeTower/Materials/Foliage/MI_BushLeaves_01.MI_BushLeaves_01"),Water};
 for(int32 Fixture=0;Fixture<3;++Fixture)
 {
  const FString Name=Fixture==0?TEXT("grass"):Fixture==1?TEXT("leaves"):TEXT("water");
  auto* Parent=LoadObject<UMaterialInterface>(nullptr,Fixtures[Fixture]);C.Check(Name+TEXT(" actual fixture loads"),Parent!=nullptr);if(!Parent)continue;
  // Reconstruct the original graph in a transient duplicate, preserving all resolved instance settings.
  // No original/project material is modified or saved by this comparison.
  auto* Reference=DuplicateObject<UMaterial>(Parent->GetMaterial(),GetTransientPackage());
  for(EMaterialProperty Property:{MP_MaterialAttributes,MP_BaseColor,MP_Roughness,MP_Normal,MP_Opacity,MP_OpacityMask})
   if(auto* Input=Reference->GetExpressionInputForProperty(Property))
    {if(auto* Node=Cast<UMaterialExpressionCustom>(Input->Expression);Node && Node->Description==TEXT("ForestZoneEnvironment_v2") && !Node->Inputs.IsEmpty())*Input=Node->Inputs[0].Input;
     else if(auto* Set=Cast<UMaterialExpressionSetMaterialAttributes>(Input->Expression);Set && Set->Desc==TEXT("ForestZoneEnvironment_v2") && !Set->Inputs.IsEmpty())*Input=Set->Inputs[0];}
  Reference->PostEditChange();Reference->ForceRecompileForRendering(EMaterialShaderPrecompileMode::Synchronous);
  auto* ReferenceInstance=NewObject<UMaterialInstanceConstant>(GetTransientPackage());
  ReferenceInstance->SetParentEditorOnly(Reference,false);ReferenceInstance->CopyMaterialUniformParametersEditorOnly(Parent,true);ReferenceInstance->PostEditChange();
  ReferenceInstance->ForceRecompileForRendering(EMaterialShaderPrecompileMode::Synchronous);
  const auto* RefResource=ReferenceInstance->GetMaterialResource(GMaxRHIShaderPlatform);
  C.Check(Name+TEXT(" original reference shader is ready, no checkerboard fallback"),RefResource&&RefResource->GetCompileErrors().IsEmpty()&&RefResource->GetGameThreadShaderMap());
  Parent->CacheShaders(EMaterialShaderPrecompileMode::Synchronous);
  Subject->SetMaterial(0,ReferenceInstance);const auto OriginalImage=SaveCapture(Name+TEXT("_original_graph"));
  auto* MID=UMaterialInstanceDynamic::Create(Parent,Subject);Subject->SetMaterial(0,MID);
  MID->SetVectorParameterValue(TEXT("ForestZoneBounds"),FLinearColor(-200,-200,400,0));MID->SetScalarParameterValue(TEXT("ForestDensityEnabled"),0);
  MID->SetScalarParameterValue(TEXT("ForestZoneEnabled"),0);auto* Black=Texture(FColor(0,0,0,0));MID->SetTextureParameterValue(TEXT("ForestZoneMask"),Black);
  const auto Baseline=SaveCapture(Name+TEXT("_disabled"));
  C.Check(Name+TEXT(" patched default matches original graph pixels"),Difference(OriginalImage,Baseline,24,104)>=0 && Difference(OriginalImage,Baseline,24,104)<=2);
  MID->SetScalarParameterValue(TEXT("ForestZoneEnabled"),1);const auto Neutral=SaveCapture(Name+TEXT("_neutral"));
  C.Check(Name+TEXT(" enabled neutral field matches disabled pixels"),Difference(Baseline,Neutral,24,104)>=0 && Difference(Baseline,Neutral,24,104)<=1);
  double Last=0;bool Increasing=true,Local=true,Visible=true;
  for(int32 Grade=1;Grade<=3;++Grade)
  {
   auto* T=Texture(FColor(0,0,0,0),16);auto* P=static_cast<FColor*>(T->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE));
   for(int32 Y=0;Y<16;++Y)for(int32 X=0;X<8;++X)P[Y*16+X]=FColor(Grade*75,0,Grade*70,Grade*70);
   T->GetPlatformData()->Mips[0].BulkData.Unlock();T->UpdateResource();MID->SetTextureParameterValue(TEXT("ForestZoneMask"),T);
   const auto Image=SaveCapture(Name+FString::Printf(TEXT("_grade%d"),Grade));
   const double Changed=Difference(Baseline,Image,24,52),Untouched=Difference(Baseline,Image,80,104);
   C.Check(Name+FString::Printf(TEXT(" grade%d delta affected=%.3f protected=%.3f"),Grade,Changed,Untouched),Changed>=0 && Untouched>=0);
   Increasing&=Changed>=Last-.25;Last=Changed;Local&=Untouched<=1.5;Visible&=Changed>1;
  }
  C.Check(Name+TEXT(" three grades change actual rendered pixels"),Visible);
  C.Check(Name+TEXT(" three grades increase rendered difference"),Increasing);
  C.Check(Name+TEXT(" same mesh protected half stays unchanged"),Local);
  MID->SetScalarParameterValue(TEXT("ForestZoneEnabled"),0);const auto Restored=SaveCapture(Name+TEXT("_restored"));
  C.Check(Name+TEXT(" disabled field restores rendered baseline"),Difference(Baseline,Restored,24,104)>=0 && Difference(Baseline,Restored,24,104)<=1);
  if(Fixture==0)
  {
   Subject->SetVisibility(false);
   auto* Instances=NewObject<UInstancedStaticMeshComponent>(SubjectActor);SubjectActor->AddInstanceComponent(Instances);
   Instances->SetStaticMesh(Plane);Instances->SetMaterial(0,MID);Instances->InstancingRandomSeed=12345;
   Instances->SetCollisionEnabled(ECollisionEnabled::NoCollision);Instances->RegisterComponent();
   for(int32 Y=0;Y<8;++Y)for(int32 X=0;X<8;++X)Instances->AddInstance(FTransform(FQuat::Identity,FVector(-175+X*50,-175+Y*50,0),FVector(.45)));
   MID->SetScalarParameterValue(TEXT("ForestZoneEnabled"),1);MID->SetScalarParameterValue(TEXT("ForestDensityEnabled"),1);
   MID->SetTextureParameterValue(TEXT("ForestZoneMask"),Black);const auto Dense=SaveCapture(TEXT("grass_density_original"));
   double Prior=0;bool DensityIncreasing=true,DensityLocal=true;
   for(int32 Grade=1;Grade<=3;++Grade)
   {
    auto* T=Texture(FColor(0,0,0,0),16);auto* P=static_cast<FColor*>(T->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE));
    for(int32 Y=0;Y<16;++Y)for(int32 X=0;X<8;++X)P[Y*16+X]=FColor(0,Grade*60,0,0);
    T->GetPlatformData()->Mips[0].BulkData.Unlock();T->UpdateResource();MID->SetTextureParameterValue(TEXT("ForestZoneMask"),T);
    const auto Image=SaveCapture(FString::Printf(TEXT("grass_density_grade%d"),Grade));
    const double Delta=Difference(Dense,Image,24,52),Remote=Difference(Dense,Image,80,104);
    C.Check(FString::Printf(TEXT("grass density grade%d delta=%.3f protected=%.3f"),Grade,Delta,Remote),Delta>=0 && Remote>=0);
    DensityIncreasing&=Delta>=Prior-.25;Prior=Delta;DensityLocal&=Remote<=1.5;
   }
   C.Check(TEXT("Rendered grass thinning increases without changing instance count/collision"),DensityIncreasing&&Prior>1&&Instances->GetInstanceCount()==64&&Instances->GetCollisionEnabled()==ECollisionEnabled::NoCollision);
   C.Check(TEXT("Grass thinning leaves protected half unchanged"),DensityLocal);
   MID->SetTextureParameterValue(TEXT("ForestZoneMask"),Black);const auto DenseRestored=SaveCapture(TEXT("grass_density_restored"));
   C.Check(TEXT("Grass density reset restores pixels"),Difference(Dense,DenseRestored,24,104)>=0&&Difference(Dense,DenseRestored,24,104)<=1);
   Instances->DestroyComponent();Subject->SetVisibility(true);
  }
 }
 W->DestroyWorld(false);return C.Report();
#else
 return TEXT("{\"passed\":false,\"error\":\"development checks unavailable\"}");
#endif
}

TArray<UMaterialExpression*> UForestEnvironmentValidation::CreateAttributeBridge(UMaterial* Material,bool bWater)
{
#if WITH_EDITOR
 if(!Material)return {};
 auto* Root=Material->GetExpressionInputForProperty(MP_MaterialAttributes);if(!Root || !Root->Expression)return {};
 auto* Get=Cast<UMaterialExpressionGetMaterialAttributes>(UMaterialEditingLibrary::CreateMaterialExpression(Material,UMaterialExpressionGetMaterialAttributes::StaticClass(),-900,0));
 auto* Set=Cast<UMaterialExpressionSetMaterialAttributes>(UMaterialEditingLibrary::CreateMaterialExpression(Material,UMaterialExpressionSetMaterialAttributes::StaticClass(),-200,0));
 if(!Get || !Set)return {};
 Get->Desc=TEXT("ForestZoneEnvironment_v2");Set->Desc=Get->Desc;
 Get->MaterialAttributes.Connect(Root->OutputIndex,Root->Expression);
 if(Set->Inputs.IsEmpty())Set->Inputs.SetNum(1);Set->Inputs[0]=*Root;
 TArray<EMaterialProperty> Properties={MP_BaseColor,MP_Roughness};
 if(bWater){Properties.Add(MP_Normal);Properties.Add(MP_Opacity);}else Properties.Add(MP_OpacityMask);
 for(const auto Property:Properties){Get->CreateOrGetOutputAttribute(Property);Set->CreateOrGetInputAttribute(Property);}
 Root->Connect(0,Set);return {Get,Set};
#else
 return {};
#endif
}

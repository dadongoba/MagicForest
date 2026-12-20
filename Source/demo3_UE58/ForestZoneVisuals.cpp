#include "ForestZoneVisuals.h"
#include "Components/LocalFogVolumeComponent.h"
#include "Components/DecalComponent.h"
#include "Engine/Texture2D.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

bool FForestZoneVisualPreset::IsValid() const
{
 auto ValidColor=[](const FLinearColor& C){return FMath::IsFinite(C.R) && FMath::IsFinite(C.G) && FMath::IsFinite(C.B) && FMath::IsFinite(C.A) && C.R>=0 && C.G>=0 && C.B>=0;};
 auto Unit=[](float X){return FMath::IsFinite(X) && X>=0 && X<=1;};
 return Unit(PlantStrength) && Unit(FoliageWilt) && Unit(FoliageDensityLoss) && Unit(WaterTurbidity) && Unit(WaterAgitation) && GroundDamageSeverity>=0 && GroundDamageSeverity<=3 && !Id.IsNone() && ValidColor(FogColor) && ValidColor(ResourceColor) && ValidColor(GroundColor) && FMath::IsFinite(GroundOpacity) && GroundOpacity>=0 && GroundOpacity<=1 &&
  FMath::IsFinite(FogDensity) && FogDensity>=0 && FogDensity<=2 &&
  FMath::IsFinite(FogRadius) && FogRadius>=200 && FogRadius<=1500 &&
  FMath::IsFinite(ResourceScale) && ResourceScale>=.5f && ResourceScale<=1.5f &&
  FMath::IsFinite(Glow) && Glow>=0 && Glow<=2;
}
bool FForestZoneVisualPreset::Find(FName Id,const TArray<FForestZoneVisualPreset>& Rows,FForestZoneVisualPreset& Out)
{
 // Explicit normal suppresses any fallback. Unknown keys are not silently assigned a look.
 if(Id.IsNone() || Id==TEXT("normal"))return false;
 for(const auto& Row:Rows)if(Row.Id==Id && Row.IsValid()){Out=Row;return true;}
 return false;
}
void FForestZoneVisualPreset::ResolveRegionColor(FName ZoneId)
{
 if(!bUseRegionColor)return;
 const FString Zone=ZoneId.ToString();
 ResourceColor=Zone.StartsWith(TEXT("fire"))?FLinearColor(1,.32f,.06f):Zone.StartsWith(TEXT("wind"))?FLinearColor(.25f,1,.55f):FLinearColor(.15f,.55f,1);
 FogColor=ResourceColor*.55f;FogColor.A=1;
 GroundColor=ResourceColor*.45f;GroundColor.A=1;
}
AForestZoneVisuals::AForestZoneVisuals()
{
 PrimaryActorTick.bCanEverTick=true;PrimaryActorTick.TickInterval=.1f;
 auto* Root=CreateDefaultSubobject<USceneComponent>(TEXT("Root"));SetRootComponent(Root);
 Ground=CreateDefaultSubobject<UDecalComponent>(TEXT("ZoneGround"));Ground->SetupAttachment(Root);
 Ground->SetVisibility(false);Ground->SetFadeScreenSize(0.f);Ground->SortOrder=5;
 static ConstructorHelpers::FObjectFinder<UMaterialInterface> Decal(TEXT("/Game/Witch_House/Materials/Masters/M_DecalMain.M_DecalMain"));
 GroundBase=Decal.Object;
 static ConstructorHelpers::FObjectFinder<UTexture2D> Normal(TEXT("/Engine/EngineMaterials/DefaultNormal.DefaultNormal"));
 FlatNormal=Normal.Object;
 Motes=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Motes"));Motes->SetupAttachment(Root);
 Motes->SetCollisionEnabled(ECollisionEnabled::NoCollision);Motes->SetCanEverAffectNavigation(false);Motes->SetCastShadow(false);
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
 static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(TEXT("/Engine/EngineMaterials/EmissiveMeshMaterial.EmissiveMeshMaterial"));
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Flower(TEXT("/Game/DreamscapeSeries/DreamscapeTower/Meshes/Foliage/SM_Flower_01.SM_Flower_01"));
 FlowerMesh=Flower.Object;
 MoteMesh=Sphere.Object;GlowMaterial=Material.Object;
 Tags.Add(TEXT("Forest.ZoneProtected"));SetActorEnableCollision(false);
}
void AForestZoneVisuals::Configure(const TArray<FVector>& Points,const FForestZoneVisualPreset& Preset)
{
 Appearance=Preset;
 for(auto F:Fog)if(F)F->DestroyComponent();Fog.Reset();Motes->ClearInstances();Origins.Reset();
 if(MoteMesh && GlowMaterial)
 {
  Motes->SetStaticMesh(MoteMesh);GlowInstance=UMaterialInstanceDynamic::Create(GlowMaterial,this);
  GlowInstance->SetVectorParameterValue(TEXT("Color"),Preset.ResourceColor*Preset.Glow);
  Motes->SetMaterial(0,GlowInstance);
 }
 for(const FVector& Point:Points)
 {
  auto* F=NewObject<ULocalFogVolumeComponent>(this);AddInstanceComponent(F);F->SetupAttachment(GetRootComponent());
  F->SetMobility(EComponentMobility::Movable);
  F->RadialFogExtinction=Preset.FogDensity;F->HeightFogExtinction=0;F->FogPhaseG=0;
  F->FogAlbedo=Preset.FogColor;F->FogEmissive=Preset.FogColor*.04f;
  F->SetRelativeLocation(Point+FVector(0,0,90));F->SetRelativeScale3D(FVector(Preset.FogRadius/ULocalFogVolumeComponent::GetBaseVolumeSize()));
  F->RegisterComponent();Fog.Add(F);
  if(Preset.Glow>0 && GlowInstance)for(int32 I=0;I<5;++I)
  {
   const float A=I*2.399963f+Origins.Num();const FVector O=Point+FVector(FMath::Cos(A)*200,FMath::Sin(A)*200,90+I*25);
   Origins.Add(O);Motes->AddInstance(FTransform(FQuat::Identity,O,FVector(.10f)));
  }
 }
 SetActorTickEnabled(!Origins.IsEmpty());
}
void AForestZoneVisuals::AddBlooms(const TArray<FVector>& GroundPoints)
{
 if(!FlowerMesh || GroundPoints.IsEmpty())return;
 // One transient batch per affected patch. Do not modify painted foliage or navigation.
 auto* Field=NewObject<UInstancedStaticMeshComponent>(this);
 AddInstanceComponent(Field);Field->SetupAttachment(GetRootComponent());
 Field->SetStaticMesh(FlowerMesh);Field->SetMobility(EComponentMobility::Movable);
 Field->SetCollisionEnabled(ECollisionEnabled::NoCollision);Field->SetCanEverAffectNavigation(false);
 Field->SetCastShadow(false);Field->InstancingRandomSeed=2347;Field->RegisterComponent();
 const auto& Box=FlowerMesh->GetBounds();
 const double BaseScale=FMath::Clamp(26./FMath::Max(1.,double(Box.BoxExtent.Z)),.1,3.);
 int32 I=0;
 for(const auto& P:GroundPoints)
 {
  const double Scale=BaseScale*(.67+.11*(I%4));
  Field->AddInstance(FTransform(FRotator(0,137.5*I++,0),P-FVector(0,0,(Box.Origin.Z-Box.BoxExtent.Z)*Scale),FVector(Scale)),true);
 }
}
void AForestZoneVisuals::Tick(float DT)
{
 Super::Tick(DT);const float T=GetWorld()->GetTimeSeconds();
 for(int32 I=0;I<Origins.Num();++I)
 {
  const FVector Offset(45*FMath::Sin(T*.5f+I),45*FMath::Cos(T*.4f+I),40*FMath::Sin(T*.8f+I));
  const float S=.08f+.035f*(1+FMath::Sin(T*1.4f+I));
  Motes->UpdateInstanceTransform(I,FTransform(FQuat::Identity,Origins[I]+Offset,FVector(S)),false,false,true);
 }
 if(!Origins.IsEmpty())Motes->MarkRenderStateDirty();
}

bool AForestZoneVisuals::ConfigureGround(const FVector& Center,float Radius,UTexture2D* ColorMask,UTexture2D* PackedMask,UTexture2D* NormalMask,const FForestZoneVisualPreset& Preset)
{
 if(!GroundBase || !ColorMask || !PackedMask)return false;
 // Use the existing house decal master. Check the real parameter types before assigning.
 TArray<FMaterialParameterInfo> Parameters;TArray<FGuid> Guids;GroundBase->GetAllTextureParameterInfo(Parameters,Guids);
 for(FName Required:{FName(TEXT("Color")),FName(TEXT("ARMO"))})
  if(!Parameters.ContainsByPredicate([&](const auto& P){return P.Name==Required;}))
  {UE_LOG(LogTemp,Warning,TEXT("Zone ground decal missing texture parameter %s; ground layer not applied."),*Required.ToString());return false;}
 GroundColorMask=ColorMask;GroundPackedMask=PackedMask;
 GroundInstance=UMaterialInstanceDynamic::Create(GroundBase,this);
 if(!GroundInstance)return false;
 GroundInstance->SetTextureParameterValue(TEXT("Color"),ColorMask);
 GroundInstance->SetTextureParameterValue(TEXT("ARMO"),PackedMask);
 const bool HasNormal=Parameters.ContainsByPredicate([](const auto& P){return P.Name==TEXT("Normal");});
 GroundNormalMask=NormalMask;
 if(HasNormal)GroundInstance->SetTextureParameterValue(TEXT("Normal"),NormalMask?NormalMask:FlatNormal.Get());
 else if(Preset.GroundDamageSeverity>0)UE_LOG(LogTemp,Warning,TEXT("Zone ground decal has no Normal texture parameter; surface relief is unavailable."));
 GroundInstance->SetScalarParameterValue(TEXT("Opacity Strength"),Preset.GroundOpacity);
 Ground->SetDecalMaterial(GroundInstance);
 Ground->DecalSize=FVector(20000,Radius,Radius);
 Ground->SetRelativeLocation(Center);Ground->SetRelativeRotation(FRotator(-90,0,0));Ground->SetVisibility(true);
 return true;
}

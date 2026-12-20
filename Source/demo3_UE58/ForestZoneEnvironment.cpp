#include "ForestZoneEnvironment.h"
#include "ForestElementRegions.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Materials/MaterialInstanceDynamic.h"

AForestZoneEnvironment::AForestZoneEnvironment()
{
 PrimaryActorTick.bCanEverTick=false;
 Tags.Add(TEXT("Forest.ZoneProtected"));SetActorEnableCollision(false);
}
void AForestZoneEnvironment::Configure(UTexture2D* InMask,const FLinearColor& InBounds,UTexture2D* InPlants)
{
 Mask=InMask;PlantField=InPlants;Bounds=InBounds;
 for(auto& S:Slots)if(S.Applied)
 {
  S.Applied->SetScalarParameterValue(TEXT("ForestPlantEnabled"),PlantField?1.f:0.f);
  if(PlantField)S.Applied->SetTextureParameterValue(TEXT("ForestPlantField"),PlantField);
  S.Applied->SetScalarParameterValue(TEXT("ForestZoneEnabled"),1.f);
  S.Applied->SetTextureParameterValue(TEXT("ForestZoneMask"),Mask);
  S.Applied->SetVectorParameterValue(TEXT("ForestZoneBounds"),Bounds);
 }
 BindLoadedMeshes();
}
void AForestZoneEnvironment::BindLoadedMeshes()
{
 Slots.RemoveAll([](const auto& S){return !S.Mesh.IsValid();});
 for(auto It=UnsupportedMaterials.CreateIterator();It;++It)if(!It->IsValid())It.RemoveCurrent();
 for(auto It=Warned.CreateIterator();It;++It)if(!It->IsValid())It.RemoveCurrent();
 TMap<TWeakObjectPtr<UStaticMeshComponent>,TMap<int32,UMaterialInstanceDynamic*>> Bound;
 for(const auto& S:Slots)Bound.FindOrAdd(S.Mesh).Add(S.Slot,S.Applied.Get());
 for(TActorIterator<AActor> It(GetWorld());It;++It)
 {
  if(It->IsA<APawn>() || It->IsA<AForestElementResource>() || It->ActorHasTag(TEXT("Forest.ZoneProtected")))continue;
  TArray<UStaticMeshComponent*> Meshes;It->GetComponents(Meshes);
  for(auto* Mesh:Meshes)
  {
   if(!Mesh || !Mesh->GetStaticMesh())continue;
   const FString MeshName=Mesh->GetStaticMesh()->GetName();
   // The shader decides the exact world-space region, even for one HISM spanning several regions.
   for(int32 I=0;I<Mesh->GetNumMaterials();++I)
   {
    auto* Current=Mesh->GetMaterial(I);if(!Current)continue;
    const auto* ExistingSlots=Bound.Find(Mesh);
    if((ExistingSlots && ExistingSlots->FindRef(I)==Current) || UnsupportedMaterials.Contains(Current))continue;
    TArray<FMaterialParameterInfo> Params;TArray<FGuid> Guids;Current->GetAllTextureParameterInfo(Params,Guids);
    if(!Params.ContainsByPredicate([](const auto& P){return P.Name==TEXT("ForestZoneMask");}))
    {
     UnsupportedMaterials.Add(Current);
     const FString Path=Current->GetPathName();
     if((Path.Contains(TEXT("/Foliage/")) || Path.Contains(TEXT("/Water/"))) && !Warned.Contains(Mesh))
     {UE_LOG(LogTemp,Warning,TEXT("Zone environment shader not installed on %s (%s); skipped, not counted as applied."),*Mesh->GetPathName(),*Path);Warned.Add(Mesh);}
     continue;
    }
    // Another system may have replaced a slot. Do not restore stale material over its change.
    Slots.RemoveAll([&](const auto& S){return S.Mesh==Mesh && S.Slot==I;});
    // A MID cannot parent another MID. Keep the original instance for restoration.
    auto* Existing=Cast<UMaterialInstanceDynamic>(Current);
    auto* Parent=Existing?Existing->Parent.Get():Current;
    if(!Parent)continue;
    auto* Dynamic=UMaterialInstanceDynamic::Create(Parent,this);if(!Dynamic)continue;
    if(Existing)Dynamic->CopyParameterOverrides(Existing);
    Dynamic->SetScalarParameterValue(TEXT("ForestZoneEnabled"),1.f);
    Dynamic->SetTextureParameterValue(TEXT("ForestZoneMask"),Mask);
    Dynamic->SetVectorParameterValue(TEXT("ForestZoneBounds"),Bounds);
    // Keep solid trunks and collision. Only noncolliding low plants can disappear.
    const bool Tree=MeshName.Contains(TEXT("Tree")) || MeshName.Contains(TEXT("Billboard"));
    const bool Solid=Mesh->GetCollisionEnabled()!=ECollisionEnabled::NoCollision;
    Dynamic->SetScalarParameterValue(TEXT("ForestDensityEnabled"),(!Tree && !Solid)?1.f:0.f);
    if(Params.ContainsByPredicate([](const auto& P){return P.Name==TEXT("ForestPlantField");}))
    {
     Dynamic->SetScalarParameterValue(TEXT("ForestWoody"),Tree || Solid?1.f:0.f);
     Dynamic->SetScalarParameterValue(TEXT("ForestPlantEnabled"),PlantField?1.f:0.f);
     if(PlantField)Dynamic->SetTextureParameterValue(TEXT("ForestPlantField"),PlantField);
    }
    FForestEnvironmentMaterialSlot S;S.Mesh=Mesh;S.Slot=I;S.Original=Current;S.Applied=Dynamic;Slots.Add(S);
    Mesh->SetMaterial(I,Dynamic);
   }
  }
 }
}
void AForestZoneEnvironment::RestoreMaterials()
{
 for(auto& S:Slots)if(auto* M=S.Mesh.Get();M && M->GetMaterial(S.Slot)==S.Applied)M->SetMaterial(S.Slot,S.Original);
 Slots.Reset();Mask=nullptr;PlantField=nullptr;UnsupportedMaterials.Reset();Warned.Reset();
}

void AForestZoneEnvironment::EndPlay(const EEndPlayReason::Type Reason)
{RestoreMaterials();Super::EndPlay(Reason);}
void AForestZoneEnvironment::Destroyed()
{RestoreMaterials();Super::Destroyed();}

#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ForestZoneEnvironment.generated.h"
class UStaticMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UTexture2D;

USTRUCT()
struct FForestEnvironmentMaterialSlot
{
 GENERATED_BODY()
 UPROPERTY() TWeakObjectPtr<UStaticMeshComponent> Mesh;
 UPROPERTY() int32 Slot=0;
 UPROPERTY() TObjectPtr<UMaterialInterface> Original;
 UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Applied;
};

/** World-space shader field. Never removes instances or changes collision/navigation. */
UCLASS(Transient,NotBlueprintable)
class DEMO3_UE58_API AForestZoneEnvironment : public AActor
{
 GENERATED_BODY()
public:
 AForestZoneEnvironment();
 void Configure(UTexture2D* InMask,const FLinearColor& InBounds,UTexture2D* InPlants=nullptr);
 void BindLoadedMeshes();
 virtual void EndPlay(const EEndPlayReason::Type Reason) override;
 virtual void Destroyed() override;
private:
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
 friend struct ForestLiveZones;
#endif
 friend class UForestEnvironmentValidation;
 void RestoreMaterials();
 UPROPERTY() TObjectPtr<UTexture2D> Mask;
 UPROPERTY() TObjectPtr<UTexture2D> PlantField;
 UPROPERTY() TArray<FForestEnvironmentMaterialSlot> Slots;
 FLinearColor Bounds;
 TSet<TWeakObjectPtr<UStaticMeshComponent>> Warned;
 TSet<TWeakObjectPtr<UMaterialInterface>> UnsupportedMaterials;
};

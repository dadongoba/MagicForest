#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/SaveGame.h"
#include "Subsystems/WorldSubsystem.h"
#include "AlchemyGameplayTypes.h"
#include "ForestElementRegions.generated.h"

struct FForestZoneVisualPreset;
class ACharacter;
class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;

USTRUCT(BlueprintType)
struct FForestElementRegion
{
 GENERATED_BODY()
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly) EAlchemyElement Element=EAlchemyElement::Fire;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly) FVector Center=FVector::ZeroVector;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly) float Radius=4000.f;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly) FString AnchorId;
};

/** Element is fixed by region; value comes from the daily resource table. */
UCLASS()
class DEMO3_UE58_API AForestElementResource : public AActor
{
 GENERATED_BODY()
public:
 AForestElementResource();
 void SetHarvestHighlighted(bool bHighlighted);
 void ApplyZoneAvailability(bool bAvailable,bool bHideUnavailable);
 void ApplyZoneAppearance(const FForestZoneVisualPreset* Preset);
 virtual void Tick(float DeltaTime) override;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly) TObjectPtr<UStaticMeshComponent> Mesh;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly) EAlchemyElement Element=EAlchemyElement::Fire;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly) bool bWaterShell=false;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly) int32 PipValue=0;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly) int32 ValueDay=0;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly) bool bCollected=false;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly) FString ResourceId;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly) FName ZoneId;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly) bool bZoneAvailable=true;
 FString ProductionAnchorId;
 int32 ProductionOrdinal=0,ZoneOrdinal=0;
 bool bZoneReserve=false;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly) FVector RestLocation=FVector::ZeroVector;
 float FloatPhase=0;
private:
 UPROPERTY() TObjectPtr<UMaterialInterface> HighlightBase;
 UPROPERTY(Transient) TObjectPtr<UMaterialInterface> SavedOverlay;
 UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> HighlightOverlay;
 UPROPERTY() TObjectPtr<UMaterialInterface> InactiveBase;
 UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInterface>> OriginalZoneMaterials;
 UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> ZoneMaterial;
 UPROPERTY(Transient) TObjectPtr<UMaterialInterface> OriginalZoneOverlay;
 UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> ZoneOverlay;
 FVector OriginalZoneScale=FVector::OneVector;
 FRotator OriginalZoneRotation=FRotator::ZeroRotator;
 FName AppliedZoneAppearance;
 bool bAppearanceInactive=false;
 bool bHarvestHighlighted=false;
 bool bZoneHidden=false;

};

UCLASS()
class DEMO3_UE58_API UForestRegionHarvestSave : public USaveGame
{
 GENERATED_BODY()
public:
 UPROPERTY() TSet<FString> Collected;
};

/** Finds the three rune stones and grows only region-appropriate resources. */
UCLASS(Config=ForestResources,DefaultConfig)
class DEMO3_UE58_API UForestElementRegions : public UTickableWorldSubsystem
{
 GENERATED_BODY()
public:
 UForestElementRegions();
 virtual void Tick(float DeltaTime) override;
 virtual TStatId GetStatId() const override;
 virtual bool IsTickableInEditor() const override {return false;}
 virtual void Deinitialize() override;
 UPROPERTY(Config,EditAnywhere,Category="Regions",meta=(ClampMin="1000")) float FireRadius=4000.f;
 UPROPERTY(Config,EditAnywhere,Category="Regions",meta=(ClampMin="1000")) float WindRadius=4000.f;
 UPROPERTY(Config,EditAnywhere,Category="Regions",meta=(ClampMin="1000")) float WaterRadius=6000.f;
 UPROPERTY(Config,EditAnywhere,Category="Resources",meta=(ClampMin="1",ClampMax="150")) int32 MushroomsPerRegion=36;
 UPROPERTY(Config,EditAnywhere,Category="Resources",meta=(ClampMin="1",ClampMax="100")) int32 ShellsPerRegion=24;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Regions") TArray<FForestElementRegion> Regions;
 UPROPERTY(Config) int32 BagCapacityDay1=12;
 UPROPERTY(Config) int32 BagCapacityDay2=15;
 UPROPERTY(Config) int32 BagCapacityDay3=18;
 int32 BagCapacity() const {return FMath::Max(1,CurrentDay<=1?BagCapacityDay1:CurrentDay==2?BagCapacityDay2:BagCapacityDay3);}
 AForestElementResource* TalkTarget(const ACharacter* Character,bool Swimming) const;
 // Only identity and position cross into the HUD. Range and swimming are checked on interaction.
 void VisitMapResources(TFunctionRef<void(EAlchemyElement,const FVector&)> Visit) const;
 bool IsRegionalWorld() const;
 bool CanHarvestResource(const ACharacter* Character,bool bSwimming,const AForestElementResource* Resource) const;
 bool TryHarvest(ACharacter* Character,bool bSwimming);
 bool CollectResource(ACharacter* Character,bool bSwimming,AForestElementResource* Resource);
 FString GetHarvestHint(const ACharacter* Character,bool bSwimming) const;
private:
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
 friend struct ForestLiveZones;
#endif
 // Hard asset references on the CDO also make these assets visible to the cooker.
 UPROPERTY() TObjectPtr<UStaticMesh> FireMushroom;
 UPROPERTY() TObjectPtr<UStaticMesh> WindMushroom;
 UPROPERTY() TArray<TObjectPtr<UStaticMesh>> ShellMeshes;
 UPROPERTY() TObjectPtr<UForestRegionHarvestSave> HarvestSave;
 UPROPERTY() TArray<TObjectPtr<AForestElementResource>> Resources;
 TArray<TWeakObjectPtr<UStaticMeshComponent>> WaterSurfaces;
 struct FOriginalMesh {TWeakObjectPtr<UStaticMeshComponent> Mesh;bool bVisible=true;ECollisionEnabled::Type Collision=ECollisionEnabled::NoCollision;};
 TArray<FOriginalMesh> OriginalMushrooms;
 TSet<TWeakObjectPtr<UStaticMeshComponent>> SuppressedMeshes;
 int32 CurrentDay=0;
 bool bInitialized=false;
 bool bReportedMissingDependencies=false;
 float DiscoverDelay=0;
 int32 BuildRegion=0,BuildAttempt=0,BuildCount=0;
 FRandomStream PlacementRandom;
 bool Discover();
 void BeginRegrowth(int32 Day);
 void GrowCandidates(int32 Budget);
 bool FindWater(const FVector& Point,FVector& Surface) const;
 bool FindGround(const FVector& Point,FHitResult& Ground) const;
 bool IsInsideRegion(const FForestElementRegion& Region,const FVector& Point) const;
 AForestElementResource* Nearest(const ACharacter* Character,float Range) const;
 FString CollectionKey(const AForestElementResource* Resource) const;
};

#pragma once

#include "CoreMinimal.h"
#include "ForestDayClock.h"
#include "Subsystems/WorldSubsystem.h"
#include "ForestDayCycle.generated.h"

class ADirectionalLight;
class ASkyLight;
class AExponentialHeightFog;
class APostProcessVolume;

UCLASS()
class DEMO3_UE58_API UForestDayCycle : public UTickableWorldSubsystem
{
 GENERATED_BODY()
public:
 virtual void Tick(float DeltaTime) override;
 virtual bool IsTickableWhenPaused() const override { return true; }
 virtual TStatId GetStatId() const override;
 // A lighting preview does not advance gameplay.
 bool IsBrewingTime(int Day) const { return Clock.IsBrewingTime(Day); }
 bool IsDusk(int Day) const { return Clock.Day==Day && Clock.Phase()==ForestDay::EPhase::Dusk; }
 double GetDisplayedSeconds() const { return PreviewSeconds.Get(Clock.Elapsed); }
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
 bool SetPreview(const FString& Stage);
#endif

private:
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
 friend class UForestJourneyValidation;
#endif
 friend class FForestDayLightingTest;
 ForestDay::FClock Clock;
 TOptional<double> PreviewSeconds;
 bool bCapturedDaylight = false;
 double LastApplied = 0;
 TWeakObjectPtr<ADirectionalLight> Sun;
 TWeakObjectPtr<ASkyLight> Ambient;
 TWeakObjectPtr<AExponentialHeightFog> Fog;
 TWeakObjectPtr<APostProcessVolume> Grade;
 TWeakObjectPtr<UStaticMeshComponent> SkyMesh;
 UPROPERTY(Transient) TObjectPtr<UMaterialInterface> DaySky;
 UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> SkyMaterial;
 FRotator DayRotation = FRotator::ZeroRotator;
 FLinearColor SunColor, AmbientColor, FogColor, ScatteringColor;
 float SunIntensity = 0;
 float AmbientIntensity = 0;
 void CaptureDaylight();
 void ApplyLighting(double Seconds);
};

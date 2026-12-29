#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "ForestGatherAnim.generated.h"

class UAnimSequence;

// Transient, ground-only pose player. Swimming never replaces its animation instance.
UCLASS(Transient, NotBlueprintable)
class DEMO3_UE58_API UForestGatherAnim : public UAnimInstance
{
 GENERATED_BODY()
public:
 void Begin(const TArray<TObjectPtr<UAnimSequence>>& Clips,TArray<FTransform>&& LocalPose);
 void SetPhase(float NormalizedTime);
protected:
 virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
 virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy) override;
private:
 UPROPERTY(Transient) TArray<TObjectPtr<UAnimSequence>> Sources;
};

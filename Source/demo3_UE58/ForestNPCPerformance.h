#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ForestNPCPerformance.generated.h"
class UAnimationAsset;class UAnimSequence;class USkeletalMeshComponent;class UAnimInstance;
/** Presentation only: never writes tasks, facts, affinity or navigation. */
UCLASS(ClassGroup=(Forest),meta=(BlueprintSpawnableComponent))
class DEMO3_UE58_API UForestNPCPerformance : public UActorComponent
{
 GENERATED_BODY()
public:
 UForestNPCPerformance();
 static UForestNPCPerformance* Ensure(AActor* Actor);
 void BeginConversation();
 void EndConversation();
 void Cue(FName Cue);
 virtual void TickComponent(float DT,ELevelTick Tick,FActorComponentTickFunction* Function) override;
 virtual void EndPlay(const EEndPlayReason::Type Reason) override;
 UFUNCTION(BlueprintCallable,Category="Forest|Development") static FString BuildPerformanceAssets();
 UFUNCTION(BlueprintCallable,Category="Forest|Development") static FString CheckPerformance();
 UFUNCTION(BlueprintCallable,Category="Forest|Development") static FString RenderPerformance();
private:
 UPROPERTY() TMap<FName,TObjectPtr<UAnimSequence>> Clips;
 UPROPERTY() TObjectPtr<USkeletalMeshComponent> Mesh;
 UPROPERTY() TObjectPtr<UAnimInstance> PreviousInstance;
 UPROPERTY() TObjectPtr<UAnimationAsset> PreviousAsset;
 float PreviousTime=0,PreviousRate=1;bool PreviousLoop=false,PreviousPlaying=false;
 UPROPERTY() TObjectPtr<UAnimSequence> Playing;
 uint8 PreviousMode=0;
 bool Active=false;
 double EndsAt=0,NextCueAt=0,LastAt=-100;
 FName Pending,Last;
 float Accent=1.f;
 bool bWideBrim=false;
 double PendingUntil=0;
 UFUNCTION() void ApplyGesture();
 void Restore();
};

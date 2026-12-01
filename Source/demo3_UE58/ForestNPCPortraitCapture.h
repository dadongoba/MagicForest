#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ForestNPCPortraitCapture.generated.h"
/** Headless portrait authoring using the actual NPC Blueprint classes. Never starts gameplay. */
UCLASS()
class DEMO3_UE58_API UForestNPCPortraitCapture : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable,Category="Forest|Development") static FString CapturePortraits();
 UFUNCTION(BlueprintCallable,Category="Forest|Development") static FString CaptureUIPreview();
 UFUNCTION(BlueprintCallable,Category="Forest|Development") static FString CaptureEndingUIPreview();
};

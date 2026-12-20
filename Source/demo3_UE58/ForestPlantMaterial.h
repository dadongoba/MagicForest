#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ForestPlantMaterial.generated.h"

class UMaterial;

/** Editor-only upgrade of the existing v2 foliage graph. Never invoked during gameplay. */
UCLASS()
class DEMO3_UE58_API UForestPlantMaterial : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable,Category="Forest|Development") static bool Upgrade(UMaterial* Material);
};

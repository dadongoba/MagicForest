#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ForestEnvironmentValidation.generated.h"
class UMaterial;
class UMaterialExpression;
/** Isolated developer verification. No level/save writes; not part of player flow. */
UCLASS()
class DEMO3_UE58_API UForestEnvironmentValidation : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable,Category="Forest|Development") static FString RunChecks();
 UFUNCTION(BlueprintCallable,Category="Forest|Development") static TArray<UMaterialExpression*> CreateAttributeBridge(UMaterial* Material,bool bWater);
 UFUNCTION(BlueprintCallable,Category="Forest|Development") static FString RenderChecks();
};

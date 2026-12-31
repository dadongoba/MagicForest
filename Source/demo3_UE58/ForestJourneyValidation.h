#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ForestJourneyValidation.generated.h"

/** Editor commandlet only. Uses fresh, transient game worlds without loading a map. */
UCLASS()
class DEMO3_UE58_API UForestJourneyValidation : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
 static bool TickLive(UWorld* World);
#endif
 UFUNCTION(BlueprintCallable,Category="Forest|Development") static FString RunChecks();
};

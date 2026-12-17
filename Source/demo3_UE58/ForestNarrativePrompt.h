#pragma once
#include "CoreMinimal.h"
class UAlchemyGameplaySubsystem;
struct FForestBrewRecord;
namespace ForestNarrativePrompt
{
 FString Build(UAlchemyGameplaySubsystem* Gameplay,const FForestBrewRecord& Record,const FString& MemoryJson,const FString& History);
 FString EnglishInstruction();
 FString PublicResult(const FForestBrewRecord& Record,bool English);
}

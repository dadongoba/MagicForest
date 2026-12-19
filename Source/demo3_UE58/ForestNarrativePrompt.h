#pragma once
#include "CoreMinimal.h"
class UAlchemyGameplaySubsystem;
struct FForestBrewRecord;
struct FForestMagicItem;
namespace ForestNarrativePrompt
{
 FString Build(UAlchemyGameplaySubsystem* Gameplay,const FForestBrewRecord& Record,const FString& MemoryJson,const FString& History);
 FString Build(UAlchemyGameplaySubsystem* Gameplay,const FForestBrewRecord& Record,const FString& MemoryJson,const FString& History,const TArray<FForestMagicItem>& Items);
 FString EnglishInstruction();
 FString PublicResult(const FForestBrewRecord& Record,bool English);
}

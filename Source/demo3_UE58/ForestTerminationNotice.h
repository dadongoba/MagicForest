#pragma once
#include "CoreMinimal.h"
struct FForestBrewRecord;
namespace ForestTerminationNotice
{
 FString GeneratePrompt(const FForestBrewRecord& Record,bool English);
 FString ReviewPrompt(const FForestBrewRecord& Record,bool English,const FString& Candidate);
 FString Fallback(const FForestBrewRecord& Record,bool English);
 bool HasCommissioner(const FForestBrewRecord& Record,const FString& Candidate);
 bool AcceptReview(const FString& Review);
}

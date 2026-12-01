#pragma once
#include "CoreMinimal.h"
#include "ForestEndingPolicy.h"
struct FForestBrewRecord;
struct FForestEndingPerson {
 FName Persona;FString Name,Role,Heading;ForestEndingPolicy::Summary Summary;
 TArray<FString> Days;
};
struct FForestEndingReport {
 int32 LastDay=1;bool Early=false;
 TArray<FForestEndingPerson> People;
 int32 Completed=0,Deviated=0,Terminated=0;
};
namespace ForestEnding {
 FForestEndingReport Calculate(const TArray<FForestBrewRecord>& Records,int32 LastDay);
}

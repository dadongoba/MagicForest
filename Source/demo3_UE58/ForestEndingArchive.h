#pragma once
#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "GameFramework/SaveGame.h"
#include "ForestEndingArchive.generated.h"
class UForestAlchemy;
USTRUCT()
struct FForestEndingSnapshot
{
 GENERATED_BODY()
 UPROPERTY() FString RunId;
 UPROPERTY() FDateTime CompletedUtc;
 UPROPERTY() int32 FinalDay=3;
 // Four finished prose chapters only: forest, Natta, Fawnia, Morganna.
 UPROPERTY() TArray<FString> Chinese;
 UPROPERTY() TArray<FString> English;
};
UCLASS()
class DEMO3_UE58_API UForestEndingGallerySave : public USaveGame
{
 GENERATED_BODY()
public:
 UPROPERTY() TArray<FForestEndingSnapshot> Endings;
};
UCLASS()
class DEMO3_UE58_API UForestEndingArchive : public UGameInstanceSubsystem
{
 GENERATED_BODY()
public:
 virtual void Initialize(FSubsystemCollectionBase& Collection) override;
 bool Capture(UForestAlchemy* Alchemy,bool Retry=false);
 const TArray<FForestEndingSnapshot>& Entries()const;
 FString Status;
private:
 UPROPERTY() TObjectPtr<UForestEndingGallerySave> Gallery;
 FString LastAttempt;
 bool Readable=true;
};

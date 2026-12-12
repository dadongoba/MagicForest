#pragma once
#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "DialogueSessionStorage.generated.h"
class USaveGame;
/** Run state is serialized only into this GameInstance's RAM. Never reads disk slots. */
UCLASS()
class DIALOGUEMEMORYTABLE_API UDialogueSessionStorage : public UGameInstanceSubsystem
{
 GENERATED_BODY()
public:
 static UDialogueSessionStorage* For(const UObject* Context);
 static bool Exists(const UObject* Context,const FString& Slot,int32 User);
 static USaveGame* Load(const UObject* Context,const FString& Slot,int32 User);
 static bool Save(const UObject* Context,USaveGame* Data,const FString& Slot,int32 User);
 bool Store(USaveGame* Data,const FString& Slot,int32 User);
 USaveGame* Restore(const FString& Slot,int32 User) const;
 bool Contains(const FString& Slot,int32 User)const;
 void NewRun();
 void Discard();
 FString RunId();
 virtual void Deinitialize()override;
private:
 TMap<FString,TArray<uint8>> Slots;
 FString Id;
 bool Accepting=true;
};

#include "DialogueSessionStorage.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/SaveGame.h"
namespace{FString Key(const FString& Slot,int User){return FString::Printf(TEXT("%d:%s"),User,*Slot);}}
UDialogueSessionStorage* UDialogueSessionStorage::For(const UObject* Context)
{
 if(!Context)return nullptr;UGameInstance* GI=const_cast<UGameInstance*>(Cast<UGameInstance>(Context));
 if(!GI)if(const auto* S=Cast<UGameInstanceSubsystem>(Context))GI=S->GetGameInstance();
 if(!GI)if(auto* W=Context->GetWorld())GI=W->GetGameInstance();
 return GI?GI->GetSubsystem<UDialogueSessionStorage>():nullptr;
}
bool UDialogueSessionStorage::Exists(const UObject* C,const FString& S,int32 U){auto* M=For(C);return M&&M->Contains(S,U);}
USaveGame* UDialogueSessionStorage::Load(const UObject* C,const FString& S,int32 U){auto* M=For(C);return M?M->Restore(S,U):nullptr;}
bool UDialogueSessionStorage::Save(const UObject* C,USaveGame* D,const FString& S,int32 U){auto* M=For(C);return M&&M->Store(D,S,U);}
bool UDialogueSessionStorage::Store(USaveGame* Data,const FString& Slot,int32 User)
{
 if(!Accepting||!Data||Slot.IsEmpty()||User<0)return false;TArray<uint8> Bytes;if(!UGameplayStatics::SaveGameToMemory(Data,Bytes))return false;Slots.Add(Key(Slot,User),MoveTemp(Bytes));return true;
}
USaveGame* UDialogueSessionStorage::Restore(const FString& Slot,int32 User)const{const auto* Bytes=Accepting?Slots.Find(Key(Slot,User)):nullptr;return Bytes?UGameplayStatics::LoadGameFromMemory(*Bytes):nullptr;}
bool UDialogueSessionStorage::Contains(const FString& Slot,int32 User)const{return Accepting&&Slots.Contains(Key(Slot,User));}
void UDialogueSessionStorage::NewRun(){Slots.Reset();Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);Accepting=true;}
void UDialogueSessionStorage::Discard(){Accepting=false;Slots.Reset();Id.Reset();}
FString UDialogueSessionStorage::RunId(){if(Id.IsEmpty())Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);return Id;}
void UDialogueSessionStorage::Deinitialize(){Discard();Super::Deinitialize();}

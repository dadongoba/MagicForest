#include "ForestEndingArchive.h"
#include "ForestArchivePolicy.h"
#include "ForestAlchemy.h"
#include "ForestLanguage.h"
#include "DialogueSessionStorage.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/GameInstance.h"
namespace{const TCHAR* EndingGallerySlotName=TEXT("ForestCompletedEndingGallery_v1");bool Complete(const TArray<FString>& P){return P.Num()==4&&!P.ContainsByPredicate([](const auto& S){return S.TrimStartAndEnd().IsEmpty();});}}
void UForestEndingArchive::Initialize(FSubsystemCollectionBase& Collection)
{
 Super::Initialize(Collection);Collection.InitializeDependency<UDialogueSessionStorage>();
 // The only permanent game-result slot. Never import an in-progress legacy save.
 const bool bHasGallery=UGameplayStatics::DoesSaveGameExist(EndingGallerySlotName,0);
 if(bHasGallery)Gallery=Cast<UForestEndingGallerySave>(UGameplayStatics::LoadGameFromSlot(EndingGallerySlotName,0));
 if(!Gallery){if(bHasGallery){Readable=false;Status=ForestLanguage::Pick(TEXT("结局收藏无法读取，已保留原文件，未覆盖。"),TEXT("The ending gallery could not be read. Its original file has been preserved."));}Gallery=NewObject<UForestEndingGallerySave>(this);}
 Gallery->Endings.RemoveAll([](const auto& E){return E.RunId.IsEmpty()||(!Complete(E.Chinese)&&!Complete(E.English));});
}
const TArray<FForestEndingSnapshot>& UForestEndingArchive::Entries()const{return Gallery->Endings;}
bool UForestEndingArchive::Capture(UForestAlchemy* A,bool Retry)
{
 if(!A||!Gallery||!Readable)return false;const auto CN=A->CompletedEpilogues(false),EN=A->CompletedEpilogues(true);
 if(!ForestArchivePolicy::CanArchive(A->IsCampaignCompleted(),A->PendingResult()!=nullptr,Complete(CN),Complete(EN)))return false;
 const FString Id=GetGameInstance()->GetSubsystem<UDialogueSessionStorage>()->RunId();
 const FString Signature=Id+(Complete(CN)?TEXT("C"):TEXT(""))+(Complete(EN)?TEXT("E"):TEXT(""));
 auto* Existing=Gallery->Endings.FindByPredicate([&](const auto& E){return E.RunId==Id;});
 if(Existing && (!Complete(CN)||Complete(Existing->Chinese)) && (!Complete(EN)||Complete(Existing->English)))return true;
 if(!Retry&&LastAttempt==Signature)return false;LastAttempt=Signature;const auto Before=Gallery->Endings;
 if(!Existing){FForestEndingSnapshot E;E.RunId=Id;E.CompletedUtc=FDateTime::UtcNow();E.FinalDay=A->GetDay();Gallery->Endings.Add(E);Existing=&Gallery->Endings.Last();}
 // Freeze each original language; later completion may fill only a missing counterpart.
 if(Existing->Chinese.IsEmpty()&&Complete(CN))Existing->Chinese=CN;if(Existing->English.IsEmpty()&&Complete(EN))Existing->English=EN;
 if(!UGameplayStatics::SaveGameToSlot(Gallery,EndingGallerySlotName,0)){Gallery->Endings=Before;Status=ForestLanguage::Pick(TEXT("结局快照保存失败，可再次点击保存。"),TEXT("Could not save the ending snapshot. Please retry."));return false;}
 Status=ForestLanguage::Pick(TEXT("结局快照已存入主菜单的结局收藏。"),TEXT("Ending snapshot saved to the main menu's Ending gallery."));return true;
}

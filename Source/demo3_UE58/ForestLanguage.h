#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ForestLanguage.generated.h"

/** Selection is deliberately separate from the persisted preference. */
struct FForestLanguageSelection
{
 FString Pending;
 void Select(const FString& Locale){if(Locale==TEXT("zh-Hans") || Locale==TEXT("en"))Pending=Locale;}
 void Cancel(){Pending.Reset();}
};
namespace ForestLanguage
{
 FString Display(const FString& Text);
 const TCHAR* Translate(const TCHAR* Chinese);
 bool NeedsInitialChoice();
 bool IsChoosing();
 void SetChoosing(bool Choosing);
 void DismissInitialChoice();
 FString Current();
 bool IsEnglish();
 bool Confirm(const FString& Locale);
 FString Pick(const TCHAR* Chinese,const TCHAR* English);
#if WITH_EDITOR
#if WITH_DEV_AUTOMATION_TESTS
 // Process-local only. No writes to GameUserSettings.
 TUniquePtr<TGuardValue<FString>> ScopedTestLanguage(const FString& Locale);
#endif
 void WithPreviewLanguage(const FString& Locale,TFunctionRef<void()> Work);
#endif
}
UCLASS()
class DEMO3_UE58_API UForestLanguageChecks : public UBlueprintFunctionLibrary
{
 GENERATED_BODY()
public:
 /** Developer-only checks use a disposable ini, never the player's configuration. */
 UFUNCTION(BlueprintCallable,Category="Forest|Development") static FString RunChecks();
 UFUNCTION(BlueprintCallable,Category="Forest|Development") static FString CaptureLayoutChecks();
 UFUNCTION(BlueprintCallable,Category="Forest|Development") static FString CaptureNpcLayoutChecks();
#if WITH_EDITOR
 UFUNCTION(BlueprintCallable,Category="Forest|Development") static FString CaptureDialogueLayoutChecks();
#endif
 UFUNCTION(BlueprintCallable,Category="Forest|Development") static FString ExportConsequenceFixtures();
};

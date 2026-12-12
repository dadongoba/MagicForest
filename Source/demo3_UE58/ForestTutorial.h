#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Tickable.h"
#include "Blueprint/UserWidget.h"
#include "ForestTutorial.generated.h"
class UForestTutorial;
UCLASS()
class DEMO3_UE58_API UForestTutorialWidget : public UUserWidget
{
 GENERATED_BODY()
public:
 friend class UForestTutorial;
 friend class UForestTutorial;
 TWeakObjectPtr<UForestTutorial> Owner;
 FString Heading,Prose,Next,Action;
protected:
 virtual TSharedRef<SWidget> RebuildWidget() override;
 virtual void NativeTick(const FGeometry&,float) override;
 virtual FReply NativeOnPreviewKeyDown(const FGeometry&,const FKeyEvent&) override;
private:
 TSharedPtr<class SBox> Frame;
};
/** Room-only opening: draw -> open the actual fortune guide -> leave. */
UCLASS()
class DEMO3_UE58_API UForestTutorial : public UWorldSubsystem,public FTickableGameObject
{
 GENERATED_BODY()
public:
 static bool Blocking(const UObject* Context);
 void Dismiss(bool UseAction=true);
 virtual void Tick(float) override;
 virtual TStatId GetStatId() const override;
 virtual bool IsTickable() const override{return !IsTemplate() && GetWorld() && GetWorld()->IsGameWorld();}
 virtual UWorld* GetTickableGameObjectWorld() const override{return GetWorld();}
 virtual void Deinitialize() override;
 UFUNCTION(BlueprintCallable,Category="Forest|Development") static FString RunChecks();
 UFUNCTION(BlueprintCallable,Category="Forest|Development") static FString CaptureChecks();
private:
 UPROPERTY() TObjectPtr<UForestTutorialWidget> Widget;
 TSet<FName> Dismissed;
 FName Current;
 double ReadyAt=0,GuideVisibleSince=-1;
 TWeakObjectPtr<class APlayerController> Player;
 bool OldCursor=false;
 void Close();
};

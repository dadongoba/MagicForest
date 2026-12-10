#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Tickable.h"
#include "Blueprint/UserWidget.h"
#include "ForestLanguageMenu.generated.h"
class UForestLanguageMenu;
UCLASS()
class DEMO3_UE58_API UForestLanguageMenuWidget : public UUserWidget
{
 GENERATED_BODY()
public:
 TWeakObjectPtr<UForestLanguageMenu> Owner;
protected:
 virtual TSharedRef<SWidget> RebuildWidget() override;
 virtual void NativeTick(const FGeometry&,float) override;
 virtual FReply NativeOnPreviewKeyDown(const FGeometry&,const FKeyEvent&) override;
private:
 FString Pending,Error;
 TSharedPtr<class SBox> Frame;
};
UCLASS()
class DEMO3_UE58_API UForestLanguageMenu : public UWorldSubsystem,public FTickableGameObject
{
 GENERATED_BODY()
public:
 virtual void Tick(float) override;
 virtual TStatId GetStatId() const override;
 virtual bool IsTickable() const override{return !IsTemplate() && GetWorld() && GetWorld()->IsGameWorld();}
 virtual UWorld* GetTickableGameObjectWorld() const override{return GetWorld();}
 virtual void Deinitialize() override;
 void Close();
private:
 UPROPERTY() TObjectPtr<UForestLanguageMenuWidget> Widget;
 TWeakObjectPtr<class APlayerController> Player;
 bool OldCursor=false;
};

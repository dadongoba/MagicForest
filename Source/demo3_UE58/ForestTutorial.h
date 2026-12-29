#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Tickable.h"
#include "Blueprint/UserWidget.h"
#include "ForestOpeningPolicy.h"
#include "ForestTutorial.generated.h"
class UForestTutorial;
UCLASS()
class DEMO3_UE58_API UForestTutorialWidget : public UUserWidget
{
 GENERATED_BODY()
public:
 friend class UForestTutorial;
 FString Heading,Prose,Next;
 int32 Drawn=0,Goal=3;
protected:
 virtual TSharedRef<SWidget> RebuildWidget() override;
 virtual void NativeTick(const FGeometry&,float) override;
private:
 void UpdateNote();
 TSharedPtr<class SBox> Caption;
 TSharedPtr<class STextBlock> TitleText,NextText;
 TSharedPtr<class SRichTextBlock> BodyText;
 TSharedPtr<class SBox> Frame;
 TSharedPtr<class SBox> Beacon;
};
/** Room opening: draw; after guide, remind remaining draws; leave after quota. */
UCLASS()
class DEMO3_UE58_API UForestTutorial : public UWorldSubsystem,public FTickableGameObject
{
 GENERATED_BODY()
public:
 static bool Blocking(const UObject* Context);
 bool CabinEntrance(const FVector& Inside,FVector& Threshold,FVector& Outside) const;
 bool HasFieldNote() const { return Widget && !Current.IsNone(); }
 ForestOpening::EShortcuts OpeningKeys() const {return Presentation.Keys;}
 virtual void Tick(float) override;
 virtual TStatId GetStatId() const override;
 virtual bool IsTickable() const override{return !IsTemplate() && GetWorld() && GetWorld()->IsGameWorld();}
 virtual bool IsTickableWhenPaused() const override{return true;}
 virtual UWorld* GetTickableGameObjectWorld() const override{return GetWorld();}
 virtual void Deinitialize() override;
 UFUNCTION(BlueprintCallable,Category="Forest|Development") static FString RunChecks();
 UFUNCTION(BlueprintCallable,Category="Forest|Development") static FString CaptureChecks();
private:
 void UpdateCabinDoor(const class UForestAlchemy& Alchemy);
 void RestoreCabinDoor();
 TWeakObjectPtr<AActor> CabinDoor;
 FRotator CabinDoorOpenRotation = FRotator::ZeroRotator;
 EComponentMobility::Type CabinDoorOriginalMobility = EComponentMobility::Static;
 double NextCabinDoorSearch = 0;

 UPROPERTY() TObjectPtr<UForestTutorialWidget> Widget;
 ForestOpening::FPresentation Presentation;
 FName Current;
 bool bEnglishNote=false;
 void Close();
};

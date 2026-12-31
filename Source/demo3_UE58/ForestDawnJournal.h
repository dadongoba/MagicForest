#pragma once
#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "ForestAlchemy.h"

class SOverlay;
class SForestDawnJournal final : public SCompoundWidget
{
public:
 SLATE_BEGIN_ARGS(SForestDawnJournal){}
 SLATE_END_ARGS()
 void Construct(const FArguments&);
 static FString TaskLabel(int32 Id);
 void UpdateReceipt(UForestAlchemy& Source,const FForestBrewRecord& Receipt);
 bool HandleKey(const FKeyEvent& Key);
 virtual void Tick(const FGeometry& Geometry,double Time,float Delta) override;
private:
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
 friend class UForestJourneyValidation;
#endif
 TWeakObjectPtr<UForestAlchemy> Owner;
 TArray<FForestBrewRecord> Records;
 FString ReceiptKey,PageSource,Error;
 TArray<FString> Pages;
 int32 Index=0,StoryIndex=0,Guide=INDEX_NONE;
 bool bSingle=false,bRight=false,bMap=false,bFinal=false,bChooseLanguage=false,bEnglish=false;
 float TextScale=1.f;
 FSlateBrush MapBrush;
 void Rebuild();
 void Move(int32 Step);
 void SetStory(const FString& Source);
 void Summary(SOverlay& Panel,const FForestBrewRecord& Entry);
 void Story(SOverlay& Panel,const FForestBrewRecord& Entry);
 void Region(SOverlay& Panel,const FForestBrewRecord& Entry);
 void Navigation(SOverlay& Canvas,float Width);
};

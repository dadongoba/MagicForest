#pragma once
#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"
#include "AlchemyGameplayTypes.h"

/** Display-only: accepts actual sequence traces, never a commission or score. */
class SForestBrewGraph : public SLeafWidget
{
public:
 SLATE_BEGIN_ARGS(SForestBrewGraph){} SLATE_END_ARGS()
 void Construct(const FArguments&){SetCanTick(true);}
 void SetTrace(const TArray<FAlchemyBrewStep>& In,const FAlchemyVector& Final,int32 Selected);
 virtual void Tick(const FGeometry&,double Now,float)override{if(Now-Started<.9)Invalidate(EInvalidateWidgetReason::Paint);}
 virtual FVector2D ComputeDesiredSize(float)const override{return FVector2D(380,290);}
 virtual int32 OnPaint(const FPaintArgs&,const FGeometry&,const FSlateRect&,FSlateWindowElementList&,int32,const FWidgetStyle&,bool)const override;
private:
 FVector Displayed(double Now)const;
 TArray<FAlchemyBrewStep> Steps;
 FVector From=FVector::ZeroVector,To=FVector::ZeroVector;
 double Started=0;
 int32 Selection=INDEX_NONE;
};

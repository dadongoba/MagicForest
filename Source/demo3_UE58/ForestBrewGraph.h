#pragma once
#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"
#include "AlchemyGameplayTypes.h"

// All brushes are owned by the long-lived Slate art caches.
struct FForestBrewVisual
{
 const FSlateBrush* Brush=nullptr;
 bool Card=false;
 FLinearColor Color=FLinearColor::White;
};
class SForestBrewGraph : public SLeafWidget
{
public:
 SLATE_BEGIN_ARGS(SForestBrewGraph){} SLATE_END_ARGS()
 void Construct(const FArguments&){SetCanTick(true);SetVisibility(EVisibility::HitTestInvisible);}
 void SetTrace(const TArray<FAlchemyBrewStep>& In,const FAlchemyVector& Final,int32 Selected);
 void Play(TArray<FForestBrewVisual> In,bool Replay,FVector2D Source=FVector2D::ZeroVector);
 virtual void Tick(const FGeometry&,double,float)override;
 virtual FVector2D ComputeDesiredSize(float)const override{return FVector2D(1440,810);}
 virtual int32 OnPaint(const FPaintArgs&,const FGeometry&,const FSlateRect&,FSlateWindowElementList&,int32,const FWidgetStyle&,bool)const override;
private:
 TArray<FAlchemyBrewStep> Steps;
 TArray<FForestBrewVisual> Visuals;
 FVector FinalPoint=FVector::ZeroVector;
 FVector2D Origin=FVector2D::ZeroVector;
 double Started=0;
 bool bReplaying=false;
 int32 Selection=INDEX_NONE;
};

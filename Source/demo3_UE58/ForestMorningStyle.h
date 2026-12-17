#pragma once
#include "ForestWorkbenchStyle.h"
#include "Rendering/DrawElements.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBox.h"

namespace ForestMorning
{
 inline const FLinearColor Gold=ForestWorkbenchStyle::Color(TEXT("F2D096"));
 inline const FLinearColor Cream=ForestWorkbenchStyle::Color(TEXT("FFF3DB"));
 enum class EArt { Dawn, Orbit, Veil, Horizon, Pointer };

 // Draw the ornament in local coordinates so that it follows the actual card or bottle.
 class SMark final : public SLeafWidget
 {
 public:
  SLATE_BEGIN_ARGS(SMark){} SLATE_ARGUMENT(EArt,Art) SLATE_END_ARGS()
  void Construct(const FArguments& Args){Art=Args._Art;SetCanTick(false);SetVisibility(EVisibility::HitTestInvisible);}
  FVector2D ComputeDesiredSize(float) const override {return FVector2D::ZeroVector;}
  int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,
                int32 Layer,const FWidgetStyle& Style,bool) const override
  {
   using V=FVector2f;
   const V Size(G.GetLocalSize());
   const FLinearColor Tint=Style.GetColorAndOpacityTint();
   if(Art==EArt::Veil || Art==EArt::Horizon)
   {
    const bool Reveal=Art==EArt::Veil;
    const FLinearColor Night=ForestWorkbenchStyle::Color(TEXT("06151A"));
    TArray<FSlateGradientStop> Stops;
    auto Stop=[&](float X,float A){Stops.Emplace(V(X*Size.X,0),Night.CopyWithNewOpacity(A)*Tint);};
    if(Reveal){Stop(0,.38f);Stop(.46f,.76f);Stop(.72f,.95f);Stop(1,.98f);}
    else{Stop(0,.72f);Stop(.29f,.55f);Stop(.56f,0);Stop(1,0);}
    FSlateDrawElement::MakeGradient(Out,Layer,G.ToPaintGeometry(),MoveTemp(Stops),Orient_Vertical);
    return Layer;
   }
   auto Line=[&](TArray<V> Points,float Alpha=1.f,float Weight=1.f)
   {
    FSlateDrawElement::MakeLines(Out,Layer,G.ToPaintGeometry(),Points,ESlateDrawEffect::None,
     Gold.CopyWithNewOpacity(Alpha)*Tint,true,Weight);
   };
   auto Ray=[](float A){return V(FMath::Cos(A),FMath::Sin(A));};
   auto Arc=[&](V P,float R,float Start,float End)
   {
    TArray<V> Points;
    for(int32 I=0;I<=100;++I)Points.Add(P+Ray(FMath::Lerp(Start,End,I*.01f))*R);
    Line(MoveTemp(Points),Art==EArt::Dawn?1.f:.5f);
   };
   auto Star=[&](V P,float R)
   {
    Line({P+V(0,-R),P+V(.2f,-.2f)*R,P+V(.7f*R,0),P+V(.2f,.2f)*R,P+V(0,R),
          P+V(-.2f,.2f)*R,P+V(-.7f*R,0),P-V(.2f,.2f)*R,P-V(0,R)},1,1.7f);
   };
   const V Center=Size*.5f;
   if(Art==EArt::Dawn)
   {
    const V P(23,21);
    Arc(P,10,PI,2*PI);
    for(int I=0;I<=12;++I){const V D=Ray(PI+PI*I/12);Line({P+D*13.f,P+D*(I%3?16.f:20.f)});}
    Line({V(0,21),V(46,21)});Line({V(9,24),V(37,24)});Line({V(16,27),V(30,27)});
   }
   else if(Art==EArt::Pointer)
   {
    Line({V(16,1),V(30,21),V(16,41),V(2,21),V(16,1)},1,1.6f);
    Star(Center,10);
   }
   else
   {
    const float Radius=FMath::Min(Center.X,Center.Y)*.92f;
    Arc(Center,Radius,0,2*PI);Arc(Center,Radius*.78f,0,2*PI);
    TArray<V> Diamond;
    for(int I=0;I<36;++I)
    {
     const V D=Ray(I*PI/18),P=Center+D*Radius;
     if(I%9==0){Star(P,10);Diamond.Add(P);}
     else Line({P-D*2.f,P+D*(I%3?2.f:5.f)},.7f);
    }
    Diamond.Add(Center+V(Radius,0));Line(MoveTemp(Diamond),.38f);
   }
   return Layer;
  }
 private:
  EArt Art=EArt::Dawn;
 };
 inline TSharedRef<STextBlock> Label(const FString& Text,int32 Pixels,FLinearColor Color=Cream)
 {
  return SNew(STextBlock).Text(FText::FromString(Text)).ColorAndOpacity(Color)
   .Font(ForestWorkbenchStyle::Font(Pixels)).ShadowColorAndOpacity(FLinearColor(0,0,0,.66f))
   .ShadowOffset(FVector2D(0,1)).AutoWrapText(true);
 }
 inline TSharedRef<SWidget> Sunrise(const FString& Caption)
 {
  return SNew(SHorizontalBox)
   +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,12,0)
   [SNew(SBox).WidthOverride(46).HeightOverride(28)[SNew(SMark).Art(EArt::Dawn)]]
   +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[Label(Caption,17,Gold)];
 }
}

#pragma once

#include "ForestBrewDecor.h"

namespace ForestBrewDecor
{
 // Three immutable drawings, shared by every workbench visit. Only placement
 // and the parent tint depend on the screen geometry at paint time.
 struct FVialDrawing
 {
  using V=FVector2f;
  struct FPoint {V Position; FLinearColor Ink;};
  struct FStroke {TArray<V> Path; FLinearColor Ink; float Width;};
  TArray<FPoint> Points;
  TArray<SlateIndex> Indices;
  TArray<FStroke> Strokes;

  static TArray<V> Arc(V Center,V Radius,float From,float To,int32 Steps)
  {
   TArray<V> Path;
   Path.Reserve(Steps+1);
   for(int32 I=0;I<=Steps;++I)
   {
    const float Angle=FMath::DegreesToRadians(FMath::Lerp(From,To,float(I)/Steps));
    Path.Add(Center+V(Radius.X*FMath::Cos(Angle),Radius.Y*FMath::Sin(Angle)));
   }
   return Path;
  }
  void Fan(V Center,const TArray<V>& Path,FLinearColor Core,FLinearColor Edge)
  {
   const SlateIndex Start=static_cast<SlateIndex>(Points.Num());
   Points.Add(FPoint{Center,Core});
   for(const V& P:Path)Points.Add(FPoint{P,Edge});
   for(int32 I=0;I<Path.Num();++I)
   {
    Indices.Add(Start);
    Indices.Add(Start+1+I);
    Indices.Add(Start+1+(I+1)%Path.Num());
   }
  }
  void Oval(V Center,V Radius,FLinearColor Core,FLinearColor Edge,int32 Steps=20)
  {
   Fan(Center,Arc(Center,Radius,0.f,360.f*(Steps-1)/Steps,Steps-1),Core,Edge);
  }
  explicit FVialDrawing(bool Filled,bool Latest)
  {
   using ForestWorkbenchStyle::Color;
   const V Center(29,47);
   const FLinearColor Clear(0,0,0,0);
   const FLinearColor Gold=Color(Filled?TEXT("F7D493"):TEXT("C9BEAA88"));
   auto Stroke=[this](TArray<V> Path,FLinearColor Ink,float Width=1.f)
   {
    Strokes.Add(FStroke{MoveTemp(Path),Ink,Width});
   };
   auto Star=[&](V P,float R)
   {
    const float K=R*.17f;
    Fan(P,{P+V(0,-R),P+V(K,-K),P+V(.78f*R,0),P+V(K,K),
           P+V(0,R),P+V(-K,K),P+V(-.78f*R,0),P+V(-K,-K)},
        FLinearColor::White,Color(TEXT("FFE2A0")));
   };
   const auto Body=Arc(Center,V(20,20),-71.f,251.f,36);
   const TArray<V> Collar{{20,13},{38,13},{39,15},{38,18},{20,18},{19,15},{20,13}};
   if(Filled)
   {
    Oval(Center,V(29,29),Color(Latest?TEXT("B578FFB5"):TEXT("AD70FF73")),Clear,32);
    Fan(V(29,10),{{22,7},{36,7},{35,14},{23,14}},Color(TEXT("DAAA69")),Color(TEXT("874127")));
    Oval(V(29,7),V(7,1.9f),Color(TEXT("FFEEC1")),Color(TEXT("C78747")));
    Stroke({{23,13},{22,7},{36,7},{35,13}},Gold,.9f);
    Fan(V(29,21),{{22.5f,16},{35.5f,16},{35.5f,29},{22.5f,29}},Color(TEXT("405365")),Color(TEXT("25293E")));
    Fan(Center,Body,Color(TEXT("8260A7")),Color(TEXT("272943")));
    Fan(V(29,15),Collar,Color(TEXT("D6B3A3")),Color(TEXT("54434B")));
    // The open arc closes along the chord of the liquid surface.
    Fan(V(27,48),Arc(Center,V(17.5f,17.5f),-18.f,198.f,28),
        Color(TEXT("D3A4FF")),Color(TEXT("612ABD")));
    Oval(V(29,41.6f),V(16.65f,3.1f),Color(TEXT("F6D8FF")),Color(TEXT("B771FE")),28);
    Stroke(Arc(V(29,41.6f),V(16.6f,3),4.f,176.f,16),Color(TEXT("FFE4FFBD")),.9f);
    Stroke(Arc(Center,V(16,16),39.f,120.f,14),Color(TEXT("DC9BFFA5")),1.3f);
    Stroke({{21,23},{37,23}},Color(TEXT("B9854A")),3.f);
    Stroke({{21,22},{37,22}},Gold,1.1f);
    Fan(V(29,25),{{29,21},{32,25},{29,29},{26,25}},Color(TEXT("FFF1D8")),Gold);
    Star(V(32,50),5.5f);
    Star(V(24,55),2.4f);
    Oval(V(23,47),V(1.4f,1.4f),FLinearColor::White,Color(TEXT("F3DAFF91")),8);
    if(Latest)
    {
     Oval(V(46,26),V(11,13),Color(TEXT("FCDC8FA8")),Clear);
     Star(V(46,26),8.8f);
     Star(V(51,16),3.1f);
     Star(V(8,55),4.f);
    }
   }
   else
   {
    Fan(Center,Body,Color(TEXT("708CAE0C")),Color(TEXT("B0DDF023")));
    Stroke(Arc(Center,V(17,17),40.f,141.f,16),Color(TEXT("A9CBE64D")));
   }
   TArray<V> Outline{{35.5f,18}};
   Outline.Append(Body);
   Outline.Add(V(22.5f,18));
   Stroke(MoveTemp(Outline),Gold,Filled?1.4f:1.f);
   Stroke(Collar,Gold);
   const FLinearColor Shine=Color(Filled?TEXT("FFF6E9EF"):TEXT("D5EDFFA0"));
   Stroke({{22,15},{27,15}},Shine,1.3f);
   Stroke({{25,19},{25,24}},Shine,1.2f);
   Stroke(Arc(Center,V(17,17),201.f,238.f,9),Shine,2.2f);
   Stroke(Arc(Center,V(17,17),184.f,193.f,3),Shine,1.5f);
   Stroke(Arc(Center,V(18.2f,18.2f),-28.f,14.f,10),Shine.CopyWithNewOpacity(Filled?.57f:.24f));
  }
 };

 class SDeliveryVial final : public SLeafWidget
 {
 public:
  SLATE_BEGIN_ARGS(SDeliveryVial){} SLATE_ARGUMENT(bool,Filled) SLATE_ARGUMENT(bool,Latest) SLATE_END_ARGS()
  void Construct(const FArguments& Args)
  {
   static const FVialDrawing Glass(false,false),Sealed(true,false),NewlySealed(true,true);
   Drawing=!Args._Filled?&Glass:Args._Latest?&NewlySealed:&Sealed;
   SetCanTick(false);
   SetVisibility(EVisibility::HitTestInvisible);
  }
  FVector2D ComputeDesiredSize(float) const override {return FVector2D(58,76);}
  int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,
                int32 Layer,const FWidgetStyle& Style,bool) const override
  {
   const FVector2f Size(G.GetLocalSize());
   const float Scale=FMath::Min(Size.X/58.f,Size.Y/76.f);
   if(Scale<=0.f)return Layer;
   const FVector2f Offset=(Size-FVector2f(58,76)*Scale)*.5f;
   const FLinearColor Tint=Style.GetColorAndOpacityTint();
   TArray<FSlateVertex> Vertices;
   Vertices.Reserve(Drawing->Points.Num());
   for(const auto& P:Drawing->Points)
    Vertices.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(G.GetAccumulatedRenderTransform(),
      Offset+P.Position*Scale,FVector2f(.5f,.5f),(P.Ink*Tint).ToFColor(true)));
   const auto Handle=FSlateApplication::Get().GetRenderer()->GetResourceHandle(*FCoreStyle::Get().GetBrush("WhiteBrush"));
   FSlateDrawElement::MakeCustomVerts(Out,Layer,Handle,Vertices,Drawing->Indices,nullptr,0,0);
   for(const auto& S:Drawing->Strokes)
   {
    auto Path=S.Path;
    for(auto& P:Path)P=Offset+P*Scale;
    FSlateDrawElement::MakeLines(Out,Layer+1,G.ToPaintGeometry(),MoveTemp(Path),ESlateDrawEffect::None,
     S.Ink*Tint,true,S.Width*Scale);
   }
   return Layer+1;
  }
 private:
  const FVialDrawing* Drawing=nullptr;
 };

 inline TSharedRef<SWidget> Vial(bool Filled,bool Latest)
 {
  return SNew(SDeliveryVial).Filled(Filled).Latest(Latest);
 }
}

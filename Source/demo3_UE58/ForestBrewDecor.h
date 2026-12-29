#pragma once

#include "ForestWorkbenchStyle.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SLeafWidget.h"

namespace ForestBrewDecor
{
 enum class EShape { Focus, Intro, CalloutLeft, CalloutDown, Callout, GoldButton };

 // The content sets the size. All ornament, including the pointer, stays inside
 // that rectangle so it can be clipped and scaled together with the workbench.
 class SBrewOrnament final : public SLeafWidget
 {
 public:
  SLATE_BEGIN_ARGS(SBrewOrnament){} SLATE_ARGUMENT(EShape,Kind) SLATE_END_ARGS()
  void Construct(const FArguments& Args)
  {
   Kind=Args._Kind;
   SetCanTick(false);
   SetVisibility(EVisibility::HitTestInvisible);
  }
  FVector2D ComputeDesiredSize(float) const override {return FVector2D::ZeroVector;}
  int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,
                int32 Layer,const FWidgetStyle& Style,bool) const override
  {
   using V=FVector2f;
   using ForestWorkbenchStyle::Color;
   const V Size(G.GetLocalSize());
   if(Size.X<4.f || Size.Y<4.f)return Layer;
   const float Short=FMath::Min(Size.X,Size.Y);
   const FLinearColor Tint=Style.GetColorAndOpacityTint();
   const FLinearColor Gold=Color(TEXT("E6C17E"));
   const bool Focused=Kind==EShape::Focus,Intro=Kind==EShape::Intro;
   const bool Left=Kind==EShape::CalloutLeft,Down=Kind==EShape::CalloutDown;
   const float Tip=FMath::Min(13.f,Short*.18f);
   const float L=Left?Tip+.8f:.8f,T=.8f,R=Size.X-.8f,B=Size.Y-.8f-(Down?Tip:0.f);
   const float SideY=FMath::Min(46.f,Size.Y*.4f),BottomX=Size.X*.26f;
   auto Line=[&](TArray<V> Path,FLinearColor Ink,float Width=1.f)
   {
    FSlateDrawElement::MakeLines(Out,Layer+1,G.ToPaintGeometry(),MoveTemp(Path),
     ESlateDrawEffect::None,Ink*Tint,true,Width);
   };
   if(!Focused)
   {
    // One gradient mesh for the panel and its pointer. The pointer has its
    // own triangle since a fan across the entire outline would fill the notch.
    const bool Button=Kind==EShape::GoldButton;
    const FLinearColor Light=Color(Button?TEXT("FFE4A6"):Intro?TEXT("263334"):TEXT("202C30"));
    const FLinearColor Dark=Color(Button?TEXT("E1AB6C"):TEXT("121A21"));
    TArray<FSlateVertex> Vertices;
    TArray<SlateIndex> Triangles;
    Vertices.Reserve(8);Triangles.Reserve(18);
    auto Point=[&](V P)
    {
     const float U=FMath::Clamp(P.X/Size.X*.69f+P.Y/Size.Y*.31f,0.f,1.f);
     const FColor C=(FMath::Lerp(Light,Dark,U)*Tint).ToFColor(true);
     Vertices.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(
      G.GetAccumulatedRenderTransform(),P,V(.5f,.5f),C));
    };
    if(Button)
    {
     const float Cut=FMath::Min(11.f,Short*.18f);
     Point(V(Cut,0));Point(V(Size.X-Cut,0));Point(V(Size.X,Cut));Point(V(Size.X,Size.Y-Cut));
     Point(V(Size.X-Cut,Size.Y));Point(V(Cut,Size.Y));Point(V(0,Size.Y-Cut));Point(V(0,Cut));
     for(SlateIndex I=1;I<7;++I){Triangles.Add(0);Triangles.Add(I);Triangles.Add(I+1);}
    }
    else
    {
     Point(V(L,T));Point(V(R,T));Point(V(R,B));Point(V(L,B));
     Triangles.Append({0,1,2,0,2,3});
     if(Left){Point(V(L,SideY+Tip));Point(V(.8f,SideY));Point(V(L,SideY-Tip));}
     if(Down){Point(V(BottomX+Tip,B));Point(V(BottomX,B+Tip));Point(V(BottomX-Tip,B));}
     if(Left||Down)Triangles.Append({4,5,6});
    }
    const auto Handle=FSlateApplication::Get().GetRenderer()->GetResourceHandle(*FCoreStyle::Get().GetBrush("WhiteBrush"));
    FSlateDrawElement::MakeCustomVerts(Out,Layer,Handle,Vertices,Triangles,nullptr,0,0);
    if(Button)return Layer;
   }
   TArray<V> Rim{{L,T},{R,T},{R,B}};
   if(Down){Rim.Add(V(BottomX+Tip,B));Rim.Add(V(BottomX,B+Tip));Rim.Add(V(BottomX-Tip,B));}
   Rim.Add(V(L,B));
   if(Left){Rim.Add(V(L,SideY+Tip));Rim.Add(V(.8f,SideY));Rim.Add(V(L,SideY-Tip));}
   Rim.Add(V(L,T));
   Line(MoveTemp(Rim),Gold.CopyWithNewOpacity(Focused?.98f:.88f));
   if(!Focused && Short>18.f)
   {
    const float D=5.f;
    Line({{L+D,T+D},{R-D,T+D},{R-D,B-D},{L+D,B-D},{L+D,T+D}},Gold.CopyWithNewOpacity(.32f));
   }
   if(Focused||Intro)
   {
    const float Scale=FMath::Min(1.f,Short/(Intro?118.f:38.f));
    for(int32 I=0;I<4;++I)
    {
     const V Origin(I&1?R:L,I&2?B:T);
     auto P=[&](float X,float Y){return Origin+V(I&1?-X:X,I&2?-Y:Y)*Scale;};
     if(Focused)
     {
      Line({P(16,3),P(3,3),P(3,16)},Gold.CopyWithNewOpacity(.14f),7.f);
      Line({P(16,1),P(1,1),P(1,16)},Color(TEXT("FFE79D")),2.8f);
     }
     else
     {
      const FLinearColor Brass=Gold.CopyWithNewOpacity(.78f);
      Line({P(52,15),P(15,15),P(15,52)},Brass);
      Line({P(15,32),P(32,15)},Brass);
      Line({P(22,36),P(23,28),P(28,23),P(36,22)},Brass);
      Line({P(29,29),P(34,34)},Brass);
      Line({P(29,34),P(34,29)},Brass);
     }
    }
   }
   return Layer+1;
  }
 private:
  EShape Kind=EShape::Callout;
 };

 inline TSharedRef<SWidget> Paint(EShape Shape)
 {
  return SNew(SBrewOrnament).Kind(Shape);
 }
}

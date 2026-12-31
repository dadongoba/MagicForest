#pragma once
#include "ForestWorkbenchStyle.h"
#include "ForestLanguage.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateTypes.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"

namespace ForestField
{
 using ForestWorkbenchStyle::Color;
 using ForestWorkbenchStyle::Font;
 inline const FLinearColor Gold=Color(TEXT("F7D79D"));
 inline const FLinearColor Ivory=Color(TEXT("FFF2D9"));
 inline const FLinearColor Soft=Color(TEXT("E5D6BA"));
 inline const FLinearColor Shadow=Color(TEXT("02100DE6"));
 inline TSharedRef<STextBlock> Type(int32 Px,const FLinearColor& Tint,const FString& Value=FString())
 {
  return SNew(STextBlock).Font(Font(Px)).ColorAndOpacity(Tint).Text(FText::FromString(Value))
   .ShadowOffset(FVector2D(1,1)).ShadowColorAndOpacity(Shadow);
 }
 // Conversation and gathering widgets stay mounted while the language changes.
 // Keep both immutable captions and select the active one at display time.
 inline TAttribute<FText> LiveText(const TCHAR* Chinese,const TCHAR* English)
 {
  return TAttribute<FText>::CreateLambda([Zh=FText::FromString(Chinese),En=FText::FromString(English)](){
   return ForestLanguage::IsEnglish()?En:Zh;
  });
 }
 inline TSharedRef<STextBlock> LiveLabel(int32 Px,const FLinearColor& Tint,const TCHAR* Chinese,const TCHAR* English)
 {
  auto Label=Type(Px,Tint);
  Label->SetText(LiveText(Chinese,English));
  return Label;
 }
 // The default edge shadows render as opaque white strips in offscreen Slate.
 // Keep the scrollbar and the explicit read-on cue.
 inline const FScrollBoxStyle& ReadingScrollStyle()
 {
  static const FScrollBoxStyle Style=[](){
   auto S=FCoreStyle::Get().GetWidgetStyle<FScrollBoxStyle>(TEXT("ScrollBox"));
   const auto& None=*FCoreStyle::Get().GetBrush(TEXT("NoBrush"));
   S.SetTopShadowBrush(None);S.SetBottomShadowBrush(None);
   S.SetLeftShadowBrush(None);S.SetRightShadowBrush(None);
   return S;
  }();
  return Style;
 }
 inline TSharedRef<SWidget> Rule()
 {
  return SNew(SBox).HeightOverride(1)[SNew(SImage).Image(FCoreStyle::Get().GetBrush("WhiteBrush"))
   .ColorAndOpacity(Gold.CopyWithNewOpacity(.32f))];
 }

 enum class EWash { Dialogue, Sidebar, Objective, Shortcuts, Hem };
 class SWash final : public SLeafWidget
 {
 public:
  SLATE_BEGIN_ARGS(SWash){} SLATE_ARGUMENT(EWash,Kind) SLATE_END_ARGS()
  void Construct(const FArguments& Args){Kind=Args._Kind;SetCanTick(false);SetVisibility(EVisibility::HitTestInvisible);}
  FVector2D ComputeDesiredSize(float) const override {return FVector2D::ZeroVector;}
  int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,
                int32 Layer,const FWidgetStyle& Style,bool) const override
  {
   const FVector2f Size(G.GetLocalSize());
   const auto T=Style.GetColorAndOpacityTint();
   if(Kind==EWash::Objective || Kind==EWash::Shortcuts)
   {
    // Quarter ellipse. Both outer edges go to zero alpha, even on bright ground.
    constexpr int Rings=6, Steps=16;
    TArray<FSlateVertex> V;TArray<SlateIndex> Indices;
    V.Reserve((Rings+1)*(Steps+1));Indices.Reserve(Rings*Steps*6);
    for(int I=0;I<=Rings;++I)
    {
     const float Radius=float(I)/Rings;
     const FColor C=(Color(TEXT("031610")).CopyWithNewOpacity(.79f*FMath::Square(1.f-Radius*Radius))*T).ToFColor(true);
     for(int J=0;J<=Steps;++J)
     {
      const float A=HALF_PI*J/Steps;
      FVector2f P(Size.X*Radius*FMath::Cos(A),Size.Y*Radius*FMath::Sin(A));
      if(Kind==EWash::Shortcuts)P=Size-P;
      const SlateIndex N=V.Num();
      V.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(G.GetAccumulatedRenderTransform(),P,FVector2f(.5f,.5f),C));
      if(I && J)
      {
       Indices.Add(N-Steps-2);Indices.Add(N-1);Indices.Add(N);
       Indices.Add(N-Steps-2);Indices.Add(N);Indices.Add(N-Steps-1);
      }
     }
    }
    const auto Handle=FSlateApplication::Get().GetRenderer()->GetResourceHandle(*FCoreStyle::Get().GetBrush("WhiteBrush"));
    FSlateDrawElement::MakeCustomVerts(Out,Layer,Handle,V,Indices,nullptr,0,0);
    return Layer;
   }
   const bool Side=Kind==EWash::Sidebar;
   TArray<FSlateGradientStop> Stops;
   auto Add=[&](float Fraction,const TCHAR* Hex,float A)
   {
    const FVector2f P=Side?FVector2f(Size.X*Fraction,0):FVector2f(0,Size.Y*Fraction);
    Stops.Emplace(P,Color(Hex).CopyWithNewOpacity(A)*T);
   };
   if(Side){Add(0,TEXT("061715"),.94f);Add(.75f,TEXT("081D1E"),.87f);Add(1,TEXT("091B18"),.78f);}
   else if(Kind==EWash::Hem){Add(0,TEXT("041513"),0);Add(1,TEXT("041513"),.95f);}
   else
   {
    // Only the upper feather grows transparent. Long answers keep an opaque-enough reading area.
    const float Edge=FMath::Min(.22f,70.f/FMath::Max(Size.Y,1.f));
    Add(0,TEXT("081918"),0);Add(Edge,TEXT("081918"),.61f);
    Add(.44f,TEXT("081B19"),.81f);Add(1,TEXT("041513"),.94f);
   }
   FSlateDrawElement::MakeGradient(Out,Layer,G.ToPaintGeometry(),MoveTemp(Stops),Side?Orient_Vertical:Orient_Horizontal);
   return Layer;
  }
 private:
  EWash Kind=EWash::Dialogue;
 };
}

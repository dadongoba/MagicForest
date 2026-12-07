#include "ForestBrewGraph.h"
#include "ForestLanguage.h"
#include "ForestUITheme.h"
#include "ForestWorkbenchStyle.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Rendering/DrawElementTypes.h"
namespace {
 FVector V(const FAlchemyVector& A){return FVector(A.Fire,A.Wind,A.Water);}
}
FVector SForestBrewGraph::Displayed(double Now)const
{const double T=FMath::Clamp((Now-Started)/.85,0.,1.);return FMath::Lerp(From,To,T*T*(3-2*T));}
void SForestBrewGraph::SetTrace(const TArray<FAlchemyBrewStep>& In,const FAlchemyVector& Final,int32 Selected)
{
 const FVector Next=V(Final);if(!Next.Equals(To,.001)){const double Now=FPlatformTime::Seconds();From=Displayed(Now);To=Next;Started=Now;}
 Steps=In;Selection=Selected;Invalidate(EInvalidateWidgetReason::Paint);
}
int32 SForestBrewGraph::OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool)const
{
 const FVector2D Size=G.GetLocalSize();if(Size.X<100 || Size.Y<100)return Layer;
 double Min=0,Max=12;auto Bounds=[&](const FVector& P){Min=FMath::Min(Min,P.GetMin());Max=FMath::Max(Max,P.GetMax());};Bounds(To);Bounds(From);
 for(const auto& S:Steps){Bounds(V(S.MainAfter));Bounds(V(S.ActiveAfter));Bounds(V(S.ActiveBefore));}
 Min=FMath::FloorToDouble(Min/3)*3;Max=FMath::CeilToDouble(Max/3)*3;const double End=Max*1.15;
 const auto Raw=[](const FVector& P){return FVector2D((P.X-P.Z)*.866,(P.X+P.Z)*.5-P.Y);};
 TArray<FVector> Corners={FVector::ZeroVector,FVector(End,0,0),FVector(0,End,0),FVector(0,0,End),FVector(Min,0,0),FVector(0,Min,0),FVector(0,0,Min)};
 for(const auto& S:Steps){Corners.Add(V(S.MainAfter));Corners.Add(V(S.ActiveBefore));Corners.Add(V(S.ActiveAfter));}
 FVector2D Low(MAX_dbl,MAX_dbl),High(-MAX_dbl,-MAX_dbl);for(const auto& P:Corners){const auto R=Raw(P);Low.X=FMath::Min(Low.X,R.X);Low.Y=FMath::Min(Low.Y,R.Y);High.X=FMath::Max(High.X,R.X);High.Y=FMath::Max(High.Y,R.Y);}
 const double Scale=FMath::Min((Size.X-100)/FMath::Max(1.,High.X-Low.X),(Size.Y-65)/FMath::Max(1.,High.Y-Low.Y));
 auto Project=[&](const FVector& P){return Size*.5+(Raw(P)-(Low+High)*.5)*Scale;};
 auto Segment=[&](FVector2D A,FVector2D B,FLinearColor C,float Width){TArray<FVector2D> Points={A,B};FSlateDrawElement::MakeLines(Out,Layer+1,G.ToPaintGeometry(),Points,ESlateDrawEffect::None,C,true,Width);};
 auto Line=[&](const FVector& A,const FVector& B,FLinearColor C,float Width,bool Dash=false){const auto P=Project(A),Q=Project(B);if(!Dash){Segment(P,Q,C,Width);return;}const double Length=(Q-P).Size();for(double T=0;T<Length;T+=9)Segment(FMath::Lerp(P,Q,T/FMath::Max(1.,Length)),FMath::Lerp(P,Q,FMath::Min(Length,T+5)/FMath::Max(1.,Length)),C,Width);};
 auto Text=[&](const FString& T,FVector2D P,int32 Font,FLinearColor C){FSlateDrawElement::MakeText(Out,Layer+3,G.ToPaintGeometry(FVector2D(180,28),FSlateLayoutTransform(P)),T,ForestWorkbenchStyle::Font(Font),ESlateDrawEffect::None,C);};
 auto Arrow=[&](const FVector& A,const FVector& B,FLinearColor C){Line(A,B,C,1.2f);const auto P=Project(A),Q=Project(B);const auto D=(Q-P).GetSafeNormal();const FVector2D N(-D.Y,D.X);Segment(Q,Q-D*7+N*3,C,1.2f);Segment(Q,Q-D*7-N*3,C,1.2f);};
 const FLinearColor Colors[]={FLinearColor(.87f,.58f,.37f),FLinearColor(.8f,.73f,.45f),FLinearColor(.45f,.7f,.75f)};const FString Names[]={ForestLanguage::Pick(TEXT("火"),TEXT("Fire")),ForestLanguage::Pick(TEXT("风"),TEXT("Wind")),ForestLanguage::Pick(TEXT("水"),TEXT("Water"))};
 for(int32 Axis=0;Axis<3;++Axis){FVector A=FVector::ZeroVector,B=A;A[Axis]=Min;B[Axis]=End;Arrow(A,B,Colors[Axis]);auto Q=Project(B);Text(Names[Axis],Q+FVector2D(Axis==2?-4:Axis==0?0:-15,Axis==1?-24:16),13,Colors[Axis]);for(int32 N=1;N<=4;++N){FVector Tick=FVector::ZeroVector;Tick[Axis]=Max*N/4;Text(FString::Printf(TEXT("%.0f"),Tick[Axis]),Project(Tick)+FVector2D(Axis==1?-24:-3,Axis==1?-7:5),9,Colors[Axis]*.8f);}}
 const double Now=FPlatformTime::Seconds();const FVector Current=Displayed(Now);Line(FVector::ZeroVector,Current,FLinearColor(.6f,.42f,.7f,.28f),1.2f);
 FVector Previous=FVector::ZeroVector;for(int32 I=0;I<Steps.Num();++I){const auto& S=Steps[I];const auto Next=V(S.MainAfter);const bool Active=I==Selection;const FLinearColor Path(.64f,.44f,.76f,Active?.95f:.7f);Line(Previous,Next,Path,Active?2.f:1.6f,true);
 // A subpot has its own local origin. Never pretend its state has already joined the main pot.
 if(S.bSubBefore||S.bSubAfter){const FVector Begin=S.bSubBefore?V(S.ActiveBefore):FVector::ZeroVector;const FVector Finish=(S.bMerged||S.bFinalMerge)?V(S.SubResult):S.bSubAfter?V(S.ActiveAfter):Begin;Line(Begin,Finish,FLinearColor(.3f,.7f,.65f,.55f),1.f,true);}
 Previous=Next;}
 const auto Q=Project(Current);static const FSlateRoundedBoxBrush Dot(FLinearColor::White,40.f);
 for(int32 I=3;I>=0;--I){const float Radius=I?8+I*4:4;const FLinearColor Color=I?FLinearColor(1,.85f,.45f,.025f):FLinearColor(1,.96f,.78f);FSlateDrawElement::MakeBox(Out,Layer+2,G.ToPaintGeometry(FVector2D(Radius*2),FSlateLayoutTransform(Q-FVector2D(Radius))),&Dot,ESlateDrawEffect::None,Color);}
 const FString Label=FString::Format(*ForestLanguage::Pick(TEXT("当前药性 ({0}, {1}, {2})"),TEXT("Current ({0}, {1}, {2})")), {FMath::RoundToInt(Current.X),FMath::RoundToInt(Current.Y),FMath::RoundToInt(Current.Z)});
 const FVector2D LabelPoint(FMath::Clamp(Q.X-80.,8.,FMath::Max(8.,Size.X-180)),FMath::Max(8.,Q.Y-38));
 static const FSlateRoundedBoxBrush LabelBox(FLinearColor(.018f,.042f,.028f,.96f),1.f,FLinearColor(.68f,.64f,.38f,.7f),1.f);
 FSlateDrawElement::MakeBox(Out,Layer+2,G.ToPaintGeometry(FVector2D(168,26),FSlateLayoutTransform(LabelPoint)),&LabelBox,ESlateDrawEffect::None,FLinearColor(.018f,.042f,.028f,.96f));
 Text(Label,LabelPoint+FVector2D(5,4),13,FLinearColor(1,.92f,.7f));
 return Layer+4;
}

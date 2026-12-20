#include "ForestBrewGraph.h"
#include "ForestBrewMotion.h"
#include "ForestLanguage.h"
#include "ForestWorkbenchStyle.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Brushes/SlateDynamicImageBrush.h"
#include "Rendering/DrawElementTypes.h"

namespace ForestBrewPaint
{
 FVector Coordinates(const FAlchemyVector& A){return FVector(A.Fire,A.Wind,A.Water);}
 const FSlateBrush* Mist(int32 Frame)
 {
  static const auto Atlas=[](){
   TArray<TSharedPtr<FSlateDynamicImageBrush>> Cells;
   const auto Path=FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()/TEXT("UI/Textures/Workbench/BrewMist.png"));
   if(!IFileManager::Get().FileExists(*Path))return Cells;
   for(int32 I=0;I<ForestBrewMotion::Frames;++I)
   {
    const FVector2f Corner((I%4)*512.f,(I/4)*340.f);
    auto Brush=MakeShared<FSlateDynamicImageBrush>(FName(*Path),FVector2D(2048,2048));
    Brush->SetUVRegion(FBox2f((Corner+FVector2f(.5f))/2048.f,(Corner+FVector2f(511.5f,339.5f))/2048.f));
    Cells.Add(Brush);
   }
   return Cells;
  }();
  return Atlas.IsValidIndex(Frame)?Atlas[Frame].Get():nullptr;
 }
}
void SForestBrewGraph::SetTrace(const TArray<FAlchemyBrewStep>& In,const FAlchemyVector& Final,int32 Selected)
{
 Steps=In;FinalPoint=ForestBrewPaint::Coordinates(Final);Selection=Selected;
 Visuals.Reset();Invalidate(EInvalidateWidgetReason::Paint);
}
void SForestBrewGraph::Play(TArray<FForestBrewVisual> In,bool Replay,FVector2D Source)
{
 if(In.Num()!=Steps.Num()||In.IsEmpty())return;
 Visuals=MoveTemp(In);bReplaying=Replay;Origin=Source;Started=FPlatformTime::Seconds();
 Invalidate(EInvalidateWidgetReason::Paint);
}
void SForestBrewGraph::Tick(const FGeometry&,double,float)
{
 if(Visuals.IsEmpty())return;
 if(FPlatformTime::Seconds()-Started>=ForestBrewMotion::Interval*(bReplaying?Steps.Num():1))Visuals.Reset();
 Invalidate(EInvalidateWidgetReason::Paint);
}
int32 SForestBrewGraph::OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool)const
{
 using namespace ForestBrewMotion;
 using ForestBrewPaint::Coordinates;
 const auto Geo=[&](FVector2D P,FVector2D S){return G.ToPaintGeometry(S,FSlateLayoutTransform(P));};
 const auto Image=[&](const FSlateBrush* B,FVector2D P,FVector2D D,FLinearColor Tint,int32 Z){
  if(B)FSlateDrawElement::MakeBox(Out,Layer+Z,Geo(P-D*.5,D),B,ESlateDrawEffect::None,Tint);
 };
 const auto TextAt=[&](const FString& S,FVector2D P,int32 Size,FLinearColor Color){
  FSlateDrawElement::MakeText(Out,Layer+4,Geo(P,FVector2D(230,45)),S,ForestWorkbenchStyle::Font(Size),ESlateDrawEffect::None,Color);
 };
 const auto Stroke=[&](FVector2D A,FVector2D B,FLinearColor C,float W,int32 Z=2){
  const TArray<FVector2f> Line{FVector2f(A),FVector2f(B)};
  FSlateDrawElement::MakeLines(Out,Layer+Z,G.ToPaintGeometry(),Line,ESlateDrawEffect::None,C,true,W);
 };
 static const FSlateRoundedBoxBrush Dot(FLinearColor::White,48.f);
 const auto Disc=[&](FVector2D P,double R,FLinearColor Color,int32 Z){Image(&Dot,P,FVector2D(R*2,R*2),Color,Z);};
 const FLinearColor Gold(1,.84f,.46f),Purple(.73f,.41f,1),Mint(.27f,.96f,.87f);
 const FLinearColor Colors[]={FLinearColor(1,.42f,.19f),FLinearColor(.37f,.94f,.72f),FLinearColor(.22f,.6f,1)};
 const FString Names[]={ForestLanguage::Pick(TEXT("火"),TEXT("Fire")),ForestLanguage::Pick(TEXT("风"),TEXT("Wind")),ForestLanguage::Pick(TEXT("水"),TEXT("Water"))};
 const FVector2D Pot(734,317);
 const double Elapsed=FPlatformTime::Seconds()-Started;
 int32 At=INDEX_NONE;
 if(!Visuals.IsEmpty())At=bReplaying?ReplayIndex(Elapsed,Steps.Num()):(Elapsed<Interval?Steps.Num()-1:INDEX_NONE);
 double Age=10;
 if(Visuals.IsValidIndex(At))
 {
  const auto& Item=Visuals[At];
  const double Time=Elapsed-(bReplaying?At*Interval:0.);
  Age=Time-Drop(Item.Card);
  if(Age<0)
  {
   const double U=Saturate(Time/Drop(Item.Card)),Arc=Ease(U/(Item.Card?.62:.88)),Fall=Ease((U-(Item.Card?.78:.7))/(Item.Card?.22:.30));
   const FVector2D Launch=bReplaying?FVector2D(455+(At+.5)*730./Steps.Num(),680):Origin;
   const FVector2D P=FMath::Lerp(Launch,Pot-FVector2D(0,84),Arc)+FVector2D(0,84*Fall-104*FMath::Sin(Arc*PI));
   const FVector2D D=(Item.Card?FVector2D(35,126):FVector2D(68,68))*(1.+.24*FMath::Sin(Arc*PI))*(1.-Fall*.9);
   auto Glow=Item.Color;Glow.A=.15f;Disc(P,41*(1-Fall),Glow,9);
   Image(Item.Brush,P,D,FLinearColor(1,1,1,float(1.-Fall*Fall)),10);
  }
  const int32 Frame=MistFrame(Age);
  if(Frame>=0&&!Steps[At].bIgnored)
  {
   Image(ForestBrewPaint::Mist(Frame),FVector2D(734,190),FVector2D(400,320),Item.Color,6);
   for(int32 I=0;I<2;++I)
   {
    const double R=Saturate(Age*1.6-I*.21);
    if(R==0||R>=1)continue;
    TArray<FVector2f> Points;
    for(int32 N=0;N<=48;++N){const double T=N*2*PI/48;Points.Add(FVector2f(Pot+FVector2D(85*R*FMath::Cos(T),14*R*FMath::Sin(T))));}
    FLinearColor Ripple(.87f,.58f,1.f);Ripple.A=float(1.-R);
    FSlateDrawElement::MakeLines(Out,Layer+5,G.ToPaintGeometry(),Points,ESlateDrawEffect::None,Ripple,true,1.6f);
   }
  }
 }
 // Fit the entire path, including side brews and signed results, above the liquid.
 double Range=9;
 auto Bound=[&](const FVector& V){
  Range=FMath::Max(Range,V.GetAbsMax());
  Range=FMath::Max(Range,FMath::Abs(V.X-V.Z));
  const double Vertical=(V.X+V.Z)*59.-V.Y*140.;
  Range=FMath::Max(Range,Vertical/(Vertical>0?65.:-140.));
 };
 Bound(FinalPoint);
 for(const auto& S:Steps){Bound(Coordinates(S.MainAfter));Bound(Coordinates(S.ActiveBefore));Bound(Coordinates(S.ActiveAfter));Bound(Coordinates(S.SubResult));}
 Range=FMath::CeilToDouble(Range/3.)*3.;
 auto Project=[&](const FVector& V){return FVector2D(734.+(V.X-V.Z)*186./Range,207.+((V.X+V.Z)*59.-V.Y*140.)/Range);};
 const FVector2D Center=Project(FVector::ZeroVector);
 for(int32 K=0;K<3;++K)
 {
  FVector Axis=FVector::ZeroVector;Axis[K]=Range;
  const FVector2D Tip=Project(Axis*1.13),D=(Tip-Center).GetSafeNormal(),Normal(-D.Y,D.X);
  Stroke(Center,Tip,Colors[K],1.55f);
  for(double Sign:{-1.,1.})Stroke(Tip,Tip-D*10.+Normal*Sign*4.,Colors[K],1.7f);
  TextAt(Names[K],Tip+FVector2D(K==0?12:K==1?-18:-49,K==1?-37:1),21,Colors[K]);
  for(int32 J=1;J<=3;++J)
  {
   const FVector2D P=Project(Axis*(J/3.));
   Disc(P,2.4,Colors[K],3);
   TextAt(FString::Printf(TEXT("%.0f"),Range*J/3),P+(K==1?FVector2D(20,-10):FVector2D(-5,6)),16,FLinearColor(.84f,.84f,.78f));
  }
 }
 auto Path=[&](FVector A,FVector B,FLinearColor C,float Pen,bool Dash){
  const FVector2D P=Project(A),Q=Project(B);
  const double Length=(Q-P).Size();if(Length<.1)return;
  if(!Dash){Stroke(P,Q,C,Pen,3);return;}
  for(double T=0;T<Length;T+=10)Stroke(FMath::Lerp(P,Q,T/Length),FMath::Lerp(P,Q,FMath::Min(1.,(T+6)/Length)),C,Pen,3);
 };
 FVector Current=FVector::ZeroVector;
 for(int32 I=0;I<Steps.Num()&&(At<0||I<=At);++I)
 {
  const auto& Step=Steps[I];const double T=I==At?Progress(Age):1.;
  const auto Next=FMath::Lerp(Coordinates(Step.MainBefore),Coordinates(Step.MainAfter),T);
  const bool Active=I==(At<0?Selection:At);
  Path(Current,Next,Active?FLinearColor(.95f,.63f,1):Purple,Active?3.5f:2.8f,!Active);
  if(Step.bSubBefore||Step.bSubAfter)
  {
   const auto Begin=Step.bSubBefore?Coordinates(Step.ActiveBefore):FVector::ZeroVector;
   const auto Finish=(Step.bMerged||Step.bFinalMerge)?Coordinates(Step.SubResult):Coordinates(Step.ActiveAfter);
   Path(Begin,FMath::Lerp(Begin,Finish,T),Mint,2,true);
  }
  Current=Next;
  if(T>=1.)Disc(Project(Current),3.5,Purple,3);
 }
 if(At<0)Current=FinalPoint;
 const auto Point=Project(Current);
 for(int I=7;I>0;--I)Disc(Point,4+I*4,FLinearColor(1,.65f,.2f,.055f),7);
 Stroke(Point-FVector2D(15,0),Point+FVector2D(15,0),Gold,1.5f,8);
 Stroke(Point-FVector2D(0,17),Point+FVector2D(0,17),Gold,1.5f,8);
 Disc(Point,6,FLinearColor(1,1,.86f),8);
 const FVector Values=At<0?FinalPoint:Coordinates(Age<0?Steps[At].MainBefore:Steps[At].MainAfter);
 for(int32 K=0;K<3;++K)
  TextAt(Names[K]+FString::Printf(TEXT(" %.0f"),Values[K]),FVector2D(577+K*121,534),25,Values[K]==0?FLinearColor(.5f,.49f,.47f):Colors[K]);
 return Layer+11;
}

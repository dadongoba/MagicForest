#include "ForestMinimap.h"
#include "ForestMinimapGuide.h"
#include "Fonts/FontMeasure.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "ForestTutorial.h"
#include "ForestElementCodex.h"
#include "ForestElementRegions.h"
#include "ForestHarvestMagic.h"
#include "ForestNPCInteraction.h"
#include "ForestFieldStyle.h"
#include "ForestAlchemy.h"
#include "ForestDayCycle.h"
#include "ForestNPCDialogueSubsystem.h"
#include "Engine/GameInstance.h"
#include "ForestLanguage.h"
#include "ForestUITheme.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "UObject/ConstructorHelpers.h"
#include "Widgets/SLeafWidget.h"

namespace
{
 const FLinearColor Gold(.84f,.69f,.37f),Teal(.18f,.95f,.79f),Cream(.96f,.91f,.74f);

 // The atlas uses its original landmarks only. This overlay is for the field HUD.
 void DrawGatherGuide(const UForestElementRegions& Zones,const FGeometry& G,FSlateWindowElementList& Out,
                      int32 Z,FVector2D Mid,double Side,FVector2D PlayerPosition,
                      TArrayView<const FVector2D> Obstacles,TFunctionRef<FVector2D(const FVector&)> Project)
 {
  using namespace ForestMinimapGuide;
  const auto Relative=[Mid](FVector2D V){return FPoint{V.X-Mid.X,V.Y-Mid.Y};};
  const auto ScreenPoint=[Mid](FPoint P){return Mid+FVector2D(P.X,P.Y);};
  const FPoint Player=Relative(PlayerPosition);
  const double Radius=Side*.5-12.,Size=FMath::Clamp(Side*.042,8.,10.);
  static const FLinearColor Inks[]={ForestField::Color(TEXT("FFAA66")),ForestField::Color(TEXT("85F8D6")),ForestField::Color(TEXT("88CFFF"))};
  const FLinearColor Dark(.006f,.018f,.022f,.96f);
  static const FSlateRoundedBoxBrush Dot(FLinearColor::White,16.f);
  const auto Disc=[&](FVector2D P,double R,FLinearColor Ink,int32 L){
   FSlateDrawElement::MakeBox(Out,L,G.ToPaintGeometry(FVector2D(2*R),FSlateLayoutTransform(P-FVector2D(R))),
                             &Dot,ESlateDrawEffect::None,Ink);
  };
  const auto Stroke=[&](TArray<FVector2f> Path,FLinearColor Ink,float Thickness,int32 L){
   FSlateDrawElement::MakeLines(Out,L,G.ToPaintGeometry(),MoveTemp(Path),ESlateDrawEffect::None,Ink,true,Thickness);
  };
  FTarget Targets[3];
  Zones.VisitMapResources([&](EAlchemyElement Element,const FVector& World){
   const int32 Kind=Element==EAlchemyElement::Fire?0:Element==EAlchemyElement::Wind?1:2;
   const FVector2D P=Project(World);
   if(Targets[Kind].Consider(Relative(P),Player,Radius))
   {
    Disc(P,3.3,Dark,Z);
    Disc(P,2.1,Inks[Kind],Z+1);
   }
  });

  TArray<FPoint,TInlineAllocator<3>> Badges;
  const auto Free=[&](FPoint P){
   if(DistanceSquared(P,Player)<FMath::Square(Size+13.) ||
      DistanceSquared(P,{0.,-Radius+3.})<FMath::Square(Size+10.))return false;
   for(const FVector2D& Other:Obstacles)
    if(DistanceSquared(P,Relative(Other))<FMath::Square(Size+8.))return false;
   for(FPoint Other:Badges)
    if(DistanceSquared(P,Other)<FMath::Square(Size*2.+3.))return false;
   return true;
  };
  for(int32 Kind=0;Kind<3;++Kind)
  {
   const auto& Target=Targets[Kind];
   if(!Target.Present)continue;
   const auto Anchor=Target.Anchor(Player,Radius);
   const auto Badge=Place(Anchor,Player,Target.Local,Radius,Size,Free);
   Badges.Add(Badge);
   const FVector2D A=ScreenPoint(Anchor),P=ScreenPoint(Badge);
   const FLinearColor Ink=Inks[Kind];
   if(DistanceSquared(Anchor,Badge)>1.)
   {
    Stroke({FVector2f(A),FVector2f(P)},Dark,3.f,Z);
    Stroke({FVector2f(A),FVector2f(P)},Ink,1.2f,Z+1);
   }
   if(!Target.Local)
   {
    const FVector2D Dir=(ScreenPoint(Target.Site)-PlayerPosition).GetSafeNormal(),Tangent(-Dir.Y,Dir.X);
    const FVector2D Tip=A+(A-Mid).GetSafeNormal()*11.,Base=Tip-Dir*4.;
    const TArray<FVector2f> Chevron={FVector2f(Base-Tangent*5.),FVector2f(Tip),FVector2f(Base+Tangent*5.)};
    Stroke(Chevron,Dark,4.f,Z+2);
    Stroke(Chevron,Ink,2.2f,Z+3);
   }
   Disc(P,Size,Dark,Z+2);
   const auto V=[&](double X,double Y){return FVector2f(P+FVector2D(X,Y)*(Size*.1));};
   if(Kind==2)
   {
    // Scallop with a fan of ridges.
    Stroke({V(-2,5),V(-7,-2),V(-5,-5),V(0,-7),V(5,-5),V(7,-2),V(2,5),V(-2,5)},Ink,1.7f,Z+3);
    for(int I=-1;I<=1;++I)Stroke({V(I,4),V(I*4,-5)},Ink,1.3f,Z+3);
   }
   else
   {
    Stroke({V(0,0),V(0,6)},Cream,3.6f,Z+3);
    Stroke({V(-6,0),V(-4,-4),V(0,-5),V(4,-4),V(6,0),V(-6,0)},Ink,2.8f,Z+3);
    Stroke({V(-4,-2),V(4,-2)},Ink,2.6f,Z+3);
    Disc(FVector2D(V(-2,-3)),1.2,Cream,Z+4);
   }
  }
 }

 class SForestMinimap : public SLeafWidget
 {
 public:
  SLATE_BEGIN_ARGS(SForestMinimap){} SLATE_ARGUMENT(UForestMinimapWidget*,Owner) SLATE_END_ARGS()
  void Construct(const FArguments& Args){Owner=Args._Owner;SetCanTick(false);}
  virtual FVector2D ComputeDesiredSize(float) const override{return FVector2D(800,600);}
  virtual int32 OnPaint(const FPaintArgs&,const FGeometry& Viewport,const FSlateRect&,FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const override
  {
   const auto* Map=Owner.Get();if(!Map)return Layer;
   if(const auto* W=Map->GetWorld())
   {
    if(const auto* GI=W->GetGameInstance())
     if(const auto* D=GI->GetSubsystem<UForestNPCDialogueSubsystem>();D && !D->GetActiveNpcId().IsNone())return Layer;
    if(const auto* A=W->GetSubsystem<UForestAlchemy>(); A && (A->IsMajorDrawRevealOpen() || A->IsWorkbenchOpen() || A->PendingResult() || A->IsCampaignCompleted()))return Layer;
    if(const auto* Book=W->GetSubsystem<UForestElementCodex>();Book && (Book->IsOpen() || Book->IsTaskJournalOpen()))return Layer;
    if(const auto* Bag=W->GetSubsystem<UForestHarvestMagic>();Bag && Bag->IsInventoryOpen() && !Bag->InWhisper())return Layer;
    if(!Interaction.IsValid())Interaction=Cast<AForestNPCInteraction>(UGameplayStatics::GetActorOfClass(W,AForestNPCInteraction::StaticClass()));
    if(Interaction.IsValid() && Interaction->IsFinderMenuOpen())return Layer;
    if(const auto* Guide=W->GetSubsystem<UForestTutorial>(); Guide && Guide->HasFieldNote() && !Map->bOverview)return Layer;
   }
   const FVector2D Screen=Viewport.GetLocalSize();
   if(Screen.X<=0 || Screen.Y<=0 || Map->WorldWidth<=0 || Map->LocalWidth<=0)return Layer;
   // Use one aspect-preserving transform for the expanded compass. The small
   // HUD keeps its own geometry, local UV window and independently owned brush.
   const bool Atlas=Map->bOverview,Wide=Screen.X>=Screen.Y*1.24;
   const FVector2D Design=Wide?FVector2D(1600,900):FVector2D(820,1140);
   const double Scale=FMath::Min(Screen.X/Design.X,Screen.Y/Design.Y);
   const FGeometry G=Atlas?Viewport.MakeChild(FVector2f(Design),FSlateLayoutTransform(
      float(Scale),FVector2f((Screen-Design*Scale)*.5))):Viewport;
   const double Side=Atlas?700.:FMath::Clamp(Screen.Y*.32,150.,260.);
   const FVector2D Origin=Atlas?(Wide?FVector2D(450,90):FVector2D(60,177)):FVector2D(Screen.X-Side-34,60);
   const FVector2D Mid=Origin+FVector2D(Side*.5);
   const auto* White=FCoreStyle::Get().GetBrush("WhiteBrush");
   const auto Box=[&](FVector2D P,FVector2D Size,FLinearColor Color,int32 L){
    FSlateDrawElement::MakeBox(Out,L,G.ToPaintGeometry(Size,FSlateLayoutTransform(P)),White,ESlateDrawEffect::None,Color);
   };
   const auto Text=[&](const FString& Value,FVector2D P,int32 Size,FLinearColor Color,int32 L){
    FSlateDrawElement::MakeText(Out,L,G.ToPaintGeometry(FVector2D(1,1),FSlateLayoutTransform(P)),
       ForestLanguage::Display(Value),ForestTheme::Font(Size,true),ESlateDrawEffect::None,Color);
   };
   const auto Line=[&](TArray<FVector2f> Points,FLinearColor Color,float Thickness,int32 L){
    FSlateDrawElement::MakeLines(Out,L,G.ToPaintGeometry(),MoveTemp(Points),ESlateDrawEffect::None,Color,true,Thickness);
   };
   const auto AtlasText=[&](const FString& Value,FVector2D P,int32 Pixels,FLinearColor Tint,int32 L){
    if(Value.IsEmpty())return;
    const auto Typeface=ForestField::Font(Pixels);
    const auto Paint=[&](FVector2D Offset,int32 Z,FLinearColor Ink){
     FSlateDrawElement::MakeText(Out,Z,G.ToPaintGeometry(FVector2D(1,1),FSlateLayoutTransform(P+Offset)),Value,Typeface,ESlateDrawEffect::None,Ink);
    };
    const FLinearColor Shadow(.001f,.006f,.004f,.93f);
    if(L==Layer+11)
    {
     Paint(FVector2D(-1,0),L-1,Shadow);Paint(FVector2D(1,0),L-1,Shadow);
     Paint(FVector2D(0,-1),L-1,Shadow);Paint(FVector2D(0,1),L-1,Shadow);
    }
    Paint(FVector2D(1,1),L-1,Shadow);
    Paint(FVector2D::ZeroVector,L,Tint);
   };
   const auto Radial=[&](double Q,double Radius){
    return Mid-FVector2D(FMath::Cos(PI*Q),FMath::Sin(PI*Q))*Radius;
   };
   const auto Gem=[&](FVector2D P,FLinearColor Color,int32 Z){
    TArray<FVector2f> Points={FVector2f(P.X-6,P.Y),FVector2f(P.X,P.Y-6),FVector2f(P.X+6,P.Y),
                             FVector2f(P.X,P.Y+6),FVector2f(P.X-6,P.Y)};
    if(Atlas)Line(Points,FLinearColor(.01f,.03f,.02f),5,Z-1);
    Line(MoveTemp(Points),Color,3,Z);
   };
   const auto Pick=ForestLanguage::Pick;
   if(Atlas)
   {
    FSlateDrawElement::MakeBox(Out,Layer,Viewport.ToPaintGeometry(),White,ESlateDrawEffect::None,
       ForestField::Color(TEXT("031510")).CopyWithNewOpacity(.68f));
    static const FSlateRoundedBoxBrush Back(FLinearColor::White,370.f);
    FSlateDrawElement::MakeBox(Out,Layer+2,G.ToPaintGeometry(FVector2D(740),FSlateLayoutTransform(Mid-FVector2D(370))),
       &Back,ESlateDrawEffect::None,ForestField::Color(TEXT("051E19E6")));
    TArray<FVector2f> Rim;
    Rim.Reserve(145);
    for(int32 I=0;I<=144;++I)Rim.Add(FVector2f(Radial(I/72.,370)));
    Line(MoveTemp(Rim),Gold.CopyWithNewOpacity(.5f),1.4f,Layer+3);
    for(int32 I=0;I<72;++I)
    {
     const bool Major=I%6==0;
     Line({FVector2f(Radial(I/36.,354)),FVector2f(Radial(I/36.,Major?366:359))},
          Major?Gold:Gold.CopyWithNewOpacity(.5f),Major?1.5f:1.f,Layer+3);
    }
    const FVector2D Info=Wide?FVector2D(100,347):FVector2D(52,24);
    AtlasText(Pick(TEXT("梦境森林"),TEXT("Dreamscape Forest")),Info,ForestLanguage::IsEnglish()?32:38,Cream,Layer+4);
    Box(Info+FVector2D(0,65),FVector2D(78,1.5),Gold,Layer+4);
    const FVector2D Location=Wide?Info+FVector2D(0,181):FVector2D(52,974);
    if(Map->bHasHome)
    {
     const FString Distance=FString::Printf(TEXT("%.0f m"),FVector::Dist2D(Map->PlayerLocation,Map->HomeLocation)/100.);
     AtlasText(Pick(TEXT("距小屋    "),TEXT("Cottage    "))+Distance,Location,20,Gold,Layer+4);
    }
    AtlasText(FString::Printf(TEXT("X %.0f m    ·    Y %.0f m"),Map->PlayerLocation.X/100.,Map->PlayerLocation.Y/100.),
              Location+FVector2D(0,34),19,ForestField::Soft,Layer+4);
    const FVector2D Legend=Wide?FVector2D(1275,393):FVector2D(493,974);
    for(int32 I=0;I<3;++I)
    {
     const FVector2D P=Legend+FVector2D(0,I*48);
     if(!I)
      Line({FVector2f(P.X,P.Y-11),FVector2f(P.X-6,P.Y+6),FVector2f(P.X+6,P.Y+6),FVector2f(P.X,P.Y-11)},Teal,3,Layer+4);
     else if(I==1)Gem(P,Gold,Layer+4);
     else Box(P-FVector2D(5),FVector2D(10),ForestField::Color(TEXT("C2E8FF")),Layer+4);
     const FString Label=!I?Pick(TEXT("你"),TEXT("You")):
      I==1?Pick(TEXT("小屋与符文石"),TEXT("Cottage & runestones")):Pick(TEXT("同伴"),TEXT("Companions"));
     AtlasText(Label,P+FVector2D(31,-15),21,Cream,Layer+4);
    }
    const FVector2D Close=Wide?FVector2D(1260,740):FVector2D(52,1060);
    static const FSlateRoundedBoxBrush Key(FLinearColor::Transparent,4.f,Gold.CopyWithNewOpacity(.6f),1.f);
    FSlateDrawElement::MakeBox(Out,Layer+4,G.ToPaintGeometry(FVector2D(36,33),FSlateLayoutTransform(Close)),&Key,ESlateDrawEffect::None,FLinearColor(.018f,.055f,.046f,.90f));
    AtlasText(TEXT("M"),Close+FVector2D(9,2),19,Gold,Layer+4);
    AtlasText(Pick(TEXT("收起地图"),TEXT("Close map")),Close+FVector2D(52,2),20,Cream,Layer+4);
   }
   else
   {
    static const FSlateRoundedBoxBrush Disc(FLinearColor::White,256.f);
    FSlateDrawElement::MakeBox(Out,Layer+4,G.ToPaintGeometry(FVector2D(Side+7),FSlateLayoutTransform(Origin-FVector2D(3.5))),&Disc,ESlateDrawEffect::None,FLinearColor(.014f,.027f,.026f,.85f));
   }
   const double Width=Atlas?Map->WorldWidth:Map->LocalWidth;
   const FVector2D Center=Map->GetViewCenter();
   const FVector2D UV=Map->WorldToMapUV(FVector(Center.X,Center.Y,0));
   const double HalfUV=Width/(Map->WorldWidth*2.);
   if(Map->MapTexture)
   {
    auto& Brush=Atlas?AtlasImage:Image;
    Brush.SetResourceObject(Map->MapTexture);Brush.ImageSize=FVector2D(2048,2048);
    Brush.DrawAs=ESlateBrushDrawType::RoundedBox;
    Brush.OutlineSettings=FSlateBrushOutlineSettings(FVector4(Side*.5,Side*.5,Side*.5,Side*.5),Gold,1.4f);
    Brush.SetUVRegion(FBox2d(UV-FVector2D(HalfUV),UV+FVector2D(HalfUV)));
    FSlateDrawElement::MakeBox(Out,Layer+6,G.ToPaintGeometry(FVector2D(Side,Side),FSlateLayoutTransform(Origin)),&Brush,ESlateDrawEffect::None,FLinearColor(.85f,.94f,.85f));
   }
   if(Atlas)
   {
    AtlasText(TEXT("N"),Mid+FVector2D(-9,-340),23,Gold,Layer+11);
    if(!Map->MapTexture)
     AtlasText(Pick(TEXT("暂时无法读取地图"),TEXT("Map unavailable")),Mid-FVector2D(88,14),21,Cream,Layer+11);
   }


   const auto Project=[&](const FVector& P){return Origin+FVector2D(.5+(P.Y-Center.Y)/Width,.5-(P.X-Center.X)/Width)*Side;};
   const auto InDisc=[&](FVector2D P){
    const FVector2D Delta=P-Mid;
    const double Limit=Side*.5-12.;
    return Delta.Size()<=Limit?P:Mid+Delta.GetSafeNormal()*Limit;
   };
   struct FMapPin
   {
    FVector2D Point;
    FString Name;
    FLinearColor Ink;
   };
   TArray<FMapPin,TInlineAllocator<8>> Pins;
   TArray<FVector2D,TInlineAllocator<8>> LocalPins;
   const auto Marker=[&](const FVector& World,FString Name,FLinearColor Color,bool Landmark){
    const FVector2D TruePosition=Project(World);
    const FVector2D P=InDisc(TruePosition);
    // The round crop can exclude map corners. Keep their true bearing and
    // make the edge pin unambiguous with the real distance from the player.
    if(Atlas && FVector2D::Distance(P,TruePosition)>1)
     Name+=FString::Printf(TEXT(" %.0f m"),FVector::Dist2D(Map->PlayerLocation,World)/100.);
    Box(P-FVector2D(5,5),FVector2D(10,10),FLinearColor(.025f,.04f,.03f),Layer+8);
    if(Landmark)Gem(P,Color,Layer+9);
    else Box(P-FVector2D(3,3),FVector2D(6,6),Color,Layer+9);
    if(Atlas)Pins.Add(FMapPin{P,MoveTemp(Name),Color});
    else LocalPins.Add(P);
   };
   if(Map->bHasHome)Marker(Map->HomeLocation,Pick(TEXT("小屋"),TEXT("Cottage")),Gold,true);
   for(const auto& M:Map->Markers)Marker(M.Location,M.Label,M.Color,false);
   if(Atlas && Map->GetWorld())
    if(const auto* Zones=Map->GetWorld()->GetSubsystem<UForestElementRegions>())
     for(const auto& Region:Zones->Regions)
     {
      if(Region.AnchorId.IsEmpty())continue;
      const bool Fire=Region.Element==EAlchemyElement::Fire;
      const bool Wind=Region.Element==EAlchemyElement::Wind;
      const FString Name=Fire?Pick(TEXT("火符文石"),TEXT("Fire runestone")):
       Wind?Pick(TEXT("风符文石"),TEXT("Wind runestone")):Pick(TEXT("水符文石"),TEXT("Water runestone"));
      Marker(Region.Center,Name,ForestField::Color(Fire?TEXT("FFB77D"):Wind?TEXT("D1F9C1"):TEXT("A4E4FF")),true);
     }
   const FVector2D Player=InDisc(Project(Map->PlayerLocation));
   if(Atlas)
   {
    // Protect all actual pins before placing the first caption. At every height
    // constrain both far corners to the chord, then try either side of the pin.
    TArray<FBox2d,TInlineAllocator<20>> Taken;
    Taken.Emplace(Player-FVector2D(15),Player+FVector2D(15));
    Taken.Emplace(Mid+FVector2D(-15,-347),Mid+FVector2D(15,-305));
    for(const auto& Pin:Pins)Taken.Emplace(Pin.Point-FVector2D(9),Pin.Point+FVector2D(9));
    const auto Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
    const auto Face=ForestField::Font(19);
    for(const auto& Pin:Pins)
    {
     const FVector2D Extent=FVector2D(Measure->Measure(Pin.Name,Face))+FVector2D(8,3);
     const auto P=Pin.Point;
     double Best=1e30;
     FBox2d Chosen(ForceInit);
     for(int32 I=0;I<48;++I)
     {
      const double Shift=(I%2 ? (I+1)/2 : -I/2)*(Extent.Y+1);
      if(FMath::Abs(Shift)>Best)break;
      const double Y=P.Y+Shift;
      const double Edge=FMath::Abs(Y-Mid.Y)+Extent.Y*.5;
      if(Edge>=340.)continue;
      const double Half=FMath::Sqrt(340.*340.-Edge*Edge);
      if(2*Half<Extent.X)continue;
      for(int32 SideIndex=0;SideIndex<2;++SideIndex)
      {
       const double X=FMath::Clamp(SideIndex?P.X-Extent.X-11.:P.X+11.,Mid.X-Half,Mid.X+Half-Extent.X);
       const FVector2D Top(X,Y-Extent.Y*.5);
       const FBox2d Candidate(Top,Top+Extent);
       if(Taken.ContainsByPredicate([&](const FBox2d& Other){return Other.Intersect(Candidate);}))continue;
       const double Score=FMath::Abs(Shift)+FMath::Max3(0.,Top.X-P.X,P.X-Top.X-Extent.X);
       if(Score<Best){Best=Score;Chosen=Candidate;}
      }
     }
     if(!Chosen.bIsValid)continue;
     Taken.Add(Chosen);
     const auto Near=Chosen.GetClosestPointTo(P);
     if(FVector2D::Distance(Near,P)>19.)
     {
      Line({FVector2f(P),FVector2f(Near)},FLinearColor(.005f,.009f,.006f),2.6f,Layer+7);
      Line({FVector2f(P),FVector2f(Near)},Pin.Ink,1.f,Layer+7);
     }
     AtlasText(Pin.Name,Chosen.Min+FVector2D(4,1),19,Pin.Ink,Layer+11);
    }
   }
   else
   {
    if(const auto* World=Map->GetWorld())
     if(const auto* Zones=World->GetSubsystem<UForestElementRegions>())
      DrawGatherGuide(*Zones,G,Out,Layer+7,Mid,Side,Player,LocalPins,Project);
    Text(TEXT("N"),Origin+FVector2D(Side*.5-6,6),11,Cream,Layer+11);
   }
   const double Heading=FMath::DegreesToRadians(Map->PlayerHeading);const FVector2D Forward(FMath::Sin(Heading),-FMath::Cos(Heading)),Right(-Forward.Y,Forward.X);
   const FVector2D Tip=Player+Forward*11,Left=Player-Forward*6-Right*6,R=Player-Forward*6+Right*6;
   const TArray<FVector2f> Arrow={FVector2f(Tip),FVector2f(Left),FVector2f(R),FVector2f(Tip)};
   Line(Arrow,FLinearColor(.01f,.03f,.02f),6,Layer+12);Line(Arrow,Teal,3,Layer+13);Box(Player-FVector2D(1.5,1.5),FVector2D(3,3),Cream,Layer+14);
   if(Atlas)
   {
    const double Bar=20000./Width*Side;
    const FVector2D Base=Mid+FVector2D(-.5*(Bar+68),406);
    Line({FVector2f(Base.X,Base.Y-4),FVector2f(Base.X,Base.Y+4),FVector2f(Base.X+Bar,Base.Y+4),
       FVector2f(Base.X+Bar,Base.Y-4)},Cream,1.65f,Layer+15);
    AtlasText(TEXT("200 m"),Base+FVector2D(Bar+12,-12),17,Cream,Layer+15);
   }
   const FVector2D Footer=Atlas?(Wide?FVector2D(100,435):FVector2D(462,33)):Origin+FVector2D(0,Side+8);
   const auto* Cycle = Map->GetWorld()->GetSubsystem<UForestDayCycle>();
   if (!Cycle) return Layer+16;
   const double DisplayedSeconds = Cycle->GetDisplayedSeconds();
   using namespace ForestDay;
   const EPhase Phase = PhaseAt(DisplayedSeconds);
   const bool Moon = Phase == EPhase::Moonlight || Phase == EPhase::DeepNight;
   const bool Sunset = Phase == EPhase::Dusk;
   const FLinearColor Tint = Moon ? FLinearColor(.63f,.72f,1.f) :
    Sunset ? FLinearColor(1.f,.44f,.18f) : Gold;
   const auto TimePoint=[&](double Q){
    if(Atlas)return Radial(Q,370.);
    return Mid-FVector2D(FMath::Cos(PI*Q),FMath::Sin(PI*Q))*(Side*.5+14);
   };
   const double Fraction=FMath::Clamp(DisplayedSeconds/DeepNight,0.,1.);
   for(int32 I=0;I<72;++I)
   {
    const double Q=I/72.;
    Line({FVector2f(TimePoint(Q)),FVector2f(TimePoint((I+1)/72.))},Q<Fraction?Tint:FLinearColor(.8f,.7f,.46f,.6f),Q<Fraction?2.6f:1.3f,Layer+16);
   }
   for(double Seconds:{0.,Dusk,Moonlight,DeepNight})
   {
    const auto M=FVector2f(TimePoint(Seconds/DeepNight));
    Line({M+FVector2f(0,-4),M+FVector2f(3,0),M+FVector2f(0,4),M-FVector2f(3,0),M+FVector2f(0,-4)},Seconds>=Moonlight?FLinearColor(.62f,.8f,1):Gold,2,Layer+16);
   }
   const FVector2f CenterIcon(TimePoint(Fraction));
   static const FSlateRoundedBoxBrush DiscBack(FLinearColor::White,14.f);
   FSlateDrawElement::MakeBox(Out,Layer+16,G.ToPaintGeometry(FVector2D(26),FSlateLayoutTransform(FVector2D(CenterIcon)-FVector2D(13))),&DiscBack,ESlateDrawEffect::None,FLinearColor(.008f,.021f,.025f,.96f));
   auto Arc = [&](FVector2f CenterPoint, float Radius, float Start, float End)
   {
    TArray<FVector2f> Points;
    for (int32 I=0; I<=24; ++I)
    {
     const float Angle = FMath::Lerp(Start,End,I/24.f);
     Points.Add(CenterPoint + Radius*FVector2f(FMath::Cos(Angle),FMath::Sin(Angle)));
    }
    Line(Points,Tint,1.6f,Layer+17);
   };
   if (Moon)
   {
    Arc(CenterIcon,8.f,PI/4,7*PI/4);
    Arc(CenterIcon+FVector2f(8,0),6.12f,1.96f,4.32f);
   }
   else
   {
    Arc(CenterIcon,5.f,Sunset ? PI : 0.f,2*PI);
    for (int32 I=0; I<8; ++I)
    {
     const float Angle = I*PI/4;
     const FVector2f Ray(FMath::Cos(Angle),FMath::Sin(Angle));
     if (!Sunset || Ray.Y<-.1f) Line({CenterIcon+7.f*Ray,CenterIcon+9.f*Ray},Tint,1.5f,Layer+17);
    }
    if (Sunset)
    {
     Line({CenterIcon-FVector2f(9,0),CenterIcon+FVector2f(9,0)},Tint,1.5f,Layer+17);
     Line({CenterIcon+FVector2f(-5,4),CenterIcon+FVector2f(5,4)},Tint,1.5f,Layer+17);
    }
   }
   const bool English = ForestLanguage::IsEnglish();
   const TCHAR* Label = English ? (Atlas?TEXT("Daylight"):TEXT("Day")) : TEXT("白天");
   if (Sunset) Label = English ? TEXT("Dusk") : TEXT("黄昏");
   if (Phase == EPhase::Moonlight) Label = English ? TEXT("Night") : TEXT("夜晚");
   if (Phase == EPhase::DeepNight) Label = English ? TEXT("Late night") : TEXT("深夜");
   const auto* Alchemy=Map->GetWorld()->GetSubsystem<UForestAlchemy>();
   const int32 Day=Alchemy?Alchemy->GetDay():1;
   const int32 LeftSeconds=FMath::Max(0,FMath::CeilToInt(Moonlight-DisplayedSeconds));
   const FString Remaining=Moon?
    (Cycle->IsBrewingTime(Day)?ForestLanguage::Pick(TEXT("炼药时间"),TEXT("Brewing time")):FString()):
    (English ? FString::Printf(TEXT("Night in %02d:%02d"),LeftSeconds/60,LeftSeconds%60)
             : FString::Printf(TEXT("距入夜 %02d:%02d"),LeftSeconds/60,LeftSeconds%60));
   const FString PhaseName=Map->bOverview
    ? (English ? FString::Printf(TEXT("Day %d · %s"),Day,Label) : FString::Printf(TEXT("第 %d 天 · %s"),Day,Label))
    : FString(Label);
   if(Atlas)
   {
    AtlasText(PhaseName,Footer,22,Tint,Layer+19);
    AtlasText(Remaining,Footer+FVector2D(0,34),20,Cream,Layer+19);
    return Layer+19;
   }
   const FVector2D TimePos=Footer+FVector2D(0,8);
   const int32 FontSize=Side<200?9:11;
   Text(PhaseName,TimePos+FVector2D(1,1),FontSize,FLinearColor::Black,Layer+18);
   Text(PhaseName,TimePos,FontSize,Tint,Layer+19);
   const auto Eta=TimePos+FVector2D(English?Side*.41:Side*.3,0);
   Text(Remaining,Eta+FVector2D(1,1),FontSize,FLinearColor::Black,Layer+18);
   Text(Remaining,Eta,FontSize,Cream,Layer+19);
   return Layer+19;
  }
 private:
  TWeakObjectPtr<UForestMinimapWidget> Owner;
  mutable TWeakObjectPtr<AForestNPCInteraction> Interaction;
  mutable FSlateBrush Image,AtlasImage;
 };
}

UForestMinimapWidget::UForestMinimapWidget(const FObjectInitializer& Initializer):Super(Initializer)
{
 static ConstructorHelpers::FObjectFinder<UTexture2D> Texture(TEXT("/Game/ForestMigration/UI/T_DemoMap_Minimap.T_DemoMap_Minimap"));
 MapTexture=Texture.Object;
}
TSharedRef<SWidget> UForestMinimapWidget::RebuildWidget(){return SNew(SForestMinimap).Owner(this);}
FVector2D UForestMinimapWidget::WorldToMapUV(FVector P) const{return FVector2D(.5+(P.Y-WorldCenter.Y)/WorldWidth,.5-(P.X-WorldCenter.X)/WorldWidth);}
FVector2D UForestMinimapWidget::GetViewCenter() const
{
 if(bOverview)return WorldCenter;
 const double Limit=FMath::Max(0.,(WorldWidth-LocalWidth)*.5);
 return FVector2D(FMath::Clamp(PlayerLocation.X,WorldCenter.X-Limit,WorldCenter.X+Limit),FMath::Clamp(PlayerLocation.Y,WorldCenter.Y-Limit,WorldCenter.Y+Limit));
}
void UForestMinimapWidget::ToggleOverview(){bOverview=!bOverview;InvalidateLayoutAndVolatility();}
void UForestMinimapWidget::UpdateMap(float DT)
{
 UWorld* W=GetWorld();auto* P=Cast<ACharacter>(UGameplayStatics::GetPlayerPawn(W,0));if(!W || !P)return;
 PlayerLocation=P->GetActorLocation();PlayerHeading=P->GetMesh()->GetComponentRotation().Yaw+90;
 ActorScanDelay-=DT;
 if(ActorScanDelay<=0)
 {
  ActorScanDelay=1;NPCs.Reset();
  for(TActorIterator<ACharacter> It(W);It;++It)if(*It!=P && It->GetName().StartsWith(TEXT("BP_NPC_")))NPCs.Add(*It);
  bHasHome=false;for(TActorIterator<APlayerStart> It(W);It;++It)if(It->ActorHasTag(TEXT("Forest.CabinSpawn"))){HomeLocation=It->GetActorLocation();bHasHome=true;break;}
 }
 Markers.Reset();
 for(auto& Weak:NPCs)if(auto* NPC=Weak.Get())
 {
  FForestMapMarker M;M.Location=NPC->GetActorLocation();const FString N=NPC->GetName();
  M.Label=N.Contains(TEXT("Natta"))?TEXT("Natta"):N.Contains(TEXT("Fawnia"))?TEXT("Fawnia"):TEXT("Morganna");
  M.Color=N.Contains(TEXT("Natta"))?FLinearColor(.55f,.8f,1):N.Contains(TEXT("Fawnia"))?FLinearColor(1,.65f,.5f):FLinearColor(.83f,.64f,1);Markers.Add(M);
 }
 if(auto Widget=GetCachedWidget())Widget->Invalidate(EInvalidateWidgetReason::Paint);
}

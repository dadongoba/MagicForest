#include "ForestMinimap.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "ForestTutorial.h"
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

 class SForestMinimap : public SLeafWidget
 {
 public:
  SLATE_BEGIN_ARGS(SForestMinimap){} SLATE_ARGUMENT(UForestMinimapWidget*,Owner) SLATE_END_ARGS()
  void Construct(const FArguments& Args){Owner=Args._Owner;SetCanTick(false);}
  virtual FVector2D ComputeDesiredSize(float) const override{return FVector2D(800,600);}
  virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const override
  {
   const auto* Map=Owner.Get();if(!Map)return Layer;
   if(const auto* W=Map->GetWorld())
   {
    if(const auto* GI=W->GetGameInstance())
     if(const auto* D=GI->GetSubsystem<UForestNPCDialogueSubsystem>();D && !D->GetActiveNpcId().IsNone())return Layer;
    if(const auto* A=W->GetSubsystem<UForestAlchemy>(); A && A->IsMajorDrawRevealOpen())return Layer;
    if(const auto* Guide=W->GetSubsystem<UForestTutorial>(); Guide && Guide->HasFieldNote() && !Map->bOverview)return Layer;
   }
   const FVector2D Screen=G.GetLocalSize();
   const double Side=Map->bOverview?FMath::Max(120.,FMath::Min3(Screen.Y-220.,Screen.X-100.,680.)):FMath::Clamp(Screen.Y*.32,150.,260.);
   const FVector2D PanelSize(Side+24,Side+(Map->bOverview?202:91));
   const FVector2D Panel=Map->bOverview?(Screen-PanelSize)*.5:FVector2D(Screen.X-PanelSize.X-22,22);
   const FVector2D Origin=Panel+FVector2D(12,38);
   const FSlateBrush* White=FCoreStyle::Get().GetBrush("WhiteBrush");
   auto Box=[&](FVector2D P,FVector2D Size,FLinearColor Color,int32 L){FSlateDrawElement::MakeBox(Out,L,G.ToPaintGeometry(Size,FSlateLayoutTransform(P)),White,ESlateDrawEffect::None,Color);};
   auto Text=[&](const FString& Value,FVector2D P,int32 Size,FLinearColor Color,int32 L){FSlateDrawElement::MakeText(Out,L,G.ToPaintGeometry(FVector2D(1,1),FSlateLayoutTransform(P)),ForestLanguage::Display(Value),ForestTheme::Font(Size,true),ESlateDrawEffect::None,Color);};
   auto Line=[&](TArray<FVector2f> Points,FLinearColor Color,float Thickness,int32 L){FSlateDrawElement::MakeLines(Out,L,G.ToPaintGeometry(),Points,ESlateDrawEffect::None,Color,true,Thickness);};
   if(Map->bOverview)Box(FVector2D::ZeroVector,Screen,FLinearColor(.015f,.025f,.025f,.65f),Layer);
   const FVector2D Mid=Origin+FVector2D(Side*.5);
   if(Map->bOverview)
   {
    Box(Panel,PanelSize,FLinearColor(.012f,.023f,.028f,.94f),Layer+2);
    Text(ForestLanguage::Pick(TEXT("森林地图   ·   M 收起"),TEXT("Forest map   ·   M Close")),Panel+FVector2D(13,9),12,Cream,Layer+4);
    Text(TEXT("N ↑"),Panel+FVector2D(Side-34,11),10,Gold,Layer+4);
    Box(Origin-FVector2D(1,1),FVector2D(Side+2,Side+2),Gold,Layer+4);
    Box(Origin,FVector2D(Side,Side),FLinearColor(.07f,.13f,.1f),Layer+5);
   }
   else
   {
    static const FSlateRoundedBoxBrush Disc(FLinearColor::White,256.f);
    FSlateDrawElement::MakeBox(Out,Layer+4,G.ToPaintGeometry(FVector2D(Side+7),FSlateLayoutTransform(Origin-FVector2D(3.5))),&Disc,ESlateDrawEffect::None,FLinearColor(.014f,.027f,.026f,.85f));
   }
   const double Width=Map->bOverview?Map->WorldWidth:Map->LocalWidth;
   const FVector2D Center=Map->GetViewCenter();
   const FVector2D UV=Map->WorldToMapUV(FVector(Center.X,Center.Y,0));
   const double HalfUV=Width/(Map->WorldWidth*2.);
   if(Map->MapTexture)
   {
    // Keep the brush owned by this widget: Slate retains its resource until render.
    Image.SetResourceObject(Map->MapTexture);Image.ImageSize=FVector2D(2048,2048);Image.DrawAs=Map->bOverview?ESlateBrushDrawType::Image:ESlateBrushDrawType::RoundedBox;
    if(!Map->bOverview)Image.OutlineSettings=FSlateBrushOutlineSettings(FVector4(Side*.5,Side*.5,Side*.5,Side*.5),Gold,1.4f);
    Image.SetUVRegion(FBox2d(UV-FVector2D(HalfUV,HalfUV),UV+FVector2D(HalfUV,HalfUV)));
    FSlateDrawElement::MakeBox(Out,Layer+6,G.ToPaintGeometry(FVector2D(Side,Side),FSlateLayoutTransform(Origin)),&Image,ESlateDrawEffect::None,FLinearColor(.85f,.94f,.85f));
   }
   auto Project=[&](const FVector& P){return Origin+FVector2D(.5+(P.Y-Center.Y)/Width,.5-(P.X-Center.X)/Width)*Side;};
   if(Map->bOverview)
   {
   const double Step=10000.;
   for(double Y=FMath::CeilToDouble((Center.Y-Width*.5)/Step)*Step;Y<Center.Y+Width*.5;Y+=Step)
   {const double X=Project(FVector(Center.X,Y,0)).X;Line({FVector2f(X,Origin.Y),FVector2f(X,Origin.Y+Side)},FLinearColor(1,1,1,.09f),1,Layer+7);}
   for(double X=FMath::CeilToDouble((Center.X-Width*.5)/Step)*Step;X<Center.X+Width*.5;X+=Step)
   {const double Y=Project(FVector(X,Center.Y,0)).Y;Line({FVector2f(Origin.X,Y),FVector2f(Origin.X+Side,Y)},FLinearColor(1,1,1,.09f),1,Layer+7);}
   }
   else Text(TEXT("N"),Origin+FVector2D(Side*.5-6,6),11,Cream,Layer+7);
   auto InDisc=[&](FVector2D P){
    const FVector2D Delta=P-Mid;
    const double Limit=Side*.5-12.;
    return Map->bOverview||Delta.Size()<=Limit?P:Mid+Delta.GetSafeNormal()*Limit;
   };
   auto Marker=[&](const FVector& World,const FString& Label,FLinearColor Color,bool Home)
   {
    FVector2D P=Project(World);const bool Outside=P.X<Origin.X+8 || P.X>Origin.X+Side-8 || P.Y<Origin.Y+8 || P.Y>Origin.Y+Side-8;
    P=InDisc(P);
    P.X=FMath::Clamp(P.X,Origin.X+8,Origin.X+Side-8);P.Y=FMath::Clamp(P.Y,Origin.Y+8,Origin.Y+Side-8);
    Box(P-FVector2D(5,5),FVector2D(10,10),FLinearColor(.025f,.04f,.03f),Layer+8);
    if(Home)Line({FVector2f(P.X-6,P.Y),FVector2f(P.X,P.Y-6),FVector2f(P.X+6,P.Y),FVector2f(P.X,P.Y+6),FVector2f(P.X-6,P.Y)},Color,3,Layer+9);
    else Box(P-FVector2D(3,3),FVector2D(6,6),Color,Layer+9);
    if(!Map->bOverview)return;
    FString Name=Label;if(Outside)Name+=FString::Printf(TEXT(" %.0fm"),FVector::Dist2D(Map->PlayerLocation,World)/100.);
    const double LabelOffset=Home?10:Label==TEXT("Fawnia")?-5:Label==TEXT("Morganna")?-30:-17;
    const FVector2D LabelPos(FMath::Clamp(P.X+9,Origin.X+4,Origin.X+Side-65),FMath::Clamp(P.Y+LabelOffset,Origin.Y+3,Origin.Y+Side-15));
    Text(Name,LabelPos+FVector2D(1,1),9,FLinearColor::Black,Layer+10);Text(Name,LabelPos,9,Color,Layer+11);
   };
   if(Map->bHasHome)Marker(Map->HomeLocation,TEXT("小屋"),Gold,true);
   for(const auto& M:Map->Markers)Marker(M.Location,M.Label,M.Color,false);
   FVector2D Player=InDisc(Project(Map->PlayerLocation));Player.X=FMath::Clamp(Player.X,Origin.X+12,Origin.X+Side-12);Player.Y=FMath::Clamp(Player.Y,Origin.Y+12,Origin.Y+Side-12);
   const double Heading=FMath::DegreesToRadians(Map->PlayerHeading);const FVector2D Forward(FMath::Sin(Heading),-FMath::Cos(Heading)),Right(-Forward.Y,Forward.X);
   const FVector2D Tip=Player+Forward*11,Left=Player-Forward*6-Right*6,R=Player-Forward*6+Right*6;
   const TArray<FVector2f> Arrow={FVector2f(Tip),FVector2f(Left),FVector2f(R),FVector2f(Tip)};
   Line(Arrow,FLinearColor(.01f,.03f,.02f),6,Layer+12);Line(Arrow,Teal,3,Layer+13);Box(Player-FVector2D(1.5,1.5),FVector2D(3,3),Cream,Layer+14);
   if(Map->bOverview)
   {
   const double Bar=20000./Width*Side;
   const FVector2D ScaleOrigin=Origin+FVector2D(10,Side-12);
   Line({FVector2f(ScaleOrigin.X,ScaleOrigin.Y-4),FVector2f(ScaleOrigin),FVector2f(ScaleOrigin.X+Bar,ScaleOrigin.Y),FVector2f(ScaleOrigin.X+Bar,ScaleOrigin.Y-4)},Cream,2,Layer+15);
   Text(Map->bOverview?TEXT("200m"):TEXT("50m"),ScaleOrigin+FVector2D(0,-21),9,Cream,Layer+15);
   }
   const FVector2D Footer=Origin+FVector2D(0,Side+8);
   if(Map->bOverview)
   {
    Text(FString::Printf(TEXT("X %.0fm  ·  Y %.0fm"),Map->PlayerLocation.X/100.,Map->PlayerLocation.Y/100.),Footer,10,Cream,Layer+16);
    Text(ForestLanguage::Pick(TEXT("▲ 你    ◆ 小屋    ■ NPC"),TEXT("▲ You    ◆ Cottage    ■ NPC")),Footer+FVector2D(0,34),10,Cream,Layer+16);
   }
   if(Map->bOverview&&Map->bHasHome)
   {
    const FString Distance=FString::Printf(TEXT("%.0f m"),FVector::Dist2D(Map->PlayerLocation,Map->HomeLocation)/100.);
    Text(ForestLanguage::Pick(TEXT("小屋  "),TEXT("Cottage  "))+Distance,Footer+FVector2D(0,Map->bOverview?17:0),10,Gold,Layer+16);
   }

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
    if(Map->bOverview)return Footer+FVector2D(14+(Side-28)*Q,100-24*FMath::Sin(PI*Q));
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
   const TCHAR* Label = English ? TEXT("Day") : TEXT("白天");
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
   const FVector2D TimePos=Footer+FVector2D(0,Map->bOverview?118:8);
   const int32 FontSize=Side<200?9:11;
   Text(PhaseName,TimePos+FVector2D(1,1),FontSize,FLinearColor::Black,Layer+18);
   Text(PhaseName,TimePos,FontSize,Tint,Layer+19);
   const auto Eta=TimePos+FVector2D(Map->bOverview?FMath::Max(116.,Side-145.):(English?Side*.41:Side*.3),0);
   Text(Remaining,Eta+FVector2D(1,1),FontSize,FLinearColor::Black,Layer+18);
   Text(Remaining,Eta,FontSize,Cream,Layer+19);
   return Layer+19;
  }
 private:
  TWeakObjectPtr<UForestMinimapWidget> Owner;
  mutable FSlateBrush Image;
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

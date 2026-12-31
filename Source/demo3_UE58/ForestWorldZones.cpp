#include "ForestWorldZones.h"
#include "DialogueSessionStorage.h"
#include "ForestZonePolicy.h"
#include "ForestGroundPattern.h"
#include "ForestZoneEnvironment.h"
#include "Engine/Texture2D.h"
#include "ForestElementRegions.h"
#include "DailyMushroomSubsystem.h"
#include "EngineUtils.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Controller.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "JsonObjectConverter.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"

namespace
{
 const TCHAR* ZoneSlot=TEXT("ForestWorldZones_v1");
 ForestGroundPattern::SectorEdge SectorEdgeFor(const FForestZoneLayout& Layout,const FForestWorldZone& Zone)
 {
  if(!Layout.PolygonOverrides.IsEmpty())return {};
  return {Zone.EntryDirection.X,Zone.EntryDirection.Y,Layout.EntryHalfAngleDegrees};
 }
 FName ChildId(const FString& Root,int Part){return FName(*(Root+(Part==0?TEXT("_entry_safe"):Part==1?TEXT("_gather_a"):TEXT("_gather_b"))));}
 bool InPolygon(FVector2D P,const TArray<FVector2D>& Points)
 {
  bool Inside=false;
  for(int32 I=0,J=Points.Num()-1;I<Points.Num();J=I++)
  {
   const auto A=Points[I],B=Points[J];
   if((A.Y>P.Y)!=(B.Y>P.Y) && P.X<(B.X-A.X)*(P.Y-A.Y)/(B.Y-A.Y)+A.X)Inside=!Inside;
  }
  return Inside;
 }
 bool SameState(const FForestZoneState& A,const FForestZoneState& B)
 {
  return A.StateId==B.StateId && A.ResourceAvailabilityScale==B.ResourceAvailabilityScale && A.MaxAvailableResources==B.MaxAvailableResources &&
   A.bHarvestEnabled==B.bHarvestEnabled && A.bHideUnavailableResources==B.bHideUnavailableResources && A.bHideTaggedActors==B.bHideTaggedActors &&
   A.bDisableTaggedActorCollision==B.bDisableTaggedActorCollision && A.NpcStateId==B.NpcStateId && A.MapStateId==B.MapStateId && A.SourceReceiptId==B.SourceReceiptId;
 }

 bool SafeActor(AActor* Actor)
 {
  if(!IsValid(Actor) || Actor->IsA<APawn>() || Actor->IsA<AController>() || Actor->IsA<AForestElementResource>() || Actor->ActorHasTag(TEXT("Forest.ZoneProtected")))return false;
  TArray<UInstancedStaticMeshComponent*> Instances;Actor->GetComponents(Instances);if(!Instances.IsEmpty())return false;
  const FString Type=Actor->GetClass()->GetName();
  return !Type.Contains(TEXT("Landscape")) && !Type.Contains(TEXT("NavMesh")) && !Type.Contains(TEXT("PlayerStart"));
 }
}
void UForestWorldZones::Initialize(FSubsystemCollectionBase& Collection)
{Super::Initialize(Collection);}
bool UForestWorldZones::ActiveWorld() const
{return GetWorld() && GetWorld()->IsGameWorld() && GetWorld()->GetMapName().Contains(TEXT("DemoMap"));}
int32 UForestWorldZones::CurrentDay() const
{
 if(auto* GI=GetWorld()?GetWorld()->GetGameInstance():nullptr)
  if(auto* Daily=GI->GetSubsystem<UDailyMushroomSubsystem>())return Daily->GetCurrentDay();
 return 1;
}
bool UForestWorldZones::ReloadLayout()
{
 FForestZoneLayout NewLayout;FString Text;
 const FString Path=FPaths::ProjectConfigDir()/TEXT("ForestZones.json");
 if(!FFileHelper::LoadFileToString(Text,*Path))
 {UE_LOG(LogTemp,Warning,TEXT("Missing ForestZones.json; retaining previous layout."));return false;}
 {
  if(!FJsonObjectConverter::JsonObjectStringToUStruct(Text,&NewLayout,0,0) || NewLayout.SchemaVersion!=1 ||
    !FMath::IsFinite(NewLayout.HomeProtectionRadius) || NewLayout.HomeProtectionRadius<=0 ||
    !FMath::IsFinite(NewLayout.EntryHalfAngleDegrees) || NewLayout.EntryHalfAngleDegrees<10 || NewLayout.EntryHalfAngleDegrees>85 || NewLayout.HomeCenter.ContainsNaN())
  {UE_LOG(LogTemp,Warning,TEXT("Invalid ForestZones.json; keeping previous zone layout."));return false;}
  for(const auto& Override:NewLayout.PolygonOverrides)
  {
   if(Override.ZoneId.IsNone() || Override.Points.Num()<3)return false;
   for(auto P:Override.Points)if(P.ContainsNaN())return false;
  }
 }
 TSet<FName> Seen;
 for(const auto& Preset:NewLayout.VisualPresets)
 {
  if(!Preset.IsValid() || Seen.Contains(Preset.Id))return false;
  Seen.Add(Preset.Id);
 }
 for(const TCHAR* Kind:{TEXT("weakened"),TEXT("disturbed"),TEXT("inactive")})
 for(int32 Level=1;Level<=3;++Level)
 {
  FForestZoneVisualPreset Preset;
  const FName Key(*FString::Printf(TEXT("%s_s%d"),Kind,Level));
  if(!FForestZoneVisualPreset::Find(Key,NewLayout.VisualPresets,Preset) || Preset.GroundDamageSeverity!=Level)
  {UE_LOG(LogTemp,Warning,TEXT("Missing or inconsistent zone preset %s; retaining previous layout."),*Key.ToString());return false;}
 }
 ClearVisuals();
 NewLayout.ProtectedResourcesPerProductionRegion=FMath::Max(1,NewLayout.ProtectedResourcesPerProductionRegion);
 Layout=MoveTemp(NewLayout);
 if(!Save){Save=Cast<UForestWorldZoneSave>(UDialogueSessionStorage::Load(this,ZoneSlot,0));if(!Save)Save=NewObject<UForestWorldZoneSave>(this);}
 bLoaded=true;DiscoverZones();ReassignResources();
 ApplyControls();return true;
}
bool UForestWorldZones::DiscoverZones()
{
 if(!ActiveWorld())return false;
 TArray<AActor*> Anchors;
 for(TActorIterator<AActor> It(GetWorld());It;++It)
 {
  const auto Name=It->GetName();
  if(It->ActorHasTag(TEXT("Forest.Region.Fire")) || It->ActorHasTag(TEXT("Forest.Region.Wind")) || It->ActorHasTag(TEXT("Forest.Region.Water")) ||
   Name==TEXT("SM_RuneStone_01_WIP4") || Name==TEXT("SM_RuneStone_01_Fire") || Name==TEXT("SM_RuneStone_01_WIP5") || Name==TEXT("SM_RuneStone_01_Water") || Name==TEXT("SM_RuneStone_01_WIP_2") || Name==TEXT("SM_RuneStone_01_Wind"))Anchors.Add(*It);
 }
 const auto* Regions=GetWorld()->GetSubsystem<UForestElementRegions>();
 if(Anchors.IsEmpty() || !Regions)return false;
 Anchors.Sort([](const AActor& A,const AActor& B){return A.GetName()<B.GetName();});
 Zones.Reset();FForestWorldZone Home;Home.ZoneId=TEXT("home_safe");Home.Label=TEXT("小屋保护区");Home.Center=Layout.HomeCenter;Home.bProtected=true;Zones.Add(Home);
 for(auto* Anchor:Anchors)
 {
  const auto N=Anchor->GetName();
  const FString Root=Anchor->ActorHasTag(TEXT("Forest.Region.Fire")) || N==TEXT("SM_RuneStone_01_WIP4") || N==TEXT("SM_RuneStone_01_Fire")?TEXT("fire"):
   Anchor->ActorHasTag(TEXT("Forest.Region.Water")) || N==TEXT("SM_RuneStone_01_WIP5") || N==TEXT("SM_RuneStone_01_Water")?TEXT("water"):TEXT("wind");
  if(Zones.ContainsByPredicate([&](const auto& Z){return Z.ZoneId==ChildId(Root,0);}))continue;
  FVector2D Direction(Layout.HomeCenter-Anchor->GetActorLocation());Direction.Normalize();if(Direction.IsNearlyZero())Direction=FVector2D(1,0);
  for(int32 I=0;I<3;++I)
  {
   FForestWorldZone Z;Z.ZoneId=ChildId(Root,I);Z.ProductionAnchorId=Anchor->GetName();Z.Center=Anchor->GetActorLocation();Z.EntryDirection=Direction;Z.bProtected=I==0;
   Z.ProductionRadius=Root==TEXT("water")?Regions->WaterRadius:Root==TEXT("fire")?Regions->FireRadius:Regions->WindRadius;
   Z.Label=(Root==TEXT("fire")?TEXT("火区"):Root==TEXT("wind")?TEXT("风区"):TEXT("水区"))+FString(I==0?TEXT("入口保底区"):I==1?TEXT("采集区 A"):TEXT("采集区 B"));Zones.Add(Z);
  }
 }
 return Zones.Num()>=4;
}
FName UForestWorldZones::Locate(FVector P,const FString& AnchorId) const
{
 if(Zones.IsEmpty())return NAME_None;
 if(FVector::DistSquared2D(P,Layout.HomeCenter)<=FMath::Square(Layout.HomeProtectionRadius))return TEXT("home_safe");
 for(const auto& Polygon:Layout.PolygonOverrides)
 {
  const auto* Zone=Zones.FindByPredicate([&](const auto& Z){return Z.ZoneId==Polygon.ZoneId && (AnchorId.IsEmpty() || Z.ProductionAnchorId==AnchorId);});
  if(Zone && InPolygon(FVector2D(P),Polygon.Points))return Zone->ZoneId;
 }
 const FForestWorldZone* Best=nullptr;double Distance=TNumericLimits<double>::Max();
 for(const auto& Z:Zones)if(Z.bProtected && !Z.ProductionAnchorId.IsEmpty() && (AnchorId.IsEmpty() || Z.ProductionAnchorId==AnchorId))
 {
  const double D=FVector::DistSquared2D(P,Z.Center);
  if(!ForestZonePolicy::WithinProduction(D,Z.ProductionRadius))continue;
  if(D<Distance || (D==Distance && Best && Z.ZoneId.LexicalLess(Best->ZoneId))){Best=&Z;Distance=D;}
 }
 if(!Best)return NAME_None;
 const FVector2D Delta(P-Best->Center),F=Best->EntryDirection;
 const auto Part=ForestZonePolicy::Classify(FVector2D::DotProduct(Delta,F),F.X*Delta.Y-F.Y*Delta.X,FMath::Cos(FMath::DegreesToRadians(Layout.EntryHalfAngleDegrees)));
 // DiscoverZones appends entry, A and B together. Avoid building names per mask texel.
 const int32 Offset=Part==ForestZonePolicy::Part::Entry?0:Part==ForestZonePolicy::Part::A?1:2;
 const int32 Index=int32(Best-Zones.GetData())+Offset;
 if(Zones.IsValidIndex(Index) && Zones[Index].ProductionAnchorId==Best->ProductionAnchorId)return Zones[Index].ZoneId;
 FString Root=Best->ZoneId.ToString();Root.RemoveFromEnd(TEXT("_entry_safe"));
 return ChildId(Root,Part==ForestZonePolicy::Part::Entry?0:Part==ForestZonePolicy::Part::A?1:2);
}
FName UForestWorldZones::GetZoneAtLocation(FVector P) const{return Locate(P);}
FName UForestWorldZones::GetActorZone(AActor* Actor) const{return IsValid(Actor)?Locate(Actor->GetActorLocation()):NAME_None;}
FForestZoneState UForestWorldZones::GetZoneState(FName Id,int32 Day) const
{
 FForestZoneState Result;
 const auto* Zone=Zones.FindByPredicate([&](const auto& Z){return Z.ZoneId==Id;});if(!Zone)return Result;
 if(Day<=0)Day=CurrentDay();
 for(const auto& Row:Layout.Controls)if(Row.bEnabled && Row.ZoneId==Id && Row.TargetDay==Day)Result=Row.State;
 if(Save)for(const auto& Row:Save->Controls)if(Row.bEnabled && Row.ZoneId==Id && Row.TargetDay==Day)Result=Row.State;
 // Resolve pre-merge control rows before choosing fog, ground, plant or resource visuals.
 const auto Migrate=[](FName Key)->FName
 {
  if(Key==TEXT("overgrown"))return TEXT("weakened");
  if(Key==TEXT("overgrown_s1"))return TEXT("weakened_s1");
  if(Key==TEXT("overgrown_s2"))return TEXT("weakened_s2");
  if(Key==TEXT("overgrown_s3"))return TEXT("weakened_s3");
  return Key;
 };
 Result.StateId=Migrate(Result.StateId);
 Result.MapStateId=Migrate(Result.MapStateId);
 // Defensive normalization also covers hand-edited config or old save values.
 Result.ResourceAvailabilityScale=FMath::IsFinite(Result.ResourceAvailabilityScale)?FMath::Clamp(Result.ResourceAvailabilityScale,0.f,1.f):1.f;
 Result.MaxAvailableResources=FMath::Max(-1,Result.MaxAvailableResources);
 if(Zone->bProtected){Result.ResourceAvailabilityScale=1;Result.MaxAvailableResources=-1;Result.bHarvestEnabled=true;Result.bHideTaggedActors=false;Result.bDisableTaggedActorCollision=false;}
 return Result;
}
bool UForestWorldZones::SetZoneState(FName Id,const FForestZoneState& State,int32 Day)
{
 if(!ActiveWorld())return false;if(!bLoaded && !ReloadLayout())return false;
 const auto* Z=Zones.FindByPredicate([&](const auto& X){return X.ZoneId==Id;});
 if(!Z || !Save || !FMath::IsFinite(State.ResourceAvailabilityScale) || Day<0)return false;
 if(Z->bProtected && (State.ResourceAvailabilityScale<1 || State.MaxAvailableResources>=0 || !State.bHarvestEnabled || State.bHideTaggedActors || State.bDisableTaggedActorCollision))return false;
 if(Day==0)Day=CurrentDay();if(Day<CurrentDay())return false;
 FForestZoneState Normalized=State;Normalized.ResourceAvailabilityScale=FMath::Clamp(State.ResourceAvailabilityScale,0.f,1.f);Normalized.MaxAvailableResources=FMath::Max(-1,State.MaxAvailableResources);
 if(Save->Controls.ContainsByPredicate([&](const auto& R){return R.ZoneId==Id && R.TargetDay==Day && R.bEnabled && SameState(R.State,Normalized);}))return true;
 const auto Before=Save->Controls;Save->Controls.RemoveAll([&](const auto& R){return R.ZoneId==Id && R.TargetDay==Day;});
 FForestZoneControlRow Row;Row.ZoneId=Id;Row.TargetDay=Day;Row.bEnabled=true;Row.State=State;Row.State.ResourceAvailabilityScale=FMath::Clamp(State.ResourceAvailabilityScale,0.f,1.f);Row.State.MaxAvailableResources=FMath::Max(-1,State.MaxAvailableResources);Save->Controls.Add(Row);
 if(!UDialogueSessionStorage::Save(this,Save,ZoneSlot,0)){Save->Controls=Before;return false;}
 if(Day==CurrentDay()){AppliedVisualIds.Remove(Id);EnvironmentSignature.Reset();ApplyControls();OnZoneStateChanged.Broadcast(Id,GetZoneState(Id));}return true;
}
bool UForestWorldZones::ResetZone(FName Id,int32 Day){return SetZoneState(Id,FForestZoneState(),Day);}
void UForestWorldZones::BeginResourceDay(int32 Day)
{
 ResourceDay=Day;Resources.Reset();ZoneOrdinals.Reset();Growing.Reset();
 HarvestPatches.Reset();AppliedVisualIds.Reset();EnvironmentSignature.Reset();
}
void UForestWorldZones::RegisterResource(AForestElementResource* R,const FString& AnchorId,int32 Ordinal)
{
 if(!IsValid(R))return;if(!bLoaded)ReloadLayout();if(Zones.Num()<10)DiscoverZones();
 R->ProductionAnchorId=AnchorId;R->ProductionOrdinal=Ordinal;R->ZoneId=Locate(R->RestLocation,AnchorId);
 R->ZoneOrdinal=ZoneOrdinals.FindOrAdd(R->ZoneId)++;R->bZoneReserve=Ordinal<Layout.ProtectedResourcesPerProductionRegion;Resources.Add(R);
 // Never let a player consume a provisional roll while the zone is still being populated.
 Growing.Add(AnchorId);
 const auto S=GetZoneState(R->ZoneId);
 if(!R->bZoneReserve && (!S.bHarvestEnabled || S.ResourceAvailabilityScale<1 || S.MaxAvailableResources>=0))
  R->ApplyZoneAvailability(false,true);
}
void UForestWorldZones::FinishResourceRegion(const FString& AnchorId)
{
 if(!Growing.Remove(AnchorId))return;
 bool Refresh=false;
 for(const auto& Z:Zones)if(Z.ProductionAnchorId==AnchorId && !Z.bProtected)
 {
  const auto State=GetZoneState(Z.ZoneId);
  if(!State.MapStateId.IsNone() && State.MapStateId!=TEXT("normal"))Refresh=true;
  if(State.StateId!=TEXT("normal"))Refresh=true;
  AppliedVisualIds.Remove(Z.ZoneId);
 }
 if(Refresh)EnvironmentSignature.Reset();
 ApplyControls();
}
void UForestWorldZones::ReassignResources()
{
 ZoneOrdinals.Reset();
 for(const auto& Weak:Resources)if(auto* R=Weak.Get())
 {
  R->ZoneId=Locate(R->RestLocation,R->ProductionAnchorId);R->ZoneOrdinal=ZoneOrdinals.FindOrAdd(R->ZoneId)++;
  R->bZoneReserve=R->ProductionOrdinal<Layout.ProtectedResourcesPerProductionRegion;
 }
}
double UForestWorldZones::LocalDamage(FName Id,double X,double Y,int Severity) const
{
 if(Severity<=0)return 1;
 const double Base=ForestGroundPattern::Damage(X,Y,Severity);
 if(const auto* Patches=HarvestPatches.Find(Id))
 for(const auto& Patch:*Patches)
 {
  const double D2=FVector2D::DistSquared(Patch.Center,FVector2D(X,Y));
  if(D2<Patch.Radius*Patch.Radius)
   return ForestGroundPattern::AtHarvest(Base,D2,Patch.Radius,Patch.Spent);
 }
 return Base;
}
void UForestWorldZones::ApplyResources()
{
 HarvestPatches.Reset();
 if(ResourceDay!=CurrentDay())return;
 TMap<FName,TArray<AForestElementResource*>> Groups;
 for(const auto& Weak:Resources)if(auto* R=Weak.Get();R && !Growing.Contains(R->ProductionAnchorId))
  Groups.FindOrAdd(R->ZoneId).Add(R);
 for(auto& Pair:Groups)
 {
  const auto Id=Pair.Key;
  const auto* Z=Zones.FindByPredicate([&](const auto& V){return V.ZoneId==Id;});
  const auto State=GetZoneState(Id);
  FForestZoneVisualPreset P;
  const FName Visual=State.MapStateId.IsNone()?State.StateId:State.MapStateId;
  const bool Show=Z && !Z->bProtected && FForestZoneVisualPreset::Find(Visual,Layout.VisualPresets,P);
  P.ResolveRegionColor(Id);
  const bool Spatial=Show && P.GroundDamageSeverity>0;
  const bool FromReceipt=!State.SourceReceiptId.IsEmpty() && State.ResourceAvailabilityScale<1.f;
  TArray<AForestElementResource*> Eligible;
  TSet<AForestElementResource*> Survive;
  int32 Count=0;
  for(auto* R:Pair.Value)
  {
   if(R->bZoneReserve || (Z && Z->bProtected)){Survive.Add(R);continue;}
   if(State.MaxAvailableResources>=0 && R->ZoneOrdinal>=State.MaxAvailableResources)continue;
   if(FromReceipt){Eligible.Add(R);continue;}
   // Manual controls retain their stable per-ID filter, including visual previews.
   const bool Allowed=ForestZonePolicy::Available(false,State.bHarvestEnabled,State.ResourceAvailabilityScale,
       FCrc::StrCrc32(*R->ResourceId),R->ZoneOrdinal,State.MaxAvailableResources);
   if(!Spatial){if(Allowed)Survive.Add(R);continue;}
   Eligible.Add(R);Count+=Allowed?1:0;
  }
  // A small sector can pass every ID roll on every day. Use the receipt's ratio
  // once for that sector, then leave the healthiest sites available. Collected
  // entries still occupy their original slots so harvesting never rerolls neighbours.
  if(FromReceipt)Count=ForestZonePolicy::ReceiptQuota(Eligible.Num(),State.bHarvestEnabled,State.ResourceAvailabilityScale);
  // The eroded sector edge cannot carry a full visual patch. Keep it healthy first.
  const auto Edge=Z?SectorEdgeFor(Layout,*Z):ForestGroundPattern::SectorEdge{};
  const auto Risk=[&](const FVector& P)
  {
   if(!Z || Z->ProductionRadius<=0)return ForestGroundPattern::Field(P.X,P.Y);
   const auto Inside=[&](double X,double Y){return Locate(FVector(X,Y,P.Z))==Id;};
   const double Covered=ForestGroundPattern::Coverage(P.X,P.Y,Z->Center.X,Z->Center.Y,
     Z->ProductionRadius,2.*Z->ProductionRadius/256,Inside,Edge);
   return ForestGroundPattern::Field(P.X,P.Y)-(1-Covered)*2.;
  };
  Eligible.Sort([&](const AForestElementResource& A,const AForestElementResource& B)
  {
   const double X=Risk(A.RestLocation);
   const double Y=Risk(B.RestLocation);
   return X==Y?A.ResourceId<B.ResourceId:X<Y;
  });
  for(int32 I=0;I<Count;++I)Survive.Add(Eligible[I]);
  for(auto* R:Pair.Value)
  {
   const bool Available=Survive.Contains(R);
   if(Spatial)HarvestPatches.FindOrAdd(Id).Add({FVector2D(R->RestLocation),R->bWaterShell?146.:112.,!Available});
   R->ApplyZoneAvailability(Available,Show && P.bShowInactiveResources?false:State.bHideUnavailableResources);
   // Keep intact, collectable specimens in their authored materials. Gray means spent.
   R->ApplyZoneAppearance(Show && !R->bZoneReserve && (!Spatial || !Available)?&P:nullptr);
  }
 }
}
bool UForestWorldZones::HasActorControls() const
{
 for(const auto& Z:Zones){const auto S=GetZoneState(Z.ZoneId);if(S.bHideTaggedActors || S.bDisableTaggedActorCollision)return true;}return false;
}
void UForestWorldZones::RestoreActors()
{
 for(auto& Pair:ActorOriginals)if(auto* A=Pair.Value.Actor.Get()){A->SetActorHiddenInGame(Pair.Value.Hidden);A->SetActorEnableCollision(Pair.Value.Collision);}
 ActorOriginals.Reset();
}
void UForestWorldZones::ApplyControls()
{
 Resources.RemoveAll([](const auto& R){return !R.IsValid();});ApplyResources();
 ApplyVisuals();
 // No tagged actor scan or setter calls on the neutral path.
 if(!HasActorControls()){if(!ActorOriginals.IsEmpty())RestoreActors();return;}
 TSet<TWeakObjectPtr<AActor>> Active;
 for(TActorIterator<AActor> It(GetWorld());It;++It)if(SafeActor(*It) && It->ActorHasTag(TEXT("Forest.ZoneControlled")))
 {
  const auto State=GetZoneState(GetActorZone(*It));if(!State.bHideTaggedActors && !State.bDisableTaggedActorCollision)continue;
  const TWeakObjectPtr<AActor> Key(*It);Active.Add(Key);
  if(!ActorOriginals.Contains(Key)){FActorOriginal O;O.Actor=*It;O.Hidden=It->IsHidden();O.Collision=It->GetActorEnableCollision();ActorOriginals.Add(Key,O);}
  const auto& O=ActorOriginals[Key];It->SetActorHiddenInGame(O.Hidden || State.bHideTaggedActors);It->SetActorEnableCollision(O.Collision && !State.bDisableTaggedActorCollision);
 }
 for(auto It=ActorOriginals.CreateIterator();It;++It)if(!Active.Contains(It.Key()))
 {if(auto* A=It.Value().Actor.Get()){A->SetActorHiddenInGame(It.Value().Hidden);A->SetActorEnableCollision(It.Value().Collision);}It.RemoveCurrent();}
}
bool UForestWorldZones::SetActorZoneControlled(AActor* Actor,bool Controlled)
{
 if(!ActiveWorld() || !SafeActor(Actor))return false;
 if(Controlled)
 {
  const auto Id=GetActorZone(Actor);const auto* Zone=Zones.FindByPredicate([&](const auto& Z){return Z.ZoneId==Id;});if(!Zone || Zone->bProtected)return false;
  Actor->Tags.AddUnique(TEXT("Forest.ZoneControlled"));
 }
 else Actor->Tags.Remove(TEXT("Forest.ZoneControlled"));
 ApplyControls();return true;
}
void UForestWorldZones::Tick(float DT)
{
 if(!ActiveWorld())return;
 if(!bLoaded){ScanTime-=DT;if(ScanTime<=0){ScanTime=2.f;ReloadLayout();}return;}
 const int32 Day=CurrentDay();if(Day!=LastDay){LastDay=Day;ApplyControls();const auto Snapshot=Zones;for(const auto& Z:Snapshot)OnZoneStateChanged.Broadcast(Z.ZoneId,GetZoneState(Z.ZoneId));}
 ScanTime-=DT;if(ScanTime>0)return;ScanTime=2.f;
 if(Zones.Num()<10){const int32 Before=Zones.Num();if(DiscoverZones() && Zones.Num()!=Before){ReassignResources();ApplyControls();}}
 else if(HasActorControls())ApplyControls();
 else ApplyVisuals();
}
void UForestWorldZones::Deinitialize(){ClearVisuals();RestoreActors();Resources.Reset();Super::Deinitialize();}
TStatId UForestWorldZones::GetStatId() const{RETURN_QUICK_DECLARE_CYCLE_STAT(UForestWorldZones,STATGROUP_Tickables);}

void UForestWorldZones::ClearVisuals()
{
 for(auto& Pair:VisualActors)if(IsValid(Pair.Value))Pair.Value->Destroy();
 VisualActors.Reset();AppliedVisualIds.Reset();GroundRetryAt.Reset();
 if(IsValid(Environment))Environment->Destroy();Environment=nullptr;EnvironmentSignature.Reset();
}
void UForestWorldZones::ApplyVisuals()
{
 auto* RegionSystem=GetWorld()->GetSubsystem<UForestElementRegions>();
 if(!RegionSystem)return;
 for(const auto& Zone:Zones)
 {
  const auto State=GetZoneState(Zone.ZoneId);const FName Id=State.MapStateId.IsNone()?State.StateId:State.MapStateId;
  FForestZoneVisualPreset Preset;
  const bool Enabled=!Zone.bProtected && FForestZoneVisualPreset::Find(Id,Layout.VisualPresets,Preset);
  Preset.ResolveRegionColor(Zone.ZoneId);
  if(!Enabled)
  {
   if(auto* Existing=VisualActors.Find(Zone.ZoneId)){if(IsValid(*Existing))(*Existing)->Destroy();VisualActors.Remove(Zone.ZoneId);}
   AppliedVisualIds.Remove(Zone.ZoneId);GroundRetryAt.Remove(Zone.ZoneId);continue;
  }
  if(AppliedVisualIds.FindRef(Zone.ZoneId)==Id && IsValid(VisualActors.FindRef(Zone.ZoneId)) &&
     (!GroundRetryAt.Contains(Zone.ZoneId) || GroundRetryAt.FindRef(Zone.ZoneId)>FPlatformTime::Seconds()))continue;
  if(auto* Existing=VisualActors.Find(Zone.ZoneId)){if(IsValid(*Existing))(*Existing)->Destroy();VisualActors.Remove(Zone.ZoneId);}
  const bool Disturbed=Id.ToString().StartsWith(TEXT("disturbed"));
  const FString ZoneName=Zone.ZoneId.ToString();
  const float Radius=ZoneName.StartsWith(TEXT("water"))?RegionSystem->WaterRadius:ZoneName.StartsWith(TEXT("fire"))?RegionSystem->FireRadius:RegionSystem->WindRadius;
  TArray<FVector> Samples;
  // A bounded grid over the original production circle. No resource RNG or actor placement is modified.
  const float Step=Preset.FogRadius*1.6f;
  for(float X=-Radius;X<=Radius;X+=Step)for(float Y=-Radius;Y<=Radius;Y+=Step)
  {
   FVector P=Zone.Center+FVector(X,Y,0);if(FVector2D(X,Y).Size()+Preset.FogRadius>Radius)continue;
   bool Inside=true;
   for(int32 I=0;I<8;++I)
   {
    const float Angle=I*PI/4;const FVector Edge=P+FVector(FMath::Cos(Angle),FMath::Sin(Angle),0)*Preset.FogRadius;
    if(Locate(Edge)!=Zone.ZoneId){Inside=false;break;}
   }
   if(!Inside || Locate(P)!=Zone.ZoneId)continue;
   if(Preset.GroundDamageSeverity && LocalDamage(Zone.ZoneId,P.X,P.Y,Preset.GroundDamageSeverity)<.5)continue;
   TArray<FHitResult> Hits;FCollisionObjectQueryParams Objects;Objects.AddObjectTypesToQuery(ECC_WorldStatic);Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
   GetWorld()->LineTraceMultiByObjectType(Hits,P+FVector(0,0,20000),P-FVector(0,0,20000),Objects,FCollisionQueryParams(SCENE_QUERY_STAT(ZoneVisualSurface),true));
   Hits.Sort([](const auto& A,const auto& B){return A.ImpactPoint.Z>B.ImpactPoint.Z;});
   for(const auto& Hit:Hits)
   {
    auto* Actor=Hit.GetActor();auto* Mesh=Cast<UStaticMeshComponent>(Hit.GetComponent());
    if(!Actor || Actor->IsA<APawn>() || Actor->IsA<AForestElementResource>() || Hit.ImpactNormal.Z<.65f)continue;
    const bool Water=Mesh && (Mesh->ComponentHasTag(TEXT("ForestSwimSurface")) || Actor->ActorHasTag(TEXT("ForestSwimWater")));
    const FString Name=Mesh && Mesh->GetStaticMesh()?Mesh->GetStaticMesh()->GetName():FString();
    const bool Ground=Actor->GetClass()->GetName().Contains(TEXT("Landscape")) || (Mesh && Mesh->ComponentHasTag(TEXT("ForestResourceGround"))) ||
      Name.Contains(TEXT("Ground")) || Name.Contains(TEXT("Terrain")) || Name.Contains(TEXT("Cliff")) || Name.Contains(TEXT("Rock"));
    if(!Water && !Ground)continue;
    Samples.Add(Hit.ImpactPoint);break;
   }
  }
  // Stable spatial sampling spreads up to six patches instead of taking one edge of the grid.
  Samples.Sort([](const FVector& A,const FVector& B){return GetTypeHash(FIntPoint(FMath::RoundToInt(A.X),FMath::RoundToInt(A.Y)))<GetTypeHash(FIntPoint(FMath::RoundToInt(B.X),FMath::RoundToInt(B.Y)));});
  if(Samples.Num()>6)Samples.SetNum(6);
  auto* Visual=GetWorld()->SpawnActor<AForestZoneVisuals>();
  if(Visual)
  {
   Visual->Configure(Samples,Preset);
   if(Id.ToString().StartsWith(TEXT("lush_preview")) && Preset.PlantStrength>0 && !ZoneName.StartsWith(TEXT("water")))
   {
    // Flower clusters grow around unusable overripe mushrooms, never around healthy ones.
    TArray<FVector> Blooms;
    const int32 Limit=Preset.GroundDamageSeverity*8;
    if(const auto* Centers=HarvestPatches.Find(Zone.ZoneId))
    for(const auto& C:*Centers)
    {
     if(!C.Spent || Blooms.Num()>=Limit)continue;
     for(int32 I=0;I<2+Preset.GroundDamageSeverity && Blooms.Num()<Limit;++I)
     {
      const double Angle=I*2.399963+FMath::Fmod(C.Center.X,.9);
      const FVector P(C.Center.X+68*FMath::Cos(Angle),C.Center.Y+68*FMath::Sin(Angle),Zone.Center.Z);
      if(Locate(P)!=Zone.ZoneId || LocalDamage(Zone.ZoneId,P.X,P.Y,Preset.GroundDamageSeverity)<.5)continue;
      TArray<FHitResult> Hits;
      FCollisionObjectQueryParams Static;Static.AddObjectTypesToQuery(ECC_WorldStatic);
      GetWorld()->LineTraceMultiByObjectType(Hits,P+FVector(0,0,6000),P-FVector(0,0,12000),Static);
      for(const auto& Hit:Hits)
      {
       auto* Surface=Hit.GetActor();auto* M=Cast<UStaticMeshComponent>(Hit.GetComponent());
       if(!Surface || Hit.ImpactNormal.Z<.8 || Surface->ActorHasTag(TEXT("ForestSwimWater")))continue;
       if(Surface->GetClass()->GetName().Contains(TEXT("Landscape")) ||
          (M && M->GetStaticMesh() && (M->ComponentHasTag(TEXT("ForestResourceGround")) ||
           M->GetStaticMesh()->GetName().Contains(TEXT("Ground")) || M->GetStaticMesh()->GetName().Contains(TEXT("Terrain")))))
       {Blooms.Add(Hit.ImpactPoint);break;}
      }
     }
    }
    Visual->AddBlooms(Blooms);
   }
   bool GroundReady=false;
   constexpr int32 Resolution=256;
   auto MakeTexture=[](bool SRGB)
   {
    auto* T=UTexture2D::CreateTransient(Resolution,Resolution,PF_B8G8R8A8);
    if(T){T->SRGB=SRGB;T->NeverStream=true;T->Filter=TF_Bilinear;T->AddressX=TA_Clamp;T->AddressY=TA_Clamp;}
    return T;
   };
   auto* Color=MakeTexture(true);auto* Packed=MakeTexture(false);auto* Normal=MakeTexture(false);
   if(Color && Packed && Normal)
   {
    auto* Colors=static_cast<FColor*>(Color->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE));
    auto* Masks=static_cast<FColor*>(Packed->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE));
    auto* Normals=static_cast<FColor*>(Normal->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE));
    const bool Wet=Zone.ZoneId.ToString().StartsWith(TEXT("water"));
    const auto SectorEdge=SectorEdgeFor(Layout,Zone);
    for(int32 V=0;V<Resolution;++V)for(int32 U=0;U<Resolution;++U)
    {
     const auto P=ForestGroundPattern::WorldPoint((U+.5)/Resolution,(V+.5)/Resolution,Radius,Zone.Center.X,Zone.Center.Y);
     const auto Inside=[&](double X,double Y){return Locate(FVector(X,Y,Zone.Center.Z))==Zone.ZoneId;};
     const float Coverage=ForestGroundPattern::Coverage(P.X,P.Y,Zone.Center.X,Zone.Center.Y,Radius,2*Radius/Resolution,Inside,SectorEdge);
     const float Mottle=ForestGroundPattern::Mottle(P.X,P.Y,Disturbed);
     const auto Surface=ForestGroundPattern::Sample(P.X,P.Y,Preset.GroundDamageSeverity,Wet);
     const float Alpha=Coverage*LocalDamage(Zone.ZoneId,P.X,P.Y,Preset.GroundDamageSeverity);
     FLinearColor Tint=Preset.GroundColor*Mottle;Tint.A=Alpha;
     Colors[V*Resolution+U]=Tint.ToFColorSRGB();
     Masks[V*Resolution+U]=FColor(255,FMath::RoundToInt((Preset.GroundDamageSeverity>0?Surface.Roughness:.9)*255),0,FMath::RoundToInt(Alpha*255));
     const auto N=ForestGroundPattern::SurfaceNormal(P.X,P.Y,2*Radius/Resolution,Preset.GroundDamageSeverity,Wet);
     Normals[V*Resolution+U]=FColor(FMath::RoundToInt((N.X*.5+.5)*255),FMath::RoundToInt((N.Y*.5+.5)*255),FMath::RoundToInt((N.Z*.5+.5)*255),255);
    }
    Color->GetPlatformData()->Mips[0].BulkData.Unlock();Packed->GetPlatformData()->Mips[0].BulkData.Unlock();Normal->GetPlatformData()->Mips[0].BulkData.Unlock();
    Color->UpdateResource();Packed->UpdateResource();Normal->UpdateResource();
    GroundReady=Visual->ConfigureGround(Zone.Center,Radius,Color,Packed,Normal,Preset);
   }
   if(GroundReady)GroundRetryAt.Remove(Zone.ZoneId);
   else
   {
    if(!GroundRetryAt.Contains(Zone.ZoneId))UE_LOG(LogTemp,Warning,TEXT("Zone %s: ground unavailable for %s, will retry."),*ZoneName,*Id.ToString());
    GroundRetryAt.Add(Zone.ZoneId,FPlatformTime::Seconds()+30.);
   }
   VisualActors.Add(Zone.ZoneId,Visual);AppliedVisualIds.Add(Zone.ZoneId,Id);
  }
 }
 ApplyEnvironment();
}

void UForestWorldZones::ApplyEnvironment()
{
 auto* R=GetWorld()->GetSubsystem<UForestElementRegions>();if(!R)return;
 struct FArea {FName Id;FVector Center;float Radius;FForestZoneVisualPreset Preset;bool bWater;FLinearColor Plant;ForestGroundPattern::SectorEdge Edge;};
 TArray<FArea> Areas;FString Signature;FVector2D Min(MAX_dbl,MAX_dbl),Max(-MAX_dbl,-MAX_dbl);
 for(const auto& Z:Zones)
 {
  const auto S=GetZoneState(Z.ZoneId);FForestZoneVisualPreset P;
  const FName Id=S.MapStateId.IsNone()?S.StateId:S.MapStateId;
  if(Z.bProtected || !FForestZoneVisualPreset::Find(Id,Layout.VisualPresets,P) ||
   (P.PlantStrength==0 && P.FoliageWilt==0 && P.FoliageDensityLoss==0 && P.WaterTurbidity==0 && P.WaterAgitation==0))continue;
  const FString N=Z.ZoneId.ToString();const float Radius=N.StartsWith(TEXT("water"))?R->WaterRadius:N.StartsWith(TEXT("fire"))?R->FireRadius:R->WindRadius;
  const FString Type=Id.ToString();
  FLinearColor Plant(0,0,0,0);
  if(Type.StartsWith(TEXT("weakened")))Plant.R=P.PlantStrength;
  else if(Type.StartsWith(TEXT("lush_preview")))Plant.G=P.PlantStrength;
  else if(Type.StartsWith(TEXT("disturbed")))Plant.B=P.PlantStrength;
  else if(Type.StartsWith(TEXT("inactive")))Plant.A=P.PlantStrength;
  Areas.Add({Z.ZoneId,Z.Center,Radius,P,N.StartsWith(TEXT("water")),Plant,SectorEdgeFor(Layout,Z)});
  Min.X=FMath::Min(Min.X,Z.Center.X-Radius);Min.Y=FMath::Min(Min.Y,Z.Center.Y-Radius);
  Max.X=FMath::Max(Max.X,Z.Center.X+Radius);Max.Y=FMath::Max(Max.Y,Z.Center.Y+Radius);
  Signature+=N+Id.ToString()+Z.Center.ToString()+FString::Printf(TEXT("/%.3f/%.3f/%.3f/%.3f/%.3f;"),Radius,P.FoliageWilt,P.FoliageDensityLoss,P.WaterTurbidity,P.WaterAgitation);
 }
 if(Areas.IsEmpty())
 {if(IsValid(Environment))Environment->Destroy();Environment=nullptr;EnvironmentSignature.Reset();return;}
 if(EnvironmentSignature==Signature && IsValid(Environment)){Environment->BindLoadedMeshes();return;}
 constexpr int32 Size=1024;const double Span=FMath::Max(Max.X-Min.X,Max.Y-Min.Y)+4;
 Min-=FVector2D(2,2);
 auto* Texture=UTexture2D::CreateTransient(Size,Size,PF_B8G8R8A8);if(!Texture)return;
 Texture->SRGB=false;Texture->NeverStream=true;Texture->Filter=TF_Bilinear;Texture->AddressX=TA_Clamp;Texture->AddressY=TA_Clamp;
 auto* Plants=UTexture2D::CreateTransient(Size,Size,PF_B8G8R8A8);if(!Plants)return;
 Plants->SRGB=false;Plants->NeverStream=true;Plants->Filter=TF_Bilinear;Plants->AddressX=TA_Clamp;Plants->AddressY=TA_Clamp;
 auto* PlantPixels=static_cast<FColor*>(Plants->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE));
 FMemory::Memzero(PlantPixels,Size*Size*sizeof(FColor));
 auto* Pixels=static_cast<FColor*>(Texture->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE));
 for(int32 Y=0;Y<Size;++Y)for(int32 X=0;X<Size;++X)
 {
  const FVector P(Min.X+(X+.5)*Span/Size,Min.Y+(Y+.5)*Span/Size,0);FLinearColor Value(0,0,0,0);
  if(!Areas.ContainsByPredicate([&](const FArea& A){return FVector::DistSquared2D(P,A.Center)<=FMath::Square(A.Radius);}))
  {Pixels[Y*Size+X]=FColor(0,0,0,0);continue;}
  const FName Zone=Locate(P);
  for(const auto& A:Areas)if(A.Id==Zone)
  {
   const auto Inside=[&](double WX,double WY){return Locate(FVector(WX,WY,0))==A.Id;};
   const double C=ForestGroundPattern::Coverage(P.X,P.Y,A.Center.X,A.Center.Y,A.Radius,Span/Size,Inside,A.Edge);
   const double Damage=LocalDamage(A.Id,P.X,P.Y,A.Preset.GroundDamageSeverity);
   const float Strength=C*Damage;
   PlantPixels[Y*Size+X]=(A.Plant*float(Strength)).ToFColor(false);
   const auto Channels=ForestZonePolicy::Channels(A.bWater,Strength,A.Preset.FoliageWilt,A.Preset.FoliageDensityLoss,
    A.Preset.WaterTurbidity,A.Preset.WaterAgitation);
   Value=FLinearColor(Channels.Wilt,Channels.Loss,Channels.Turbidity,Channels.Agitation);break;
  }
  Pixels[Y*Size+X]=Value.ToFColor(false);
 }
 Plants->GetPlatformData()->Mips[0].BulkData.Unlock();Plants->UpdateResource();
 Texture->GetPlatformData()->Mips[0].BulkData.Unlock();Texture->UpdateResource();
 if(!IsValid(Environment))Environment=GetWorld()->SpawnActor<AForestZoneEnvironment>();
 if(Environment){Environment->Configure(Texture,FLinearColor(Min.X,Min.Y,Span,0),Plants);EnvironmentSignature=Signature;}
}

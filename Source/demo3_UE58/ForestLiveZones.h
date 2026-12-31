#pragma once
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "CoreMinimal.h"
#include "ForestAlchemy.h"
#include "ForestElementRegions.h"
#include "ForestGroundPattern.h"
#include "ForestWorldZones.h"
#include "ForestZoneEnvironment.h"
#include "ForestZonePolicy.h"
#include "ForestZoneVisuals.h"
#include "DailyMushroomSubsystem.h"
#include "Components/StaticMeshComponent.h"
#include "Components/DecalComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"

// Game-thread observation only. No world tick, spawn, save, terrain query,
// RNG advancement, material change or interaction. Report owned by the caller.
struct ForestLiveZones
{
 using FRows=TArray<TSharedPtr<FJsonValue>>;
 using FJson=TSharedPtr<FJsonObject>;
 static bool Ready(UWorld* World,int32 Day)
 {
  if(!IsInGameThread() || !IsValid(World) || !World->IsGameWorld())return false;
  const auto* R=World->GetSubsystem<UForestElementRegions>();
  const auto* Z=World->GetSubsystem<UForestWorldZones>();
  // Completion, not a hardcoded count: genuine placement shortfalls must be reported.
  return R && Z && R->bInitialized && R->CurrentDay==Day && R->Regions.Num()>=3 &&
   R->BuildRegion>=R->Regions.Num() && Z->bLoaded && Z->ResourceDay==Day &&
   Z->CurrentDay()==Day && Z->LastDay==Day && Z->Growing.IsEmpty();
 }
private:
 struct FCounts
 {
  int32 Placed=0,Protected=0,Eligible=0,Expected=0,Available=0,Collected=0,Usable=0;
  void Add(const FCounts& B)
  {
   Placed+=B.Placed;Protected+=B.Protected;Eligible+=B.Eligible;Expected+=B.Expected;
   Available+=B.Available;Collected+=B.Collected;Usable+=B.Usable;
  }
  void Write(const FJson& Out)const
  {
   Out->SetNumberField(TEXT("placed"),Placed);Out->SetNumberField(TEXT("protected"),Protected);
   Out->SetNumberField(TEXT("eligible"),Eligible);Out->SetNumberField(TEXT("expected_available"),Expected);
   Out->SetNumberField(TEXT("available"),Available);Out->SetNumberField(TEXT("collected"),Collected);
   Out->SetNumberField(TEXT("usable"),Usable);Out->SetNumberField(TEXT("expected_loss"),Placed-Expected);
   Out->SetNumberField(TEXT("actual_loss"),Placed-Available);
  }
 };
 // Snapshot the actual CPU mip once per texture. Never trigger a stream-in or GPU readback.
 struct FMask
 {
  TArray<FColor> Pixels;
  double X=0,Y=0,Span=0;
  int32 Side=0;
  bool Load(UTexture2D* Texture,double MinX,double MinY,double Extent)
  {
   if(!IsValid(Texture) || Extent<=0 || Texture->GetPixelFormat()!=PF_B8G8R8A8)return false;
   auto* Data=Texture->GetPlatformData();if(!Data || !Data->Mips.Num())return false;
   auto& Mip=Data->Mips[0];auto& Bulk=Mip.BulkData;
   if(Mip.SizeX<=0 || Mip.SizeX>4096 || Mip.SizeX!=Mip.SizeY || Bulk.IsLocked() ||
      !Bulk.IsBulkDataLoaded() || Bulk.GetBulkDataSize()!=int64(Mip.SizeX)*Mip.SizeY*int64(sizeof(FColor)))return false;
   const auto* Src=static_cast<const FColor*>(Bulk.LockReadOnly());
   if(Src)Pixels.Append(Src,Mip.SizeX*Mip.SizeY);
   Bulk.Unlock();
   if(Pixels.IsEmpty())return false;
   X=MinX;Y=MinY;Span=Extent;Side=Mip.SizeX;return true;
  }
  FColor Sample(const FVector& P,FVector& Texel)const
  {
   if(!Side)return FColor(0,0,0,0);
   const double Step=Span/Side;
   const int32 I=FMath::FloorToInt((P.X-X)/Step),J=FMath::FloorToInt((P.Y-Y)/Step);
   if(I<0 || J<0 || I>=Side || J>=Side)return FColor(0,0,0,0);
   Texel=FVector(X+(I+.5)*Step,Y+(J+.5)*Step,0);
   return Pixels[J*Side+I];
  }
 };
 static void Note(FRows& Rows,const FString& Message){Rows.Add(MakeShared<FJsonValueString>(Message));}
 static void Append(FRows& Rows,const FJson& Data){Rows.Add(MakeShared<FJsonValueObject>(Data));}
public:
 static FJson Capture(UWorld* World,int32 Day,const FString& Phase)
 {
  FJson Report=MakeShared<FJsonObject>();
  FRows Errors,Warnings,ZoneRows,RegionRows,SiteRows;
  const bool Complete=Ready(World,Day);
  Report->SetNumberField(TEXT("day"),Day);Report->SetStringField(TEXT("phase"),Phase);
  Report->SetBoolField(TEXT("ready"),Complete);
  auto Finish=[&]()
  {
   Report->SetArrayField(TEXT("regions"),RegionRows);Report->SetArrayField(TEXT("zones"),ZoneRows);
   Report->SetArrayField(TEXT("sites"),SiteRows);Report->SetArrayField(TEXT("warnings"),Warnings);
   Report->SetArrayField(TEXT("errors"),Errors);Report->SetBoolField(TEXT("passed"),Errors.IsEmpty());return Report;
  };
  if(!Complete){Note(Errors,TEXT("Resource generation or control application has not completed for this day."));return Finish();}
  const auto* R=World->GetSubsystem<UForestElementRegions>();
  const auto* Z=World->GetSubsystem<UForestWorldZones>();
  const auto* Alchemy=World->GetSubsystem<UForestAlchemy>();
  const auto* Daily=World->GetGameInstance()?World->GetGameInstance()->GetSubsystem<UDailyMushroomSubsystem>():nullptr;
  if(!Alchemy || !Daily || !R->HarvestSave){Note(Errors,TEXT("Daily tables, brew records or harvest ledger unavailable."));return Finish();}
  Report->SetStringField(TEXT("map"),World->GetMapName());
  const auto Records=Alchemy->GetBrewRecords();
  TMap<FName,TArray<AForestElementResource*>> Groups;
  TSet<FString> Seen;
  int32 Live=0;
  for(TActorIterator<AForestElementResource> It(World);It;++It)
  {
   auto* Item=*It;if(!IsValid(Item))continue;
   ++Live;const auto& Key=Item->ResourceId;
   if(Key.IsEmpty() || Seen.Contains(Key))Note(Errors,TEXT("Duplicate or empty id: ")+Key);
   Seen.Add(Key);
   if(!R->Resources.Contains(Item) || !Z->Resources.ContainsByPredicate([&](const auto& Weak){return Weak.Get()==Item;}))
    Note(Errors,TEXT("Unregistered resource: ")+Key);
   if(Z->GetZoneAtLocation(Item->RestLocation)!=Item->ZoneId || Item->ZoneId.IsNone())Note(Errors,TEXT("Zone disagreement: ")+Key);
   Groups.FindOrAdd(Item->ZoneId).Add(Item);
  }
  Report->SetNumberField(TEXT("live_actors"),Live);
  if(!Live || Live!=R->Resources.Num() || Live!=Z->Resources.Num())Note(Errors,TEXT("Live actor and registration counts differ or are empty."));
  FMask Plants;
  auto* Env=Z->Environment.Get();
  const bool HasPlants=IsValid(Env) && Plants.Load(Env->PlantField.Get(),Env->Bounds.R,Env->Bounds.G,Env->Bounds.B);
  Report->SetBoolField(TEXT("plant_atlas_readable"),HasPlants);
  Report->SetNumberField(TEXT("environment_material_slots"),IsValid(Env)?Env->Slots.Num():0);
  TMap<FString,FCounts> Regional;
  FCounts Total;
  int32 SpatialZones=0;
  for(const auto& Zone:Z->Zones)
  {
   const auto Id=Zone.ZoneId;const FString Name=Id.ToString();
   const auto State=Z->GetZoneState(Id,Day);
   const FName Visual=State.MapStateId.IsNone()?State.StateId:State.MapStateId;
   FForestZoneVisualPreset Preset;
   const bool Show=!Zone.bProtected && FForestZoneVisualPreset::Find(Visual,Z->Layout.VisualPresets,Preset);
   const bool Spatial=Show && Preset.GroundDamageSeverity>0;
   const bool B=Name.EndsWith(TEXT("_gather_b"));
   const bool Sector=B || Name.EndsWith(TEXT("_gather_a"));
   FString Root=Name;Root.RemoveFromEnd(B?TEXT("_gather_b"):TEXT("_gather_a"));
   const FForestBrewRecord* Prior=nullptr;
   if(Sector)for(const auto& Record:Records)
    if(Record.Day<Day && Record.WorldOutcome.Revision && Record.WorldOutcome.Region==FName(*Root) &&
       (!Prior || Prior->Day<Record.Day))Prior=&Record;
   FJson Row=MakeShared<FJsonObject>();Row->SetStringField(TEXT("zone"),Name);
   Row->SetStringField(TEXT("anchor"),Zone.ProductionAnchorId);Row->SetStringField(TEXT("visual"),Visual.ToString());
   Row->SetStringField(TEXT("receipt"),State.SourceReceiptId);Row->SetNumberField(TEXT("ratio"),State.ResourceAvailabilityScale);
   Row->SetNumberField(TEXT("cap"),State.MaxAvailableResources);Row->SetBoolField(TEXT("enabled"),State.bHarvestEnabled);
   Row->SetBoolField(TEXT("protected_zone"),Zone.bProtected);
   if(Prior)
   {
    const auto& O=Prior->WorldOutcome;
    const float Ratio=B?O.AvailabilityB:O.AvailabilityA;
    const int32 Severity=ForestOutcomePolicy::SectorSeverity(O.NextState,B);
    FString Family=O.Visual.ToString();if(Family==TEXT("overgrown"))Family=TEXT("weakened");
    const FName ExpectedVisual=Severity?FName(*FString::Printf(TEXT("%s_s%d"),*Family,Severity)):FName(TEXT("normal"));
    Row->SetNumberField(TEXT("source_day"),Prior->Day);Row->SetStringField(TEXT("expected_receipt"),Prior->ReceiptId);
    Row->SetNumberField(TEXT("receipt_ratio"),Ratio);Row->SetNumberField(TEXT("state"),O.NextState);
    Row->SetStringField(TEXT("expected_visual"),ExpectedVisual.ToString());
    if(Prior->ReceiptId.IsEmpty() || Prior->ReceiptId!=State.SourceReceiptId || !FMath::IsNearlyEqual(Ratio,State.ResourceAvailabilityScale) ||
       !State.bHarvestEnabled || State.MaxAvailableResources>=0 || Visual!=ExpectedVisual || (Severity>0 && !Spatial))
     Note(Errors,Name+TEXT(": controls disagree with latest preceding receipt"));
   }
   else if(!State.SourceReceiptId.IsEmpty() || (Day>1 && Sector))Note(Errors,Name+TEXT(": no matching preceding receipt"));
   if(Zone.bProtected && (!State.bHarvestEnabled || State.ResourceAvailabilityScale<1 || State.MaxAvailableResources>=0))
    Note(Errors,Name+TEXT(": protected zone has restrictive controls"));
   const bool Receipt=!State.SourceReceiptId.IsEmpty() && State.ResourceAvailabilityScale<1.f;
   Row->SetStringField(TEXT("quota_mode"),Zone.bProtected?TEXT("protected"):Receipt?TEXT("receipt"):TEXT("id_filter"));
   FMask Ground;
   const double Radius=Zone.ProductionRadius;
   const auto Edge=Z->Layout.PolygonOverrides.IsEmpty()?
    ForestGroundPattern::SectorEdge(Zone.EntryDirection.X,Zone.EntryDirection.Y,Z->Layout.EntryHalfAngleDegrees):ForestGroundPattern::SectorEdge();
   auto Coverage=[&](const FVector& P,double Step)
   {
    const auto Inside=[&](double X,double Y){return Z->GetZoneAtLocation(FVector(X,Y,0))==Id;};
    return ForestGroundPattern::Coverage(P.X,P.Y,Zone.Center.X,Zone.Center.Y,Radius,Step,Inside,Edge);
   };
   if(Spatial)
   {
    ++SpatialZones;
    const auto* V=Z->VisualActors.FindRef(Id).Get();
    const bool Bound=IsValid(V) && IsValid(V->Ground.Get()) && V->Ground->IsVisible() &&
      IsValid(V->GroundInstance.Get()) && V->Ground->GetDecalMaterial()==V->GroundInstance.Get();
    const bool Read=Bound && Ground.Load(V->GroundPackedMask.Get(),Zone.Center.X-Radius,Zone.Center.Y-Radius,2.*Radius);
    Row->SetBoolField(TEXT("ground_bound"),Bound);Row->SetBoolField(TEXT("ground_readable"),Read);
    if(!Read || !HasPlants)Note(Errors,Name+TEXT(": active ground or plant mask unavailable"));
    Row->SetNumberField(TEXT("plant_strength"),Preset.PlantStrength);
   }
   auto& Members=Groups.FindOrAdd(Id);
   Members.Sort([](const AForestElementResource& L,const AForestElementResource& H){return L.ResourceId<H.ResourceId;});
   FCounts Counts;Counts.Placed=Members.Num();
   TSet<FString> Expected;
   TArray<AForestElementResource*> Candidates;
   TMap<FString,double> Risks;
   int32 ManualPass=0;
   for(auto* Item:Members)
   {
    const auto& Key=Item->ResourceId;
    if(Item->bZoneReserve!=(Item->ProductionOrdinal<Z->Layout.ProtectedResourcesPerProductionRegion))
     Note(Errors,Key+TEXT(": wrong reserve flag"));
    if(Zone.bProtected || Item->bZoneReserve){++Counts.Protected;Expected.Add(Key);continue;}
    if(State.MaxAvailableResources>=0 && Item->ZoneOrdinal>=State.MaxAvailableResources)continue;
    ++Counts.Eligible;
    const bool Pass=ForestZonePolicy::Available(false,State.bHarvestEnabled,State.ResourceAvailabilityScale,
       FCrc::StrCrc32(*Key),Item->ZoneOrdinal,State.MaxAvailableResources);
    ManualPass+=Pass;
    if(!Spatial && !Receipt){if(Pass)Expected.Add(Key);continue;}
    const auto& P=Item->RestLocation;
    const double Covered=Radius>0?Coverage(P,2.*Radius/256.):1.;
    Risks.Add(Key,ForestGroundPattern::Field(P.X,P.Y)-2.*(1.-Covered));Candidates.Add(Item);
   }
   if(Spatial || Receipt)
   {
    const int32 Keep=Receipt?ForestZonePolicy::ReceiptQuota(Counts.Eligible,State.bHarvestEnabled,State.ResourceAvailabilityScale):ManualPass;
    Candidates.Sort([&](const AForestElementResource& L,const AForestElementResource& H)
    {
     const double A=Risks.FindRef(L.ResourceId),BValue=Risks.FindRef(H.ResourceId);
     return A==BValue?L.ResourceId<H.ResourceId:A<BValue;
    });
    for(int32 Index=0;Index<Keep && Index<Candidates.Num();++Index)Expected.Add(Candidates[Index]->ResourceId);
   }
   Counts.Expected=Expected.Num();
   if(Ground.Side)
   {
    // Even a correctly protected site could be painted by a neighbouring decal.
    for(const auto& Other:Groups)if(Other.Key!=Id)for(auto* Item:Other.Value)
    {
     FVector Texel=FVector::ZeroVector;
     if(Ground.Sample(Item->RestLocation,Texel).A>1)Note(Errors,Name+TEXT(": decal crossed zone at ")+Item->ResourceId);
    }
   }
   for(auto* Item:Members)
   {
    const auto& Key=Item->ResourceId;const auto& P=Item->RestLocation;
    const bool Free=Item->bZoneAvailable,Collected=Item->bCollected,ShouldLive=Expected.Contains(Key);
    const bool Hide=Show && Preset.bShowInactiveResources?false:State.bHideUnavailableResources;
    const auto Presentation=ForestZonePolicy::ResourcePresentation(Collected,ShouldLive,Hide,Item->bWaterShell);
    FDailyMushroomCardRow DailyRow;
    const bool ValueOK=Daily->GetDailyRegionalResource(Key,Item->Element,DailyRow) && DailyRow.Day==Day &&
     Item->ValueDay==Day && Item->PipValue>0 && Item->PipValue==DailyRow.PipValue;
    const bool Saved=R->HarvestSave->Collected.Contains(R->CollectionKey(Item));
    const bool Usable=ValueOK && Free && !Collected && !Item->IsHidden() && Item->GetActorEnableCollision();
    if(!ValueOK || Collected!=Saved || Item->bWaterShell!=(Item->Element==EAlchemyElement::Water) ||
       (!Zone.ProductionAnchorId.IsEmpty() && Zone.ProductionAnchorId!=Item->ProductionAnchorId))
     Note(Errors,Key+TEXT(": day, value, element, collection ledger or anchor mismatch"));
    if(ShouldLive!=Free || Presentation.Hidden!=Item->IsHidden() || Presentation.Collision!=Item->GetActorEnableCollision() ||
       Presentation.Tick!=Item->IsActorTickEnabled())Note(Errors,Key+TEXT(": availability or actor presentation mismatch"));
    Counts.Available+=Free;Counts.Collected+=Collected;Counts.Usable+=Usable;
    FJson S=MakeShared<FJsonObject>();S->SetStringField(TEXT("id"),Key);S->SetStringField(TEXT("zone"),Name);
    S->SetNumberField(TEXT("x"),P.X);S->SetNumberField(TEXT("y"),P.Y);S->SetNumberField(TEXT("z"),P.Z);
    S->SetNumberField(TEXT("ordinal"),Item->ProductionOrdinal);S->SetNumberField(TEXT("zone_ordinal"),Item->ZoneOrdinal);
    S->SetBoolField(TEXT("reserve"),Item->bZoneReserve);S->SetBoolField(TEXT("shell"),Item->bWaterShell);
    S->SetNumberField(TEXT("pip"),Item->PipValue);S->SetNumberField(TEXT("value_day"),Item->ValueDay);
    S->SetNumberField(TEXT("expected_pip"),DailyRow.PipValue);
    S->SetBoolField(TEXT("expected"),ShouldLive);S->SetBoolField(TEXT("available"),Free);
    S->SetBoolField(TEXT("collected"),Collected);S->SetBoolField(TEXT("usable"),Usable);
    S->SetBoolField(TEXT("hidden"),Item->IsHidden());S->SetBoolField(TEXT("collision"),Item->GetActorEnableCollision());
    S->SetBoolField(TEXT("tick"),Item->IsActorTickEnabled());
    if(const double* Risk=Risks.Find(Key))S->SetNumberField(TEXT("risk"),*Risk);
    FVector PT=FVector::ZeroVector,GT=FVector::ZeroVector;
    const FColor Plant=Plants.Sample(P,PT);
    const int32 PlantSum=int32(Plant.R)+Plant.G+Plant.B+Plant.A;
    if(HasPlants)S->SetNumberField(TEXT("plant_byte"),PlantSum);
    if(Spatial)
    {
     const int32 Alpha=Ground.Sample(P,GT).A;
     const int32 Channel=Visual.ToString().StartsWith(TEXT("weakened"))?Plant.R:
      Visual.ToString().StartsWith(TEXT("disturbed"))?Plant.B:Visual.ToString().StartsWith(TEXT("inactive"))?Plant.A:Plant.G;
     const double GC=Ground.Side?Coverage(GT,Ground.Span/Ground.Side):0.;
     const double PC=Plants.Side?Coverage(PT,Plants.Span/Plants.Side):0.;
     const int32 TargetG=ShouldLive?0:FMath::RoundToInt(255.*GC);
     const int32 TargetP=ShouldLive?0:FMath::RoundToInt(255.*PC*Preset.PlantStrength);
     S->SetNumberField(TEXT("ground_byte"),Alpha);S->SetNumberField(TEXT("expected_ground_byte"),TargetG);
     S->SetNumberField(TEXT("expected_plant_byte"),TargetP);S->SetNumberField(TEXT("ground_coverage"),GC);
     S->SetNumberField(TEXT("local_damage"),Z->LocalDamage(Id,P.X,P.Y,Preset.GroundDamageSeverity));
     if(Ground.Side && HasPlants && (FMath::Abs(Alpha-TargetG)>2 || FMath::Abs(Channel-TargetP)>2 || Channel!=PlantSum))
      Note(Errors,Key+TEXT(": ground or plant pixel disagrees with availability and edge coverage"));
     if(!ShouldLive && (!TargetG || !TargetP))Note(Warnings,Key+TEXT(": spent site inside eroded boundary"));
    }
    else if(HasPlants && PlantSum>1)Note(Errors,Key+TEXT(": plant mask leaked into a neutral or protected area"));
    Append(SiteRows,S);
   }
   Counts.Write(Row);Append(ZoneRows,Row);
   Regional.FindOrAdd(Zone.ProductionAnchorId).Add(Counts);Total.Add(Counts);
   if(Counts.Expected!=Counts.Available)Note(Errors,Name+TEXT(": quota mismatch"));
  }
  if(SpatialZones==0 && IsValid(Env))Note(Errors,TEXT("Environment retained after all zones recovered."));
  if(SpatialZones>0 && IsValid(Env) && Env->Slots.IsEmpty())Note(Errors,TEXT("No loaded materials bound to the live environment atlas."));
  if(SiteRows.Num()!=Live || Z->Zones.Num()!=10)Note(Errors,TEXT("Incomplete region or resource membership."));
  for(const auto& Region:R->Regions)
  {
   const bool Wet=Region.Element==EAlchemyElement::Water;
   const int32 Goal=FMath::Clamp(Wet?R->ShellsPerRegion:R->MushroomsPerRegion,1,Wet?100:150);
   const FCounts Counts=Regional.FindRef(Region.AnchorId);
   FJson RegionRow=MakeShared<FJsonObject>();Counts.Write(RegionRow);
   RegionRow->SetStringField(TEXT("anchor"),Region.AnchorId);
   RegionRow->SetStringField(TEXT("region"),Wet?TEXT("water"):Region.Element==EAlchemyElement::Fire?TEXT("fire"):TEXT("wind"));
   RegionRow->SetNumberField(TEXT("placement_goal"),Goal);
   RegionRow->SetNumberField(TEXT("placement_shortfall"),Goal-Counts.Placed);
   if(Counts.Placed!=Goal)Note(Errors,Region.AnchorId+TEXT(": generated count differs from configured placement goal"));
   Append(RegionRows,RegionRow);
  }
  Total.Write(Report);Report->SetNumberField(TEXT("spatial_zones"),SpatialZones);
  return Finish();
 }
};
#endif

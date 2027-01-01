#include "ForestElementRegions.h"
#include "DailyResourceValuePolicy.h"
#include "ForestLanguage.h"
#include "DialogueSessionStorage.h"
#include "ForestWorldZones.h"
#include "ForestZonePolicy.h"
#include "ForestHarvestMagic.h"
#include "ForestIsometricPlayer.h"
#include "DailyMushroomSubsystem.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture.h"
#include "Misc/PackageName.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
 const TCHAR* HarvestSlot=TEXT("ForestRegionalHarvests");
 bool IsWaterMesh(const UStaticMeshComponent* Mesh)
 {
  if(Mesh->ComponentHasTag(TEXT("ForestSwimSurface")))return true;
  if(!Mesh->GetOwner()->ActorHasTag(TEXT("ForestSwimWater")))return false;
  for(int32 I=0;I<Mesh->GetNumMaterials();++I)
   if(const auto* Mat=Mesh->GetMaterial(I);Mat && (Mat->GetPathName().Contains(TEXT("/Water/")) || (Mat->GetMaterial() && Mat->GetMaterial()->GetPathName().Contains(TEXT("/Water/")))))return true;
  return false;
 }
 bool IsNaturalGround(const FHitResult& Hit)
 {
  if(!Hit.GetActor() || Hit.ImpactNormal.Z<.75f)return false;
  if(Hit.GetActor()->GetClass()->GetName().Contains(TEXT("Landscape")))return true;
  const auto* Mesh=Cast<UStaticMeshComponent>(Hit.GetComponent());
  if(!Mesh || !Mesh->GetStaticMesh())return false;
  if(Mesh->ComponentHasTag(TEXT("ForestResourceGround")))return true;
  const FString Name=Mesh->GetStaticMesh()->GetName();
  return Name.Contains(TEXT("Ground")) || Name.Contains(TEXT("Terrain")) || Name.Contains(TEXT("Cliff")) || Name.Contains(TEXT("Rock"));
 }
}

AForestElementResource::AForestElementResource()
{
 PrimaryActorTick.bCanEverTick=true;PrimaryActorTick.TickInterval=1.f/30.f;
 Mesh=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ResourceMesh"));SetRootComponent(Mesh);
 Mesh->SetMobility(EComponentMobility::Movable);Mesh->SetCanEverAffectNavigation(false);
 Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);Mesh->SetCollisionObjectType(ECC_WorldDynamic);
 Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);Mesh->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
 Tags.Add(TEXT("ForestRegionalResource"));
 static ConstructorHelpers::FObjectFinder<UMaterialInterface> Highlight(TEXT("/Engine/EngineMaterials/EmissiveMeshMaterial.EmissiveMeshMaterial"));
 HighlightBase=Highlight.Object;
 static ConstructorHelpers::FObjectFinder<UMaterialInterface> Inactive(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
 InactiveBase=Inactive.Object;
 if(FPackageName::DoesPackageExist(TEXT("/Game/Forest/Materials/M_ForestSpent")))
 {
  static ConstructorHelpers::FObjectFinder<UMaterialInterface> Spent(TEXT("/Game/Forest/Materials/M_ForestSpent.M_ForestSpent"));
  if(Spent.Succeeded())InactiveBase=Spent.Object;
 }
}
void AForestElementResource::SetHarvestHighlighted(bool Highlighted)
{
 if(!Mesh || Highlighted==bHarvestHighlighted)return;
 if(Highlighted)
 {
  if(!HighlightBase)return;
  SavedOverlay=Mesh->GetOverlayMaterial();
  if(!HighlightOverlay)HighlightOverlay=UMaterialInstanceDynamic::Create(HighlightBase,this);
  const FLinearColor Color=Element==EAlchemyElement::Fire?FLinearColor(4,1.2f,.25f):Element==EAlchemyElement::Wind?FLinearColor(1.2f,4,1.5f):FLinearColor(.075f,.66f,1.25f);
  HighlightOverlay->SetVectorParameterValue(TEXT("Color"),Color);HighlightOverlay->SetVectorParameterValue(TEXT("EmissiveColor"),Color);
  Mesh->SetOverlayMaterial(HighlightOverlay);
 }
 else{Mesh->SetOverlayMaterial(SavedOverlay);SavedOverlay=nullptr;}
 bHarvestHighlighted=Highlighted;
}
void AForestElementResource::ApplyZoneAvailability(bool Available,bool HideUnavailable)
{
 const bool Hidden=!Available && HideUnavailable;
 if(Available==bZoneAvailable && Hidden==bZoneHidden)return;
 bZoneAvailable=Available;bZoneHidden=Hidden;
 if(!Available){SetHarvestHighlighted(false);if(bWaterShell)SetActorLocation(RestLocation);}
 const auto P=ForestZonePolicy::ResourcePresentation(bCollected,Available,HideUnavailable,bWaterShell);
 SetActorHiddenInGame(P.Hidden);SetActorEnableCollision(P.Collision);SetActorTickEnabled(P.Tick);
}
void AForestElementResource::ApplyZoneAppearance(const FForestZoneVisualPreset* Preset)
{
 if(!Mesh)return;
 const bool Inactive=!bZoneAvailable;
 if(Preset && AppliedZoneAppearance==Preset->Id && bAppearanceInactive==Inactive)return;
 if(!Preset && AppliedZoneAppearance.IsNone())return;
 const bool WasHighlighted=bHarvestHighlighted;if(WasHighlighted)SetHarvestHighlighted(false);
 if(AppliedZoneAppearance.IsNone())
 {
  OriginalZoneMaterials.Reset();for(int32 I=0;I<Mesh->GetNumMaterials();++I)OriginalZoneMaterials.Add(Mesh->GetMaterial(I));
  OriginalZoneScale=GetActorScale3D();OriginalZoneRotation=GetActorRotation();OriginalZoneOverlay=Mesh->GetOverlayMaterial();
 }
 // First restore so transitions never compound scale or retain the previous state's gray material.
 for(int32 I=0;I<OriginalZoneMaterials.Num();++I)Mesh->SetMaterial(I,OriginalZoneMaterials[I]);
 Mesh->SetOverlayMaterial(OriginalZoneOverlay);SetActorScale3D(OriginalZoneScale);
 ZoneMaterial=nullptr;ZoneOverlay=nullptr;
 SetActorRotation(OriginalZoneRotation);
 SetActorLocation(RestLocation);
 if(!Preset)
 {AppliedZoneAppearance=NAME_None;OriginalZoneMaterials.Reset();OriginalZoneOverlay=nullptr;}
 else
 {
  AppliedZoneAppearance=Preset->Id;bAppearanceInactive=Inactive;
  const bool Lush=Preset->Id.ToString().StartsWith(TEXT("lush_preview"));
  const bool Storm=Preset->Id.ToString().StartsWith(TEXT("disturbed"));
  const float Strength=Preset->PlantStrength;
  const bool Dead=Preset->Id.ToString().StartsWith(TEXT("inactive"));
  const float Shrink=Dead?.46f:Storm?.07f:bWaterShell?.22f:.32f;
  const float Scale=Inactive?(Lush?Preset->ResourceScale:.88f-Shrink*Strength):Preset->ResourceScale;
  FVector Shape=OriginalZoneScale*Scale;
  if(Inactive && !bWaterShell && !Lush && !Storm)Shape.Z*=1.f-.30f*Strength;
  if(Inactive && Storm)
  {
   // A cross-current strands shells on their sides and bends the caps with the gust.
   FRotator Lean=OriginalZoneRotation;
   Lean.Roll+=(bWaterShell?66.f:27.f)*Strength*(ProductionOrdinal%2?1.f:-1.f);
   SetActorRotation(Lean);
  }
  SetActorScale3D(Shape);
  // Scale around the base, not the mesh origin. The interaction/field anchor never moves.
  if((!bWaterShell || Inactive) && Mesh->GetStaticMesh())
  {
   const auto& B=Mesh->GetStaticMesh()->GetBounds();
   if(!bWaterShell)
   {
    // Pivot at the stem. A tilted cap's bounding box can extend far below
    // the stem and hoist the entire mushroom off the ground.
    const FVector Foot(0,0,B.Origin.Z-B.BoxExtent.Z);
    const FVector Ground=RestLocation+OriginalZoneRotation.RotateVector(Foot*OriginalZoneScale);
    SetActorLocation(Ground-GetActorTransform().TransformVector(Foot));
   }
   else
   {
    const double Base=RestLocation.Z+(B.Origin.Z-B.BoxExtent.Z)*OriginalZoneScale.Z;
    const auto Adjusted=Mesh->GetStaticMesh()->GetBoundingBox().TransformBy(GetActorTransform());
    SetActorLocation(RestLocation+FVector(0,0,Base-Adjusted.Min.Z));
   }
  }
  if(Inactive && InactiveBase)
  {
   ZoneMaterial=UMaterialInstanceDynamic::Create(InactiveBase,this);
   const FLinearColor Spent=Dead?FLinearColor(.055f,.047f,.043f):
     Lush?FLinearColor(.22f,.125f,.047f):Storm?FLinearColor(.105f,.118f,.126f):
     bWaterShell?FLinearColor(.038f,.055f,.074f):
     Element==EAlchemyElement::Fire?FLinearColor(.068f,.042f,.047f):FLinearColor(.19f,.136f,.075f);
   ZoneMaterial->SetVectorParameterValue(TEXT("Color"),Spent);
   // Both mushroom meshes use the same atlas, and all three shells use
   // the same diffuse map. Keep the markings visible after deactivation.
   if(!OriginalZoneMaterials.IsEmpty() && OriginalZoneMaterials[0])
   {
    UTexture* Diffuse=nullptr;
    const FName Parameter(bWaterShell?TEXT("Diffuse"):TEXT("Main_Color"));
    if(OriginalZoneMaterials[0]->GetTextureParameterValue(FMaterialParameterInfo(Parameter),Diffuse) && Diffuse)
     ZoneMaterial->SetTextureParameterValue(TEXT("Surface"),Diffuse);
   }
   for(int32 I=0;I<Mesh->GetNumMaterials();++I)Mesh->SetMaterial(I,ZoneMaterial);
  }
  else if(HighlightBase)
  {
   ZoneOverlay=UMaterialInstanceDynamic::Create(HighlightBase,this);
   ZoneOverlay->SetVectorParameterValue(TEXT("Color"),Preset->ResourceColor*FMath::Max(.12f,Preset->Glow));
   Mesh->SetOverlayMaterial(ZoneOverlay);
  }
 }
 if(WasHighlighted && bZoneAvailable)SetHarvestHighlighted(true);
}
void AForestElementResource::Tick(float DT)
{
 Super::Tick(DT);
 if(bWaterShell && !bCollected)
 {
  if(!bZoneAvailable)return;
  const float Time=GetWorld()->GetTimeSeconds();
  // Small anchored drift, never a physics object that can float onto land.
  SetActorLocation(RestLocation+FVector(18.f*FMath::Sin(Time*.3f+FloatPhase),18.f*FMath::Cos(Time*.3f+FloatPhase),7.f*FMath::Sin(Time*1.5f+FloatPhase)));
 }
}

UForestElementRegions::UForestElementRegions()
{
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Fire(TEXT("/Game/Biomes/PNB_Enchanted_Forest/Models/Environment/SM_Env_Mushroom_01.SM_Env_Mushroom_01"));
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Wind(TEXT("/Game/Biomes/PNB_Enchanted_Forest/Models/Environment/SM_Env_Mushroom_02.SM_Env_Mushroom_02"));
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Shell1(TEXT("/Game/Corals2/Meshes/Shells_Shell1_SM.Shells_Shell1_SM"));
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Shell2(TEXT("/Game/Corals2/Meshes/Shells_Shell2_SM.Shells_Shell2_SM"));
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Shell3(TEXT("/Game/Corals2/Meshes/Shells_Shell3_SM.Shells_Shell3_SM"));
 FireMushroom=Fire.Object;WindMushroom=Wind.Object;
 if(Shell1.Object)ShellMeshes.Add(Shell1.Object);if(Shell2.Object)ShellMeshes.Add(Shell2.Object);if(Shell3.Object)ShellMeshes.Add(Shell3.Object);
}
bool UForestElementRegions::IsRegionalWorld() const
{
 return GetWorld() && GetWorld()->IsGameWorld() && GetWorld()->GetMapName().Contains(TEXT("DemoMap"));
}
bool UForestElementRegions::Discover()
{
 Regions.Reset();WaterSurfaces.Reset();
 const auto* Pawn=UGameplayStatics::GetPlayerPawn(GetWorld(),0);
 if(!Pawn || !Pawn->FindComponentByClass<UForestIsometricPlayer>())return false;
 for(TActorIterator<AActor> It(GetWorld());It;++It)
 {
  // These are the saved actor names behind the user's Fire/Water/Wind labels.
  // Explicit tags support future copies/renames without relying on editor labels.
  const FString Name=It->GetName();
  EAlchemyElement Element=EAlchemyElement::Fire;bool Anchor=false;
  if(It->ActorHasTag(TEXT("Forest.Region.Fire")) || Name==TEXT("SM_RuneStone_01_WIP4") || Name==TEXT("SM_RuneStone_01_Fire")){Element=EAlchemyElement::Fire;Anchor=true;}
  else if(It->ActorHasTag(TEXT("Forest.Region.Water")) || Name==TEXT("SM_RuneStone_01_WIP5") || Name==TEXT("SM_RuneStone_01_Water")){Element=EAlchemyElement::Water;Anchor=true;}
  else if(It->ActorHasTag(TEXT("Forest.Region.Wind")) || Name==TEXT("SM_RuneStone_01_WIP_2") || Name==TEXT("SM_RuneStone_01_Wind")){Element=EAlchemyElement::Wind;Anchor=true;}
  if(Anchor)
  {
   // The wind approach is the rune-stone mesh itself, not a Rock/Cliff asset.
   // Mark only its static mesh components; never make foliage/chains climbable.
   if(Element==EAlchemyElement::Wind)
   {
    TArray<UStaticMeshComponent*> Surfaces;It->GetComponents(Surfaces);
    for(auto* Surface:Surfaces)if(Surface && Surface->Mobility==EComponentMobility::Static)
    {Surface->ComponentTags.AddUnique(TEXT("ForestClimbable"));Surface->ComponentTags.AddUnique(TEXT("ForestClimbOverhang"));}
   }
   FForestElementRegion Region;Region.Element=Element;Region.Center=It->GetActorLocation();Region.AnchorId=Name;
   Region.Radius=FMath::Max(1000.f,Element==EAlchemyElement::Fire?FireRadius:Element==EAlchemyElement::Water?WaterRadius:WindRadius);
   Regions.Add(Region);
  }
  TArray<UStaticMeshComponent*> Meshes;It->GetComponents(Meshes);
  for(auto* Mesh:Meshes)if(IsWaterMesh(Mesh))WaterSurfaces.Add(Mesh);
 }
 Regions.Sort([](const auto& A,const auto& B){return A.AnchorId<B.AnchorId;});
 const bool HasFire=Regions.ContainsByPredicate([](const auto& R){return R.Element==EAlchemyElement::Fire;});
 const bool HasWater=Regions.ContainsByPredicate([](const auto& R){return R.Element==EAlchemyElement::Water;});
 const bool HasWind=Regions.ContainsByPredicate([](const auto& R){return R.Element==EAlchemyElement::Wind;});
 if(!HasFire || !HasWater || !HasWind || WaterSurfaces.IsEmpty() || !FireMushroom || !WindMushroom || ShellMeshes.IsEmpty())
 {
  if(!bReportedMissingDependencies)UE_LOG(LogTemp,Warning,TEXT("Element regions waiting: fire=%d water=%d wind=%d water surfaces=%d mushroom meshes=%d shell meshes=%d"),HasFire,HasWater,HasWind,WaterSurfaces.Num(),FireMushroom && WindMushroom,ShellMeshes.Num());
  bReportedMissingDependencies=true;return false;
 }
 HarvestSave=Cast<UForestRegionHarvestSave>(UDialogueSessionStorage::Load(this,HarvestSlot,0));
 if(!HarvestSave)HarvestSave=NewObject<UForestRegionHarvestSave>(this);
 UE_LOG(LogTemp,Log,TEXT("Element regions ready: %d anchors, %d swim surfaces, fire %.0fm / wind %.0fm / water %.0fm"),Regions.Num(),WaterSurfaces.Num(),FireRadius/100,WindRadius/100,WaterRadius/100);
 return true;
}
bool UForestElementRegions::IsInsideRegion(const FForestElementRegion& Region,const FVector& Point) const
{
 const float Distance=FVector::DistSquared2D(Region.Center,Point);
 if(Distance>FMath::Square(Region.Radius-100.f))return false;
 // Partition overlapping circles by distance to their stone, with stable ties.
 for(const auto& Other:Regions)
  if(Other.AnchorId!=Region.AnchorId && FVector::DistSquared2D(Other.Center,Point)<=FMath::Square(Other.Radius))
  {
   const float OtherDistance=FVector::DistSquared2D(Other.Center,Point);
   if(OtherDistance<Distance || (FMath::IsNearlyEqual(OtherDistance,Distance) && Other.AnchorId<Region.AnchorId))return false;
  }
 return true;
}
bool UForestElementRegions::FindWater(const FVector& Point,FVector& Surface) const
{
 bool Found=false;float Top=-MAX_flt;
 FCollisionQueryParams Query(SCENE_QUERY_STAT(RegionalWater),true);
 for(const auto& Weak:WaterSurfaces)if(auto* Mesh=Weak.Get())
 {
  const FBox Box=Mesh->Bounds.GetBox();
  if(Point.X<Box.Min.X || Point.X>Box.Max.X || Point.Y<Box.Min.Y || Point.Y>Box.Max.Y)continue;
  FHitResult Hit;
  if(Mesh->LineTraceComponent(Hit,FVector(Point.X,Point.Y,Box.Max.Z+500),FVector(Point.X,Point.Y,Box.Min.Z-500),Query) && Hit.ImpactNormal.Z>.25f && Hit.ImpactPoint.Z>Top)
  {Top=Hit.ImpactPoint.Z;Surface=Hit.ImpactPoint;Found=true;}
 }
 return Found;
}
bool UForestElementRegions::FindGround(const FVector& Point,FHitResult& Ground) const
{
 FCollisionQueryParams Query(SCENE_QUERY_STAT(RegionalGround),true);
 for(const auto& Weak:WaterSurfaces)if(auto* Mesh=Weak.Get())Query.AddIgnoredComponent(Mesh);
 FCollisionObjectQueryParams Objects;Objects.AddObjectTypesToQuery(ECC_WorldStatic);
 TArray<FHitResult> Hits;
 GetWorld()->LineTraceMultiByObjectType(Hits,Point+FVector(0,0,6000),Point-FVector(0,0,12000),Objects,Query);
 for(const auto& Hit:Hits)if(IsNaturalGround(Hit)){Ground=Hit;return true;}
 return false;
}
void UForestElementRegions::BeginRegrowth(int32 Day)
{
 for(const auto& Resource:Resources)if(IsValid(Resource))Resource->Destroy();Resources.Reset();
 CurrentDay=Day;if(auto* Zones=GetWorld()->GetSubsystem<UForestWorldZones>())Zones->BeginResourceDay(Day);BuildRegion=0;BuildAttempt=0;BuildCount=0;
 if(!Regions.IsEmpty())PlacementRandom.Initialize(static_cast<int32>(FCrc::StrCrc32(*Regions[0].AnchorId)));
}
void UForestElementRegions::GrowCandidates(int32 Budget)
{
 while(Budget-->0 && Regions.IsValidIndex(BuildRegion))
 {
  const auto& Region=Regions[BuildRegion];const bool Water=Region.Element==EAlchemyElement::Water;
  const int32 Goal=FMath::Clamp(Water?ShellsPerRegion:MushroomsPerRegion,1,Water?100:150);
  if(BuildCount>=Goal || BuildAttempt>=Goal*150)
  {
   UE_LOG(LogTemp,Log,TEXT("Element region %s: placed %d/%d, attempts=%d"),*Region.AnchorId,BuildCount,Goal,BuildAttempt);
   if(auto* Zones=GetWorld()->GetSubsystem<UForestWorldZones>())Zones->FinishResourceRegion(Region.AnchorId);
   ++BuildRegion;BuildCount=0;BuildAttempt=0;
   if(Regions.IsValidIndex(BuildRegion))PlacementRandom.Initialize(static_cast<int32>(FCrc::StrCrc32(*Regions[BuildRegion].AnchorId)));
   continue;
  }
  ++BuildAttempt;
  const float Angle=PlacementRandom.FRand()*2*PI;
  const float Radius=FMath::Sqrt(PlacementRandom.FRandRange(.03f,.95f))*Region.Radius;
  FVector Point=Region.Center+FVector(FMath::Cos(Angle)*Radius,FMath::Sin(Angle)*Radius,0);
  if(!IsInsideRegion(Region,Point))continue;
  if(Resources.ContainsByPredicate([&](const auto& R){return IsValid(R) && FVector::DistSquared2D(R->RestLocation,Point)<FMath::Square(Water?300.f:230.f);}))continue;
  FVector WaterPoint;FHitResult Ground;const bool HasWater=FindWater(Point,WaterPoint);
  if(!FindGround(Point,Ground))continue;
  if(Water)
  {
   if(!HasWater || WaterPoint.Z-Ground.ImpactPoint.Z<180.f)continue;
   // Reject riverbanks: four neighbouring samples must also be open water.
   bool OpenWater=true;
   for(const FVector Offset:{FVector(300,0,0),FVector(-300,0,0),FVector(0,300,0),FVector(0,-300,0)})
   {FVector Edge;if(!FindWater(Point+Offset,Edge) || FMath::Abs(Edge.Z-WaterPoint.Z)>40.f){OpenWater=false;break;}}
   if(!OpenWater)continue;Point=WaterPoint+FVector(0,0,10);
  }
  else
  {
   if(HasWater && WaterPoint.Z>=Ground.ImpactPoint.Z-10.f)continue;
   Point=Ground.ImpactPoint+FVector(0,0,2);
   FCollisionQueryParams Clear(SCENE_QUERY_STAT(RegionalClearance),false);
   if(GetWorld()->OverlapBlockingTestByChannel(Point+FVector(0,0,100),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(40,96),Clear))continue;
  }
  UStaticMesh* Asset=Water?ShellMeshes[BuildCount%ShellMeshes.Num()].Get():Region.Element==EAlchemyElement::Fire?FireMushroom.Get():WindMushroom.Get();
  FActorSpawnParameters Spawn;Spawn.ObjectFlags|=RF_Transient;Spawn.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
  auto* Resource=GetWorld()->SpawnActor<AForestElementResource>(Point,FRotator(0,PlacementRandom.FRand()*360.f,0),Spawn);
  if(!Resource)continue;
  Resource->Mesh->SetStaticMesh(Asset);Resource->Element=Region.Element;Resource->bWaterShell=Water;
  const FBoxSphereBounds Bounds=Asset->GetBounds();
  const float Size=Water?FMath::Max(Bounds.BoxExtent.X,Bounds.BoxExtent.Y)*2.f:Bounds.BoxExtent.Z*2.f;
  const float Scale=FMath::Clamp((Water?75.f:85.f)/FMath::Max(Size,1.f),.02f,10.f);
  Resource->SetActorScale3D(FVector(Scale));
  Point.Z-=(Bounds.Origin.Z-Bounds.BoxExtent.Z)*Scale;
  Resource->SetActorLocation(Point);Resource->RestLocation=Point;
  Resource->FloatPhase=PlacementRandom.FRand()*2*PI;
  Resource->ResourceId=Region.AnchorId+FString::Printf(TEXT(":%d"),BuildCount++);
  FDailyMushroomCardRow DailyRow;
  if(auto* Daily=GetWorld()->GetGameInstance()->GetSubsystem<UDailyMushroomSubsystem>();Daily && Daily->GetDailyRegionalResource(Resource->ResourceId,Resource->Element,DailyRow))
  {Resource->PipValue=DailyRow.PipValue;Resource->ValueDay=DailyRow.Day;}
  Resource->bCollected=HarvestSave && HarvestSave->Collected.Contains(CollectionKey(Resource));
  Resource->SetActorHiddenInGame(Resource->bCollected);Resource->SetActorEnableCollision(!Resource->bCollected);
  Resource->SetActorTickEnabled(Water && !Resource->bCollected);
  Resources.Add(Resource);
  if(auto* Zones=GetWorld()->GetSubsystem<UForestWorldZones>())Zones->RegisterResource(Resource,Region.AnchorId,BuildCount-1);
 }
}
void UForestElementRegions::VisitMapResources(TFunctionRef<void(EAlchemyElement,const FVector&)> Visit) const
{
 if(!bInitialized || !HarvestSave || CurrentDay<=0)return;
 for(const auto& Site:Resources)
 {
  if(!IsValid(Site) || Site->bCollected || !Site->bZoneAvailable || Site->ValueDay!=CurrentDay ||
     Site->PipValue<1 || Site->PipValue>DailyResourceValuePolicy::MaxPip || Site->IsHidden() ||
     !Site->Mesh || !Site->Mesh->GetStaticMesh() || !Site->Mesh->IsVisible())continue;
  // The floating shell's small cosmetic motion must not switch the nearest marker.
  Visit(Site->Element,Site->RestLocation);
 }
}
AForestElementResource* UForestElementRegions::Nearest(const ACharacter* Character,float Range) const
{
 if(!Character)return nullptr;
 AForestElementResource* Best=nullptr;float Distance=FMath::Square(Range);
 for(const auto& Resource:Resources)if(IsValid(Resource) && !Resource->bCollected && Resource->bZoneAvailable && Resource->ValueDay==CurrentDay && Resource->PipValue>=1 && Resource->PipValue<=DailyResourceValuePolicy::MaxPip)
 {
  const float D=FVector::DistSquared(Character->GetActorLocation(),Resource->Mesh->Bounds.GetBox().GetClosestPointTo(Character->GetActorLocation()));
  if(D>=Distance)continue;
  FCollisionQueryParams Query(SCENE_QUERY_STAT(RegionalHarvestSight),false,Character);Query.AddIgnoredActor(Resource);
  for(const auto& Weak:WaterSurfaces)if(auto* Mesh=Weak.Get())Query.AddIgnoredComponent(Mesh);
  FHitResult Hit;
  if(GetWorld()->LineTraceSingleByChannel(Hit,Character->GetActorLocation()+FVector(0,0,50),Resource->Mesh->Bounds.Origin,ECC_Visibility,Query))continue;
  Best=Resource;Distance=D;
 }
 return Best;
}
FString UForestElementRegions::CollectionKey(const AForestElementResource* Resource) const{return FString::Printf(TEXT("%d:%s"),CurrentDay,*Resource->ResourceId);}
bool UForestElementRegions::CanHarvestResource(const ACharacter* Character,bool Swimming,const AForestElementResource* Resource) const
{
 if(!bInitialized || !HarvestSave || !Character || !IsValid(Resource) || Resource->bCollected || !Resource->bZoneAvailable || Resource->ValueDay!=CurrentDay || Resource->PipValue<1 || Resource->PipValue>DailyResourceValuePolicy::MaxPip || !Resources.Contains(Resource) || (Resource->bWaterShell && !Swimming))return false;
 if(FVector::DistSquared(Character->GetActorLocation(),Resource->Mesh->Bounds.GetBox().GetClosestPointTo(Character->GetActorLocation()))>FMath::Square(230.f))return false;
 FCollisionQueryParams Query(SCENE_QUERY_STAT(RegionalHarvestTarget),false,Character);Query.AddIgnoredActor(Resource);
 for(const auto& Weak:WaterSurfaces)if(auto* Mesh=Weak.Get())Query.AddIgnoredComponent(Mesh);
 FHitResult Hit;return !GetWorld()->LineTraceSingleByChannel(Hit,Character->GetActorLocation()+FVector(0,0,50),Resource->Mesh->Bounds.Origin,ECC_Visibility,Query);
}
bool UForestElementRegions::TryHarvest(ACharacter* Character,bool Swimming)
{
 auto* Resource=Nearest(Character,230.f);
 if(!bInitialized || !HarvestSave || !Resource || (Resource->bWaterShell && !Swimming))return false;
 auto* Actions=Character?Character->FindComponentByClass<UForestIsometricPlayer>():nullptr;
 return Actions && Actions->BeginGather(Resource);
}
bool UForestElementRegions::CollectResource(ACharacter* Character,bool Swimming,AForestElementResource* Resource)
{
 // Commit the original target only, after its animation. A moved/respawned target cancels.
 if(!CanHarvestResource(Character,Swimming,Resource))return false;
 if(!bInitialized || !HarvestSave || !Resource || (Resource->bWaterShell && !Swimming))return false;
 FDailyMushroomCardRow DailyRow;
 auto* Daily=GetWorld()->GetGameInstance()->GetSubsystem<UDailyMushroomSubsystem>();
 if(!Daily || !Daily->GetDailyRegionalResource(Resource->ResourceId,Resource->Element,DailyRow) || DailyRow.Day!=CurrentDay || DailyRow.PipValue!=Resource->PipValue)return false;
 const FString Key=CollectionKey(Resource);
 if(HarvestSave->Collected.Contains(Key))return false;
 HarvestSave->Collected.Add(Key);
 if(!UDialogueSessionStorage::Save(this,HarvestSave,HarvestSlot,0)){HarvestSave->Collected.Remove(Key);return false;}
 auto* Harvest=GetWorld()->GetSubsystem<UForestHarvestMagic>();
 if(!Harvest || !Harvest->GrantRegionalMaterial(DailyRow.Element,DailyRow.PipValue,Resource->Mesh))
 {HarvestSave->Collected.Remove(Key);UDialogueSessionStorage::Save(this,HarvestSave,HarvestSlot,0);return false;}
 Resource->bCollected=true;Resource->SetActorHiddenInGame(true);Resource->SetActorEnableCollision(false);Resource->SetActorTickEnabled(false);
 return true;
}
AForestElementResource* UForestElementRegions::TalkTarget(const ACharacter* Character,bool Swimming) const
{
 auto* Target=Nearest(Character,230.f);
 return CanHarvestResource(Character,Swimming,Target)?Target:nullptr;
}
FString UForestElementRegions::GetHarvestHint(const ACharacter* Character,bool Swimming) const
{
 if(!bInitialized)return FString();
 auto* Daily=GetWorld()->GetGameInstance()->GetSubsystem<UDailyMushroomSubsystem>();
 if(!Daily || Daily->GetRegionalValueRules().Num()!=3)return ForestLanguage::Pick(TEXT("暂时无法采集。"),TEXT("Gathering unavailable."));
 if(const auto* Resource=Nearest(Character,300.f))
 {
  if(Resource->bWaterShell && !Swimming)return ForestLanguage::Pick(TEXT("游近漂浮贝壳后按 E 采集"),TEXT("E Gather shell while swimming"));
  if(!CanHarvestResource(Character,Swimming,Resource))return ForestLanguage::Pick(TEXT("再靠近一点"),TEXT("Move a little closer"));
  if(auto* H=GetWorld()->GetSubsystem<UForestHarvestMagic>();H && !H->HasBagSpace())
   return ForestLanguage::Pick(TEXT("Q 交谈 · 背包已满"),TEXT("Q Talk · Bag full"));
  if(Resource->bWaterShell)
   return ForestLanguage::Pick(TEXT("E 采集漂浮贝壳 · Q 交谈"),TEXT("E Gather floating shell · Q Talk"));
  return Resource->Element==EAlchemyElement::Fire?
   ForestLanguage::Pick(TEXT("E 采集火纹蘑菇 · Q 交谈"),TEXT("E Gather fire mushroom · Q Talk")):
   ForestLanguage::Pick(TEXT("E 采集风息蘑菇 · Q 交谈"),TEXT("E Gather wind mushroom · Q Talk"));
 }
 if(Character)for(const auto& Region:Regions)if(FVector::DistSquared2D(Character->GetActorLocation(),Region.Center)<=FMath::Square(Region.Radius))
 {
  if(Region.Element==EAlchemyElement::Water)return ForestLanguage::Pick(TEXT("水符文石 · 浮贝"),TEXT("Water runestone · Shells"));
  return Region.Element==EAlchemyElement::Fire?ForestLanguage::Pick(TEXT("火符文石 · 火纹蘑菇"),TEXT("Fire runestone · Fire mushrooms")):
   ForestLanguage::Pick(TEXT("风符文石 · 风息蘑菇"),TEXT("Wind runestone · Wind mushrooms"));
 }
 return FString();
}
void UForestElementRegions::Tick(float DT)
{
 if(!IsRegionalWorld())return;
 DiscoverDelay-=DT;
 if(!bInitialized)
 {
  if(DiscoverDelay>0)return;DiscoverDelay=3.f;bInitialized=Discover();
  if(!bInitialized)return;
  DiscoverDelay=0;
 }
 if(DiscoverDelay<=0)
 {
  DiscoverDelay=3.f;
  // Suppress the original scattered mushrooms, including late streamed actors.
  for(TActorIterator<AActor> It(GetWorld());It;++It)if(!It->IsA<AForestElementResource>() && !It->ActorHasTag(TEXT("ForestHarvestVisual")))
  {
   TArray<UStaticMeshComponent*> Meshes;It->GetComponents(Meshes);
   for(auto* Mesh:Meshes)if(Mesh->GetStaticMesh() && Mesh->GetStaticMesh()->GetName().StartsWith(TEXT("SM_Env_Mushroom")))
   {
    if(!SuppressedMeshes.Contains(Mesh))
    {FOriginalMesh Row;Row.Mesh=Mesh;Row.bVisible=Mesh->IsVisible();Row.Collision=Mesh->GetCollisionEnabled();OriginalMushrooms.Add(Row);SuppressedMeshes.Add(Mesh);}
    Mesh->SetVisibility(false,false);Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   }
  }
 }
 auto* Daily=GetWorld()->GetGameInstance()->GetSubsystem<UDailyMushroomSubsystem>();const int32 Day=Daily?Daily->GetCurrentDay():1;
 if(Day!=CurrentDay)BeginRegrowth(Day);
 GrowCandidates(12);
}
TStatId UForestElementRegions::GetStatId() const{RETURN_QUICK_DECLARE_CYCLE_STAT(UForestElementRegions,STATGROUP_Tickables);}
void UForestElementRegions::Deinitialize()
{
 for(const auto& Resource:Resources)if(IsValid(Resource))Resource->Destroy();Resources.Reset();
 for(const auto& Row:OriginalMushrooms)if(auto* Mesh=Row.Mesh.Get()){Mesh->SetVisibility(Row.bVisible,false);Mesh->SetCollisionEnabled(Row.Collision);}
 OriginalMushrooms.Reset();SuppressedMeshes.Reset();Super::Deinitialize();
}

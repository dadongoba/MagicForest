#include "ForestEnvironmentValidation.h"
#if WITH_EDITOR
#include "MaterialEditingLibrary.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionGetMaterialAttributes.h"
#include "Materials/MaterialExpressionSetMaterialAttributes.h"
#endif
#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "ForestWorldZones.h"
#include "ForestRecordedSites.inl"
#include "ForestGroundPattern.h"
#include "ForestWorldOutcome.h"
#include "ForestZonePolicy.h"
#include "ForestZoneEnvironment.h"
#include "ForestElementRegions.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "GameFramework/Pawn.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInstanceConstant.h"
#include "Materials/MaterialExpressionCustom.h"
#include "MaterialShared.h"
#include "ShaderCompiler.h"
#include "AssetCompilingManager.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "JsonObjectConverter.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "RenderingThread.h"
#include "RHI.h"

namespace
{
 struct FChecks
 {
  TArray<TSharedPtr<FJsonValue>> Rows;bool Passed=true;
  void Check(const FString& Name,bool OK){Passed&=OK;auto R=MakeShared<FJsonObject>();R->SetStringField(TEXT("check"),Name);R->SetBoolField(TEXT("passed"),OK);Rows.Add(MakeShared<FJsonValueObject>(R));}
  FString Report(){auto O=MakeShared<FJsonObject>();O->SetBoolField(TEXT("passed"),Passed);O->SetArrayField(TEXT("checks"),Rows);FString S;auto W=TJsonWriterFactory<>::Create(&S);FJsonSerializer::Serialize(O,W);return S;}
 };
 UTexture2D* Texture(FColor Value,int32 Size=4)
 {
  auto* T=UTexture2D::CreateTransient(Size,Size,PF_B8G8R8A8);T->SRGB=false;T->NeverStream=true;T->Filter=TF_Nearest;
  auto* P=static_cast<FColor*>(T->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE));
  for(int32 I=0;I<Size*Size;++I)P[I]=Value;
  T->GetPlatformData()->Mips[0].BulkData.Unlock();T->UpdateResource();return T;
 }
 UInstancedStaticMeshComponent* Mesh(UWorld* W,UMaterialInterface* M,const FVector& P=FVector::ZeroVector,AActor* Owner=nullptr)
 {
  if(!Owner)Owner=W->SpawnActor<AActor>();
  auto* C=NewObject<UInstancedStaticMeshComponent>(Owner);Owner->AddInstanceComponent(C);Owner->SetRootComponent(C);
  C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane")));
  C->SetMaterial(0,M);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->RegisterComponent();
  C->AddInstance(FTransform(FQuat::Identity,P,FVector(4)));return C;
 }
 const TCHAR* Grass=TEXT("/Game/DreamscapeSeries/DreamscapeTower/Materials/Foliage/MI_GrassMedium.MI_GrassMedium");
 const TCHAR* Water=TEXT("/Game/DreamscapeSeries/DreamscapeTower/Materials/Water/MI_River_Base.MI_River_Base");
}
#endif
FString UForestEnvironmentValidation::RunChecks()
{
#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
 FChecks C;
 auto* W=UWorld::CreateWorld(EWorldType::Game,false,FName(TEXT("ForestEnvironmentIsolatedTest")));
 if(!W)return TEXT("{\"passed\":false,\"error\":\"world creation failed\"}");
 auto* Original=LoadObject<UMaterialInterface>(nullptr,Grass);
 C.Check(TEXT("Actual grass material loaded"),Original!=nullptr);
 if(!Original){W->DestroyWorld(false);return C.Report();}
 float DefaultEnable=-1;Original->GetScalarParameterValue(FMaterialParameterInfo(TEXT("ForestZoneEnabled")),DefaultEnable);
 C.Check(TEXT("Patched material defaults to disabled"),DefaultEnable==0);
 auto* M=Mesh(W,Original);M->AddInstance(FTransform(FVector(2000,0,0)));FTransform Before;M->GetInstanceTransform(1,Before,true);
 auto* Protected=W->SpawnActor<AActor>();Protected->Tags.Add(TEXT("Forest.ZoneProtected"));auto* ProtectedMesh=Mesh(W,Original,FVector::ZeroVector,Protected);
 auto* Pawn=W->SpawnActor<APawn>();auto* PawnMesh=Mesh(W,Original,FVector::ZeroVector,Pawn);
 auto* E=W->SpawnActor<AForestZoneEnvironment>();auto* Mask=Texture(FColor(255,255,255,255));E->Configure(Mask,FLinearColor(-100,-100,400,0));
 auto* MID=Cast<UMaterialInstanceDynamic>(M->GetMaterial(0));
 C.Check(TEXT("Actual component bound to dynamic material"),MID!=nullptr && MID!=Original);
 C.Check(TEXT("Protected actor excluded"),ProtectedMesh->GetMaterial(0)==Original);
 C.Check(TEXT("Player/NPC pawn excluded"),PawnMesh->GetMaterial(0)==Original);
 C.Check(TEXT("Instance count and collision unchanged"),M->GetInstanceCount()==2 && M->GetCollisionEnabled()==ECollisionEnabled::NoCollision);
 FTransform After;M->GetInstanceTransform(1,After,true);C.Check(TEXT("Cross-region instance transforms unchanged"),Before.Equals(After));
 E->BindLoadedMeshes();C.Check(TEXT("Repeated bind does not stack materials"),M->GetMaterial(0)==MID);
 auto* Mask2=Texture(FColor(0,0,0,0));E->Configure(Mask2,FLinearColor(-100,-100,400,0));
 C.Check(TEXT("Field update reuses MID and switches texture"),MID && MID->K2_GetTextureParameterValue(TEXT("ForestZoneMask"))==Mask2 && M->GetMaterial(0)==MID);
 auto* Late=Mesh(W,Original,FVector(300,0,0));E->BindLoadedMeshes();C.Check(TEXT("Late-loaded mesh receives field"),Late->GetMaterial(0)!=Original);
 auto* External=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));Late->SetMaterial(0,External);
 E->Destroy();C.Check(TEXT("Destroy restores original materials"),M->GetMaterial(0)==Original);
 C.Check(TEXT("Restore preserves another system's replacement"),Late->GetMaterial(0)==External);
 // Exercise production atlas generation with synthetic region anchors, never real SaveGame.
 auto* Z=W->GetSubsystem<UForestWorldZones>();auto* R=W->GetSubsystem<UForestElementRegions>();
 C.Check(TEXT("Production world subsystems present"),Z && R);
 if(Z && R)
 {
  FString Config;FFileHelper::LoadFileToString(Config,*(FPaths::ProjectConfigDir()/TEXT("ForestZones.json")));
  C.Check(TEXT("Production preset table parses"),FJsonObjectConverter::JsonObjectStringToUStruct(Config,&Z->Layout,0,0));
  // Historical placement with real, meshless resource actors. Use the config
  // before the small atlas fixture below changes its radii and home position.
  {
   using namespace ForestRecordedSites;
   const FString Roots[]={TEXT("fire"),TEXT("wind"),TEXT("water")};
   const FString Anchors[]={TEXT("SM_RuneStone_01_WIP4"),TEXT("SM_RuneStone_01_WIP_2"),TEXT("SM_RuneStone_01_WIP5")};
   const float Radii[]={R->FireRadius,R->WindRadius,R->WaterRadius};
   const EAlchemyElement Elements[]={EAlchemyElement::Fire,EAlchemyElement::Wind,EAlchemyElement::Water};
   Z->bLoaded=true;Z->Save=nullptr;Z->Zones.Reset();Z->Layout.Controls.Reset();Z->BeginResourceDay(1);
   FForestWorldZone Cabin;Cabin.ZoneId=TEXT("home_safe");Cabin.Center=Z->Layout.HomeCenter;Cabin.bProtected=true;Z->Zones.Add(Cabin);
   for(int32 Region=0;Region<3;++Region)for(int32 Part=0;Part<3;++Part)
   {
    FForestWorldZone Zone;
    Zone.ZoneId=FName(*(Roots[Region]+(Part==0?TEXT("_entry_safe"):Part==1?TEXT("_gather_a"):TEXT("_gather_b"))));
    Zone.Center=Centers[Region];Zone.EntryDirection=FVector2D(Z->Layout.HomeCenter-Zone.Center).GetSafeNormal();
    Zone.ProductionAnchorId=Anchors[Region];Zone.ProductionRadius=Radii[Region];Zone.bProtected=Part==0;
    Z->Zones.Add(Zone);
   }
   TArray<AForestElementResource*> Actors;
   bool Membership=Z->Locate(Cabin.Center)==Cabin.ZoneId;
   for(const auto& Site:Sites)
   {
    auto* Item=W->SpawnActor<AForestElementResource>();if(!Item){Membership=false;break;}
    Actors.Add(Item);
    const FString& Anchor=Anchors[Site.Region];
    Item->Element=Elements[Site.Region];Item->bWaterShell=Site.Region==2;
    Item->RestLocation=Site.Position;Item->SetActorLocation(Site.Position);Item->SetActorTickEnabled(Item->bWaterShell);
    Item->ResourceId=Anchor+FString::Printf(TEXT(":%d"),Site.Ordinal);
    Z->RegisterResource(Item,Anchor,Site.Ordinal);
    Membership&=Item->ZoneId==Z->Zones[1+3*Site.Region+Site.Part].ZoneId && Item->bZoneReserve==(Site.Ordinal==0);
   }
   for(const auto& Anchor:Anchors)Z->FinishResourceRegion(Anchor);
   C.Check(TEXT("96 recorded sites: registration, home, three anchors, exact entry/A/B membership and reserves"),
    Membership && Actors.Num()==96 && Z->Resources.Num()==96 && Z->Growing.IsEmpty());

   // Independent baseline from replay.txt, in fire / wind / water order.
   const int32 Expected[2][4][9]={
    {{10,11,15,8,6,22,7,5,12},{10,8,15,8,6,22,7,4,12},{10,4,15,8,4,22,7,4,12},{10,4,13,8,3,17,7,2,10}},
    {{10,11,15,8,6,22,7,5,12},{10,9,15,8,5,22,7,4,12},{10,7,15,8,4,22,7,3,12},{10,4,13,8,2,19,7,2,10}}};
   const int32 Doses[]={6,8,9,0};
   for(int32 Receipt=0;Receipt<2;++Receipt)
   for(const TCHAR* Look:{TEXT("weakened"),TEXT("inactive"),TEXT("disturbed")})
   {
    TSet<AForestElementResource*> Lost;
    for(int32 State=0;State<4;++State)
    {
     FAlchemyEvaluationResult Brew;Brew.bValid=true;Brew.Target.Fire=6;Brew.Actual.Fire=Doses[State];
     Brew.Projection=Doses[State];Brew.DoseRatio=Doses[State]/6.f;Brew.Cosine=1;
     if(!Doses[State])Brew.VerdictCode=TEXT("empty_bottle");
     FForestWorldOutcome O;
     bool OK=ForestOutcome::Build(1,Brew,0,O) && O.NextState==State;
     Z->Layout.Controls.Reset();
     for(int32 I=1;I<10;++I)
     {
      FForestZoneControlRow Row;Row.ZoneId=Z->Zones[I].ZoneId;Row.bEnabled=true;Row.TargetDay=1;
      const bool Secondary=I%3==0;
      const int32 Severity=ForestOutcomePolicy::SectorSeverity(O.NextState,Secondary);
      if(Severity)Row.State.MapStateId=FName(*FString::Printf(TEXT("%s_s%d"),Look,Severity));
      Row.State.ResourceAvailabilityScale=Secondary?O.AvailabilityB:O.AvailabilityA;
      if(Receipt)Row.State.SourceReceiptId=TEXT("historical-layout-check");
      // Deliberately hostile controls on all entries exercise protection.
      if(Z->Zones[I].bProtected){Row.State.bHarvestEnabled=false;Row.State.ResourceAvailabilityScale=0;Row.State.MaxAvailableResources=0;}
      Z->Layout.Controls.Add(Row);
     }
     Z->ApplyResources();
     int32 Counts[9]={};
     for(int32 I=0;I<Actors.Num();++I)
     {
      auto* Item=Actors[I];const auto& Site=Sites[I];const bool Free=Item->bZoneAvailable;
      Counts[3*Site.Region+Site.Part]+=Free;
      OK&=(!Item->bZoneReserve && Site.Part!=0) || Free;
      OK&=!Item->IsHidden() && Item->GetActorEnableCollision()==Free && Item->IsActorTickEnabled()==(Free && Item->bWaterShell);
      OK&=Item->GetActorScale3D().Equals(FVector::OneVector)==Free;
      if(Free)OK&=!Lost.Contains(Item);else Lost.Add(Item);
     }
     FString Summary=FString::Printf(TEXT("%s state=%d"),Receipt?TEXT("receipt"):TEXT("manual"),State);
     for(int32 I=0;I<9;++I)OK&=Counts[I]==Expected[Receipt][State][I];
     for(int32 I=0;I<9;I+=3)Summary+=FString::Printf(TEXT("  %s %d+%d+%d=%d"),*Roots[I/3],Counts[I],Counts[I+1],Counts[I+2],Counts[I]+Counts[I+1]+Counts[I+2]);
     C.Check(Summary+TEXT("  ")+Look,OK);

     // Mirror the collection flags without granting items or writing a save.
     for(auto* Item:Actors)if(Item->bZoneAvailable && Item->ZoneOrdinal%2)
     {
      Item->bCollected=true;Item->SetActorHiddenInGame(true);Item->SetActorEnableCollision(false);Item->SetActorTickEnabled(false);
     }
     for(int32 I=0;I<Z->Resources.Num()/2;++I)Z->Resources.Swap(I,Z->Resources.Num()-1-I);
     Z->ApplyResources();
     bool Stable=true;
     for(auto* Item:Actors)
     {
      const bool Usable=!Lost.Contains(Item) && !Item->bCollected;
      Stable&=Item->bZoneAvailable==!Lost.Contains(Item) && Item->GetActorEnableCollision()==Usable &&
       Item->IsHidden()==Item->bCollected && Item->IsActorTickEnabled()==(Usable && Item->bWaterShell);
     }
     Z->Layout.Controls.Reset();Z->ApplyResources();
     int32 UsableCount=0,CollectedCount=0;
     for(auto* Item:Actors)
     {
      UsableCount+=Item->GetActorEnableCollision();CollectedCount+=Item->bCollected;
      Stable&=Item->bZoneAvailable && Item->GetActorScale3D().Equals(FVector::OneVector) &&
       Item->GetActorRotation().IsNearlyZero() && Item->IsHidden()==Item->bCollected &&
       Item->GetActorEnableCollision()!=Item->bCollected && Item->IsActorTickEnabled()==(Item->bWaterShell && !Item->bCollected);
      Item->bCollected=false;Item->SetActorHiddenInGame(false);Item->SetActorEnableCollision(true);Item->SetActorTickEnabled(Item->bWaterShell);
     }
     C.Check(FString::Printf(TEXT("96 sites %s %s %d: reversed order and recovery, %d usable + %d collected"),
      Receipt?TEXT("receipt"):TEXT("manual"),Look,State,UsableCount,CollectedCount),Stable && CollectedCount>0 && UsableCount+CollectedCount==96);
    }
   }
   Z->BeginResourceDay(1);Z->Zones.Reset();
   for(auto* Item:Actors)Item->Destroy();
  }
  Z->Layout.Controls.Reset();Z->Layout.PolygonOverrides.Reset();Z->Layout.HomeCenter=FVector::ZeroVector;Z->Layout.HomeProtectionRadius=200;Z->Save=nullptr;
  Z->Zones.Reset();R->FireRadius=800;R->WaterRadius=800;
  FForestWorldZone Home;Home.ZoneId=TEXT("home_safe");Home.bProtected=true;Z->Zones.Add(Home);
  for(int32 Region=0;Region<2;++Region)for(int32 Part=0;Part<3;++Part)
  {
   FForestWorldZone Row;FString Root=Region?TEXT("water"):TEXT("fire");
   Row.ZoneId=FName(*(Root+(Part==0?TEXT("_entry_safe"):Part==1?TEXT("_gather_a"):TEXT("_gather_b"))));
   Row.ProductionAnchorId=Root;Row.Center=FVector(Region?3200:1200,0,0);Row.EntryDirection=FVector2D(-1,0);Row.bProtected=Part==0;Z->Zones.Add(Row);
  }
  Z->ApplyEnvironment();C.Check(TEXT("Normal state allocates no environment actor"),!IsValid(Z->Environment));
  TArray<FColor> Previous;int32 Painted[4]={};bool Boundary=true,WaterOnly=true,Monotone=true,ProtectedPixels=true;
  for(int32 Grade=1;Grade<=3;++Grade)
  {
   Z->Layout.Controls.Reset();
   for(const TCHAR* Zone:{TEXT("fire_gather_a"),TEXT("water_gather_a")})
   {FForestZoneControlRow Row;Row.ZoneId=Zone;Row.TargetDay=1;Row.bEnabled=true;Row.State.MapStateId=FName(*FString::Printf(TEXT("weakened_s%d"),Grade));Z->Layout.Controls.Add(Row);}
   Z->ApplyEnvironment();auto* Env=Z->Environment.Get();
   if(!Env || !Env->Mask){C.Check(TEXT("Field generated"),false);break;}
   auto* T=Env->Mask.Get();const int32 Size=T->GetSizeX();
   auto* Pixels=static_cast<const FColor*>(T->GetPlatformData()->Mips[0].BulkData.LockReadOnly());
   for(int32 Y=0;Y<Size;++Y)for(int32 X=0;X<Size;++X)
   {
    const int32 I=Y*Size+X;const auto V=Pixels[I];const FVector P(Env->Bounds.R+(X+.5)*Env->Bounds.B/Size,Env->Bounds.G+(Y+.5)*Env->Bounds.B/Size,0);
    const FName Id=Z->Locate(P);const bool NonZero=V.R||V.G||V.B||V.A;
    if(NonZero){++Painted[Grade];Boundary&=(Id==TEXT("fire_gather_a")||Id==TEXT("water_gather_a"));}
    if(Id==TEXT("home_safe") || Id.ToString().EndsWith(TEXT("entry_safe")))ProtectedPixels&=!NonZero;
    WaterOnly&=(!V.B && !V.A)||Id==TEXT("water_gather_a");
    if(Previous.Num()==Size*Size)Monotone&=V.R>=Previous[I].R && V.G>=Previous[I].G && V.B>=Previous[I].B && V.A>=Previous[I].A;
   }
   Previous.SetNumUninitialized(Size*Size);FMemory::Memcpy(Previous.GetData(),Pixels,Size*Size*sizeof(FColor));T->GetPlatformData()->Mips[0].BulkData.Unlock();
   auto* Existing=T;Z->ApplyEnvironment();C.Check(FString::Printf(TEXT("Grade %d unchanged state reuses texture"),Grade),Env->Mask==Existing);
  }
  C.Check(TEXT("No field leaks into adjacent/protected zones"),Boundary&&ProtectedPixels);
  C.Check(TEXT("Water channels never affect fire region"),WaterOnly);
  C.Check(TEXT("Three grades monotonically expand and intensify"),Monotone&&Painted[1]>0&&Painted[2]>Painted[1]&&Painted[3]>Painted[2]);
  Z->Layout.Controls.Reset();Z->ApplyEnvironment();C.Check(TEXT("Reset removes environment actor"),!IsValid(Z->Environment));
  for(const TCHAR* Failure:{TEXT("empty_bottle"),TEXT("contract_breach"),TEXT("caput_mortuum"),TEXT("reversed_effect")})
  {
   FAlchemyEvaluationResult Result;Result.bValid=true;Result.VerdictCode=Failure;
   FForestWorldOutcome Computed;
   C.Check(FString(Failure)+TEXT(" disconnects and drives inactive plants"),ForestOutcome::Build(1,Result,0,Computed)
     && Computed.bDisconnected && Computed.Visual==TEXT("inactive") && Computed.NextState==3);
  }
  // The real first furnace commission needs fire 6. Check the resulting gameplay
  // state and preserve the distinction between too much and too little in the text.
  for(const int32 Fire:{4,6,7,8,9})
  {
   FAlchemyEvaluationResult Result;Result.bValid=true;Result.Target.Fire=6;Result.Actual.Fire=Fire;
   Result.Projection=Fire;Result.DoseRatio=Fire/6.f;Result.Cosine=1;
   FForestWorldOutcome O;
   const bool OK=ForestOutcome::Build(1,Result,0,O);
   const int32 Severity=Fire==9?2:(Fire==8 || Fire==4)?1:0;
   C.Check(FString::Printf(TEXT("Fire %d/6: dose cause, severity and appearance"),Fire),
     OK && O.NextState==Severity && O.Visual==(Severity?TEXT("weakened"):TEXT("normal")) &&
     (Fire<8 || O.Tags.Contains(FName(TEXT("fire_excess")))) &&
     (Fire!=4 || O.Tags.Contains(FName(TEXT("fire_short")))));
  }
  FAlchemyEvaluationResult Strong;Strong.bValid=true;Strong.Target.Fire=6;Strong.Actual.Fire=9;
  Strong.Projection=9;Strong.DoseRatio=1.5f;Strong.Cosine=1;
  FForestWorldOutcome Outcome;
  C.Check(TEXT("Accumulated excess keeps severe A and B quotas"),
    ForestOutcome::Build(1,Strong,2,Outcome) && Outcome.Visual==TEXT("weakened") &&
    Outcome.NextState==3 && FMath::IsNearlyEqual(Outcome.AvailabilityA,.4f) && FMath::IsNearlyEqual(Outcome.AvailabilityB,.85f));
  Strong.Actual.Wind=2;Strong.PerpendicularCost=2;Strong.Cosine=.976f;
  C.Check(TEXT("Off-axis effect still takes precedence over excess"),
    ForestOutcome::Build(1,Strong,0,Outcome) && Outcome.Visual==TEXT("disturbed"));
  for(int32 Grade=1;Grade<=3;++Grade)
  {
   FForestZoneControlRow Old;Old.ZoneId=TEXT("fire_gather_a");Old.bEnabled=true;
   Old.State.StateId=TEXT("overgrown");
   Old.State.MapStateId=FName(*FString::Printf(TEXT("overgrown_s%d"),Grade));Z->Layout.Controls.Add(Old);
   const auto Mapped=Z->GetZoneState(Old.ZoneId,1);
   C.Check(FString::Printf(TEXT("Legacy excess %d maps to same grade of weakening"),Grade),
     Mapped.StateId==TEXT("weakened") && Mapped.MapStateId==FName(*FString::Printf(TEXT("weakened_s%d"),Grade)));
   Z->Layout.Controls.Reset();
  }
  auto* Blooms=W->SpawnActor<AForestZoneVisuals>();
  Blooms->AddBlooms({FVector(0,0,0),FVector(60,0,0)});
  TArray<UInstancedStaticMeshComponent*> Batches;Blooms->GetComponents(Batches);
  C.Check(TEXT("Art preview can still create a reversible noncolliding flower batch"),Batches.ContainsByPredicate([](auto* B)
    {return B->GetInstanceCount()==2 && B->GetCollisionEnabled()==ECollisionEnabled::NoCollision && !B->CanEverAffectNavigation();}));
  Blooms->Destroy();
  // Run the actual registration, availability, plant atlas and restoration paths.
  Z->bLoaded=true;Z->BeginResourceDay(1);
  TArray<AForestElementResource*> TestResources;
  const TCHAR* Objects[]={TEXT("/Game/Biomes/PNB_Enchanted_Forest/Models/Environment/SM_Env_Mushroom_01"),
     TEXT("/Game/Corals2/Meshes/Shells_Shell1_SM")};
  for(int32 Region=0;Region<2;++Region)
  {
   auto* Object=LoadObject<UStaticMesh>(nullptr,Objects[Region]);
   C.Check(FString(TEXT("Resource mesh "))+Objects[Region],Object!=nullptr);
   const FString Anchor=Region?TEXT("water"):TEXT("fire");
   int32 Index=0;
   for(const auto& Offset:{FVector(0,-240,0),FVector(330,-215,0),FVector(-175,-520,0),FVector(190,-565,0),FVector(530,-485,0),FVector(-450,0,0)})
   {
    auto* Item=W->SpawnActor<AForestElementResource>();
    Item->Mesh->SetStaticMesh(Object);Item->bWaterShell=Region==1;
    Item->RestLocation=Offset+FVector(Region?3200:1200,0,0);Item->SetActorLocation(Item->RestLocation);
    Item->ResourceId=Anchor+FString::FromInt(Index);
    Z->RegisterResource(Item,Anchor,Index++);TestResources.Add(Item);
   }
   Z->Growing.Remove(Anchor);
  }
  for(const FString& Kind:{FString(TEXT("weakened")),FString(TEXT("disturbed")),FString(TEXT("inactive"))})
  for(int32 Grade=1;Grade<=3;++Grade)
  {
   Z->Layout.Controls.Reset();
   const FString Look=Kind+TEXT("_s")+FString::FromInt(Grade);
   for(const TCHAR* Zone:{TEXT("fire_gather_a"),TEXT("water_gather_a")})
   {
    FForestZoneControlRow Row;Row.ZoneId=Zone;Row.TargetDay=1;Row.bEnabled=true;
    Row.State.MapStateId=FName(*Look);Row.State.ResourceAvailabilityScale=.5;
    Z->Layout.Controls.Add(Row);
   }
   Z->ApplyResources();Z->ApplyEnvironment();
   auto* Env=Z->Environment.Get();if(!Env || !Env->PlantField){C.Check(Look+TEXT(" plant field"),false);break;}
   auto* T=Env->PlantField.Get();const int32 Size=T->GetSizeX();
   const auto* Pixels=static_cast<const FColor*>(T->GetPlatformData()->Mips[0].BulkData.LockReadOnly());
   bool Correct=true;
   for(int32 Region=0;Region<2;++Region)
   {
    int Actual=0,Expected=0;
    double MaxHealthy=-1,MinLost=2;
    for(int32 I=0;I<6;++I)
    {
     auto* Item=TestResources[Region*6+I];const auto P=Item->RestLocation;
     const auto& B=Env->Bounds;
     const int32 X=FMath::FloorToInt((P.X-B.R)*Size/B.B),Y=FMath::FloorToInt((P.Y-B.G)*Size/B.B);
     if(X<0 || Y<0 || X>=Size || Y>=Size){Correct=false;continue;}
     const auto V=Pixels[Y*Size+X];const int Sum=int(V.R)+V.G+V.B+V.A;
     const int Channel=Kind==TEXT("weakened")?V.R:Kind==TEXT("disturbed")?V.B:V.A;
     const bool Free=Item->bZoneAvailable,Safe=I==0 || I==5;
     Actual+=Free;Expected+=ForestZonePolicy::Available(Safe,true,.5,FCrc::StrCrc32(*Item->ResourceId),I,-1);
     Correct&=(!Safe||Free) && Item->GetActorEnableCollision()==Free && !Item->IsHidden() && Channel==Sum;
     Correct&=Free?(Sum==0 && Item->GetActorScale3D().Equals(FVector::OneVector)):(Sum>60 && !Item->GetActorScale3D().Equals(FVector::OneVector));
     if(Safe)continue;
     const double Risk=ForestGroundPattern::Field(P.X,P.Y);
     if(Free)MaxHealthy=FMath::Max(MaxHealthy,Risk);else MinLost=FMath::Min(MinLost,Risk);
    }
    Correct&=Actual==Expected && MaxHealthy<=MinLost && Actual<6;
   }
   T->GetPlatformData()->Mips[0].BulkData.Unlock();
   C.Check(Look+TEXT(" plant channel, mushroom/shell visibility, protection, rank and quota"),Correct);
  }
  // Each fixture has four ordinary A sites, a reserve inside A, and one entry.
  // Exercise the real receipt path separately from the manual .5 filter above.
  TSet<AForestElementResource*> Lost;
  for(const int32 Fire:{6,8,9,0})
  {
   FAlchemyEvaluationResult Brew;Brew.bValid=true;Brew.Target.Fire=6;Brew.Actual.Fire=Fire;
   Brew.Projection=Fire;Brew.DoseRatio=Fire/6.f;Brew.Cosine=1;
   if(!Fire)Brew.VerdictCode=TEXT("empty_bottle");
   FForestWorldOutcome O;
   if(!ForestOutcome::Build(1,Brew,0,O)){C.Check(TEXT("Receipt fixture builds"),false);break;}
   Z->Layout.Controls.Reset();
   for(const TCHAR* Zone:{TEXT("fire_gather_a"),TEXT("water_gather_a")})
   {
    FForestZoneControlRow Row;Row.ZoneId=Zone;Row.TargetDay=1;Row.bEnabled=true;
    Row.State.SourceReceiptId=TEXT("quota-check");Row.State.ResourceAvailabilityScale=O.AvailabilityA;
    if(O.NextState)Row.State.MapStateId=FName(*FString::Printf(TEXT("%s_s%d"),*O.Visual.ToString(),O.NextState));
    Z->Layout.Controls.Add(Row);
   }
   Z->ApplyResources();
   bool Correct=true;
   for(int32 Region=0;Region<2;++Region)
   {
    int32 Available=0;
    for(int32 I=0;I<6;++I)
    {
     auto* Item=TestResources[Region*6+I];
     Available+=Item->bZoneAvailable;
     Correct&=Item->GetActorEnableCollision()==Item->bZoneAvailable && !Item->IsHidden();
     if(I==0 || I==5)Correct&=Item->bZoneAvailable;
     if(Item->bZoneAvailable)Correct&=!Lost.Contains(Item);
     else Lost.Add(Item);
    }
    Correct&=Available==(Fire==6?6:Fire==8?5:4);
   }
   C.Check(FString::Printf(TEXT("Receipt fire %d/6: ordinary quota, nested damage and protected sites"),Fire),Correct);
  }
  TestResources[2]->bCollected=true;TestResources[2]->SetActorHiddenInGame(true);TestResources[2]->SetActorEnableCollision(false);
  Z->Layout.Controls.Reset();Z->ApplyResources();Z->ApplyEnvironment();
  bool Restored=!IsValid(Z->Environment);
  for(auto* Item:TestResources)Restored&=Item->bZoneAvailable && Item->IsHidden()==Item->bCollected &&
    Item->GetActorEnableCollision()!=Item->bCollected && Item->GetActorScale3D().Equals(FVector::OneVector);
  C.Check(TEXT("Recovery leaves harvested items collected and restores all others"),Restored);
 }
 W->DestroyWorld(false);return C.Report();
#else
 return TEXT("{\"passed\":false,\"error\":\"development checks unavailable\"}");
#endif
}
FString UForestEnvironmentValidation::RenderChecks()
{
#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
 FChecks C;
 if(GUsingNullRHI)return TEXT("{\"passed\":false,\"error\":\"real RHI required\"}");
 const TCHAR* Masters[]={TEXT("Foliage/M_Tree_GlobalWind_Master"),TEXT("Foliage/M_Plants_Master"),TEXT("Foliage/M_Grass_Master"),TEXT("Foliage/M_FoliageBillboard_Master"),TEXT("Water/M_RiverMaster"),TEXT("Water/M_Water_Base")};
 TArray<UMaterial*> Materials;
 for(auto* Name:Masters)
 {
  auto* M=LoadObject<UMaterial>(nullptr,*(FString(TEXT("/Game/DreamscapeSeries/SharedResources/Materials/"))+Name));
  C.Check(FString(TEXT("Load actual master "))+Name,M!=nullptr);if(M)Materials.Add(M);
 }
 FAssetCompilingManager::Get().FinishAllCompilation();
 if(GShaderCompilingManager)GShaderCompilingManager->FinishAllCompilation();
 for(auto* M:Materials)
 {
  const auto* Resource=M->GetMaterialResource(GMaxRHIShaderPlatform);
  C.Check(M->GetName()+TEXT(" compiled shader map, no fallback"),Resource && Resource->GetCompileErrors().IsEmpty() && Resource->GetGameThreadShaderMap());
  if(Resource)for(const auto& Error:Resource->GetCompileErrors())C.Check(M->GetName()+TEXT(": ")+Error,false);
 }
 if(!C.Passed)return C.Report();
 auto* W=UWorld::CreateWorld(EWorldType::Game,false,FName(TEXT("ForestEnvironmentRenderTest")));
 if(!W)return TEXT("{\"passed\":false,\"error\":\"render world creation failed\"}");
 const FString Directory=FPaths::ProjectSavedDir()/TEXT("ForestEnvironmentRender");IFileManager::Get().MakeDirectory(*Directory,true);
 auto* LightActor=W->SpawnActor<AActor>();auto* Light=NewObject<UDirectionalLightComponent>(LightActor);
 LightActor->SetRootComponent(Light);Light->SetMobility(EComponentMobility::Movable);Light->SetIntensity(5.f);Light->SetCastShadows(false);Light->RegisterComponent();LightActor->SetActorRotation(FRotator(-60,15,0));
 auto* Camera=W->SpawnActor<AActor>();auto* Capture=NewObject<USceneCaptureComponent2D>(Camera);Camera->SetRootComponent(Capture);
 Capture->bCaptureEveryFrame=false;Capture->bCaptureOnMovement=false;Capture->ProjectionType=ECameraProjectionMode::Orthographic;Capture->OrthoWidth=500;
 Capture->CaptureSource=ESceneCaptureSource::SCS_FinalColorLDR;
 Capture->ShowFlags.SetTemporalAA(false);Capture->ShowFlags.SetMotionBlur(false);Capture->ShowFlags.SetFog(false);Capture->ShowFlags.SetAtmosphere(false);Capture->ShowFlags.SetScreenSpaceReflections(false);
 Capture->PostProcessSettings.bOverride_AutoExposureMethod=true;Capture->PostProcessSettings.AutoExposureMethod=EAutoExposureMethod::AEM_Manual;
 Capture->PostProcessSettings.bOverride_AutoExposureBias=true;Capture->PostProcessSettings.AutoExposureBias=0;
 Capture->RegisterComponent();Camera->SetActorLocationAndRotation(FVector(0,0,600),FRotator(-90,-90,0));
 auto* RT=NewObject<UTextureRenderTarget2D>();RT->InitCustomFormat(128,128,PF_B8G8R8A8,false);RT->UpdateResourceImmediate(true);Capture->TextureTarget=RT;
 auto* Plane=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
 auto* SubjectActor=W->SpawnActor<AActor>();auto* Subject=NewObject<UStaticMeshComponent>(SubjectActor);SubjectActor->SetRootComponent(Subject);
 Subject->SetStaticMesh(Plane);Subject->SetCollisionEnabled(ECollisionEnabled::NoCollision);Subject->RegisterComponent();Subject->SetWorldScale3D(FVector(4));
 auto* FloorActor=W->SpawnActor<AActor>();auto* Floor=NewObject<UStaticMeshComponent>(FloorActor);FloorActor->SetRootComponent(Floor);Floor->SetStaticMesh(Plane);
 Floor->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")));Floor->RegisterComponent();Floor->SetWorldLocation(FVector(0,0,-40));Floor->SetWorldScale3D(FVector(4));
 auto SaveCapture=[&](const FString& Name)
 {
  FAssetCompilingManager::Get().FinishAllCompilation();if(GShaderCompilingManager)GShaderCompilingManager->FinishAllCompilation();
  W->SendAllEndOfFrameUpdates();FlushRenderingCommands();Capture->CaptureScene();FlushRenderingCommands();
  TArray<FColor> Pixels;RT->GameThread_GetRenderTargetResource()->ReadPixels(Pixels);
  if(Pixels.Num()==128*128){TArray64<uint8> PNG;FImageUtils::PNGCompressImageArray(128,128,Pixels,PNG);FFileHelper::SaveArrayToFile(PNG,*(Directory/(Name+TEXT(".png"))));}
  return Pixels;
 };
 auto Difference=[](const TArray<FColor>& A,const TArray<FColor>& B,int32 X0,int32 X1)
 {
  double Total=0;int32 Count=0;if(A.Num()!=128*128 || B.Num()!=128*128)return -1.0;
  for(int32 Y=24;Y<104;++Y)for(int32 X=X0;X<X1;++X){const int32 I=Y*128+X;Total+=FMath::Abs(int32(A[I].R)-int32(B[I].R))+FMath::Abs(int32(A[I].G)-int32(B[I].G))+FMath::Abs(int32(A[I].B)-int32(B[I].B));++Count;}
  return Total/(Count*3);
 };
 const TCHAR* Fixtures[]={Grass,TEXT("/Game/DreamscapeSeries/DreamscapeTower/Materials/Foliage/MI_BushLeaves_01.MI_BushLeaves_01"),Water};
 for(int32 Fixture=0;Fixture<3;++Fixture)
 {
  const FString Name=Fixture==0?TEXT("grass"):Fixture==1?TEXT("leaves"):TEXT("water");
  auto* Parent=LoadObject<UMaterialInterface>(nullptr,Fixtures[Fixture]);C.Check(Name+TEXT(" actual fixture loads"),Parent!=nullptr);if(!Parent)continue;
  // Reconstruct the original graph in a transient duplicate, preserving all resolved instance settings.
  // No original/project material is modified or saved by this comparison.
  auto* Reference=DuplicateObject<UMaterial>(Parent->GetMaterial(),GetTransientPackage());
  for(EMaterialProperty Property:{MP_MaterialAttributes,MP_WorldPositionOffset,MP_BaseColor,MP_Roughness,MP_Normal,MP_Opacity,MP_OpacityMask})
   if(auto* Input=Reference->GetExpressionInputForProperty(Property))
    {if(auto* Node=Cast<UMaterialExpressionCustom>(Input->Expression);Node && (Node->Description==TEXT("ForestZoneEnvironment_v2") || Node->Description==TEXT("ForestPlant_v3")) && !Node->Inputs.IsEmpty())*Input=Node->Inputs[0].Input;
     else if(auto* Set=Cast<UMaterialExpressionSetMaterialAttributes>(Input->Expression);Set && Set->Desc==TEXT("ForestZoneEnvironment_v2") && !Set->Inputs.IsEmpty())*Input=Set->Inputs[0];}
  Reference->PostEditChange();Reference->ForceRecompileForRendering(EMaterialShaderPrecompileMode::Synchronous);
  auto* ReferenceInstance=NewObject<UMaterialInstanceConstant>(GetTransientPackage());
  ReferenceInstance->SetParentEditorOnly(Reference,false);ReferenceInstance->CopyMaterialUniformParametersEditorOnly(Parent,true);ReferenceInstance->PostEditChange();
  ReferenceInstance->ForceRecompileForRendering(EMaterialShaderPrecompileMode::Synchronous);
  const auto* RefResource=ReferenceInstance->GetMaterialResource(GMaxRHIShaderPlatform);
  C.Check(Name+TEXT(" original reference shader is ready, no checkerboard fallback"),RefResource&&RefResource->GetCompileErrors().IsEmpty()&&RefResource->GetGameThreadShaderMap());
  Parent->CacheShaders(EMaterialShaderPrecompileMode::Synchronous);
  Subject->SetMaterial(0,ReferenceInstance);const auto OriginalImage=SaveCapture(Name+TEXT("_original_graph"));
  auto* MID=UMaterialInstanceDynamic::Create(Parent,Subject);Subject->SetMaterial(0,MID);
  MID->SetVectorParameterValue(TEXT("ForestZoneBounds"),FLinearColor(-200,-200,400,0));MID->SetScalarParameterValue(TEXT("ForestDensityEnabled"),0);
  MID->SetScalarParameterValue(TEXT("ForestZoneEnabled"),0);auto* Black=Texture(FColor(0,0,0,0));MID->SetTextureParameterValue(TEXT("ForestZoneMask"),Black);
  const auto Baseline=SaveCapture(Name+TEXT("_disabled"));
  C.Check(Name+TEXT(" patched default matches original graph pixels"),Difference(OriginalImage,Baseline,24,104)>=0 && Difference(OriginalImage,Baseline,24,104)<=2);
  MID->SetScalarParameterValue(TEXT("ForestZoneEnabled"),1);const auto Neutral=SaveCapture(Name+TEXT("_neutral"));
  C.Check(Name+TEXT(" enabled neutral field matches disabled pixels"),Difference(Baseline,Neutral,24,104)>=0 && Difference(Baseline,Neutral,24,104)<=1);
  double Last=0;bool Increasing=true,Local=true,Visible=true;
  for(int32 Grade=1;Grade<=3;++Grade)
  {
   auto* T=Texture(FColor(0,0,0,0),16);auto* P=static_cast<FColor*>(T->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE));
   for(int32 Y=0;Y<16;++Y)for(int32 X=0;X<8;++X)P[Y*16+X]=FColor(Grade*75,0,Grade*70,Grade*70);
   T->GetPlatformData()->Mips[0].BulkData.Unlock();T->UpdateResource();MID->SetTextureParameterValue(TEXT("ForestZoneMask"),T);
   const auto Image=SaveCapture(Name+FString::Printf(TEXT("_grade%d"),Grade));
   const double Changed=Difference(Baseline,Image,24,52),Untouched=Difference(Baseline,Image,80,104);
   C.Check(Name+FString::Printf(TEXT(" grade%d delta affected=%.3f protected=%.3f"),Grade,Changed,Untouched),Changed>=0 && Untouched>=0);
   Increasing&=Changed>=Last-.25;Last=Changed;Local&=Untouched<=1.5;Visible&=Changed>1;
  }
  C.Check(Name+TEXT(" three grades change actual rendered pixels"),Visible);
  C.Check(Name+TEXT(" three grades increase rendered difference"),Increasing);
  C.Check(Name+TEXT(" same mesh protected half stays unchanged"),Local);
  MID->SetScalarParameterValue(TEXT("ForestZoneEnabled"),0);const auto Restored=SaveCapture(Name+TEXT("_restored"));
  C.Check(Name+TEXT(" disabled field restores rendered baseline"),Difference(Baseline,Restored,24,104)>=0 && Difference(Baseline,Restored,24,104)<=1);
  if(Fixture==0)
  {
   Subject->SetVisibility(false);
   auto* Instances=NewObject<UInstancedStaticMeshComponent>(SubjectActor);SubjectActor->AddInstanceComponent(Instances);
   Instances->SetStaticMesh(Plane);Instances->SetMaterial(0,MID);Instances->InstancingRandomSeed=12345;
   Instances->SetCollisionEnabled(ECollisionEnabled::NoCollision);Instances->RegisterComponent();
   for(int32 Y=0;Y<8;++Y)for(int32 X=0;X<8;++X)Instances->AddInstance(FTransform(FQuat::Identity,FVector(-175+X*50,-175+Y*50,0),FVector(.45)));
   MID->SetScalarParameterValue(TEXT("ForestZoneEnabled"),1);MID->SetScalarParameterValue(TEXT("ForestDensityEnabled"),1);
   MID->SetTextureParameterValue(TEXT("ForestZoneMask"),Black);const auto Dense=SaveCapture(TEXT("grass_density_original"));
   double Prior=0;bool DensityIncreasing=true,DensityLocal=true;
   for(int32 Grade=1;Grade<=3;++Grade)
   {
    auto* T=Texture(FColor(0,0,0,0),16);auto* P=static_cast<FColor*>(T->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE));
    for(int32 Y=0;Y<16;++Y)for(int32 X=0;X<8;++X)P[Y*16+X]=FColor(0,Grade*60,0,0);
    T->GetPlatformData()->Mips[0].BulkData.Unlock();T->UpdateResource();MID->SetTextureParameterValue(TEXT("ForestZoneMask"),T);
    const auto Image=SaveCapture(FString::Printf(TEXT("grass_density_grade%d"),Grade));
    const double Delta=Difference(Dense,Image,24,52),Remote=Difference(Dense,Image,80,104);
    C.Check(FString::Printf(TEXT("grass density grade%d delta=%.3f protected=%.3f"),Grade,Delta,Remote),Delta>=0 && Remote>=0);
    DensityIncreasing&=Delta>=Prior-.25;Prior=Delta;DensityLocal&=Remote<=1.5;
   }
   C.Check(TEXT("Rendered grass thinning increases without changing instance count/collision"),DensityIncreasing&&Prior>1&&Instances->GetInstanceCount()==64&&Instances->GetCollisionEnabled()==ECollisionEnabled::NoCollision);
   C.Check(TEXT("Grass thinning leaves protected half unchanged"),DensityLocal);
   MID->SetTextureParameterValue(TEXT("ForestZoneMask"),Black);const auto DenseRestored=SaveCapture(TEXT("grass_density_restored"));
   C.Check(TEXT("Grass density reset restores pixels"),Difference(Dense,DenseRestored,24,104)>=0&&Difference(Dense,DenseRestored,24,104)<=1);
   Instances->DestroyComponent();Subject->SetVisibility(true);
  }
 }
 // Real 3D assets, stationary camera and clock. Test the shader on instanced geometry.
 Subject->SetVisibility(false);
 Floor->SetVisibility(false);
 const FRotator View(-55,-90,0);
 for(const TCHAR* Asset:{TEXT("Foliage/SM_Grass_Medium"),TEXT("Foliage/SM_Bush_01_WIP"),TEXT("Trees/SM_Tree_A_01")})
 {
  auto* Model=LoadObject<UStaticMesh>(nullptr,*(FString(TEXT("/Game/DreamscapeSeries/DreamscapeTower/Meshes/"))+Asset));
  C.Check(FString(TEXT("Load "))+Asset,Model!=nullptr);if(!Model)continue;
  const auto Box=Model->GetBounds();const double Width=Box.SphereRadius*2.4;
  Capture->OrthoWidth=Width;
  Camera->SetActorLocationAndRotation(Box.Origin-View.Vector()*Width*1.4,View);
  auto* Component=NewObject<UInstancedStaticMeshComponent>(SubjectActor);SubjectActor->AddInstanceComponent(Component);
  Component->SetStaticMesh(Model);Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Component->InstancingRandomSeed=37;Component->RegisterComponent();Component->SetWorldTransform(FTransform::Identity);
  Component->AddInstance(FTransform::Identity);
  const auto Name=Model->GetName();
  auto* Env=W->SpawnActor<AForestZoneEnvironment>();
  auto Draw=[&](const FString& Suffix,FColor Channels,FColor Plant)
  {
   Env->Configure(Texture(Channels),FLinearColor(-3000,-3000,6000,0),Texture(Plant));
   return SaveCapture(Name+Suffix);
  };
  const FColor Empty(0,0,0,0);
  const auto Normal=Draw(TEXT("_normal"),Empty,Empty);
  const auto Wilt=Draw(TEXT("_wilt"),FColor(230,0,0,0),FColor(255,0,0,0));
  const auto Grow=Draw(TEXT("_growth"),Empty,FColor(0,255,0,0));
  const auto Gust=Draw(TEXT("_gust"),FColor(38,0,0,0),FColor(0,0,255,0));
  const auto Dead=Draw(TEXT("_dead"),FColor(255,0,0,0),FColor(0,0,0,255));
  const auto Reset=Draw(TEXT("_reset"),Empty,Empty);
  const double DW=Difference(Normal,Wilt,12,116),DG=Difference(Normal,Grow,12,116),
      DT=Difference(Normal,Gust,12,116),DD=Difference(Wilt,Dead,12,116),DR=Difference(Normal,Reset,12,116);
  C.Check(Name+FString::Printf(TEXT(" wilt %.3f growth %.3f gust %.3f wilt/dead %.3f reset %.3f"),DW,DG,DT,DD,DR),
     DW>.1 && DG>.1 && DT>.1 && DD>.1 && DR>=0 && DR<1);
  Env->Destroy();Component->DestroyComponent();
 }
 // At gameplay pitch, place the same live harvest actors beside real plants.
 // Feed the real spatial field to the scene; no postprocessing of the PNGs.
 auto* FieldZones=W->GetSubsystem<UForestWorldZones>();auto* Regions=W->GetSubsystem<UForestElementRegions>();
 if(FieldZones && Regions)
 {
  auto* Z=FieldZones;
  FString Table;FFileHelper::LoadFileToString(Table,*(FPaths::ProjectConfigDir()/TEXT("ForestZones.json")));
  C.Check(TEXT("Scene uses production presets"),FJsonObjectConverter::JsonObjectStringToUStruct(Table,&Z->Layout,0,0));
  Z->bLoaded=true;Z->Zones.Reset();Z->Layout.HomeCenter=FVector(-3000,0,0);
  Regions->FireRadius=1000;Regions->WaterRadius=1000;
  Capture->OrthoWidth=285;Capture->PostProcessSettings.AutoExposureBias=-1.4f;
  auto* Bed=NewObject<UInstancedStaticMeshComponent>(SubjectActor);SubjectActor->AddInstanceComponent(Bed);
  Bed->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Game/DreamscapeSeries/DreamscapeTower/Meshes/Foliage/SM_Grass_Medium")));
  Bed->SetCollisionEnabled(ECollisionEnabled::NoCollision);Bed->InstancingRandomSeed=601;
  Bed->RegisterComponent();Bed->SetWorldTransform(FTransform::Identity);
  for(int32 I=0;I<16;++I)
  {
   const double A=I*2.399963,R=54+13*(I%5);
   Bed->AddInstance(FTransform(FRotator(0,33*I,0),FVector(R*FMath::Cos(A),R*FMath::Sin(A),0),FVector(.48)));
  }
  const TCHAR* Assets[]={
   TEXT("/Game/Biomes/PNB_Enchanted_Forest/Models/Environment/SM_Env_Mushroom_01"),
   TEXT("/Game/Biomes/PNB_Enchanted_Forest/Models/Environment/SM_Env_Mushroom_02"),
   TEXT("/Game/Corals2/Meshes/Shells_Shell1_SM"),TEXT("/Game/Corals2/Meshes/Shells_Shell2_SM"),
   TEXT("/Game/Corals2/Meshes/Shells_Shell3_SM")};
  for(int32 Case=0;Case<static_cast<int32>(UE_ARRAY_COUNT(Assets));++Case)
  {
   const bool WaterCase=Case>=2;
   const FString Region=WaterCase?TEXT("water"):Case==1?TEXT("wind"):TEXT("fire");
   const FString Label=Case<=2?Region:Region+FString::FromInt(Case-1);
   Z->Zones.Reset();
   for(int32 Part=0;Part<3;++Part)
   {
    FForestWorldZone Zone;Zone.ProductionAnchorId=Region;Zone.Center=FVector(-280,500,0);
    Zone.ZoneId=FName(*(Region+(Part==0?TEXT("_entry_safe"):Part==1?TEXT("_gather_a"):TEXT("_gather_b"))));
    Zone.EntryDirection=FVector2D(-1,0);Zone.bProtected=Part==0;Zone.ProductionRadius=1000;Z->Zones.Add(Zone);
   }
   Bed->SetVisibility(!WaterCase);
   Floor->SetVisibility(true);Floor->SetWorldLocation(FVector(0,0,-1));Floor->SetWorldScale3D(FVector(7));
   Floor->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,WaterCase?Water:TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")));
   auto* Item=W->SpawnActor<AForestElementResource>();
   auto* Model=LoadObject<UStaticMesh>(nullptr,Assets[Case]);
   if(!Model){C.Check(TEXT("Harvest capture asset"),false);break;}
   const auto B=Model->GetBounds();
   const double Scale=WaterCase?37.5/FMath::Max(B.BoxExtent.X,B.BoxExtent.Y):42.5/B.BoxExtent.Z;
   Item->Mesh->SetStaticMesh(Model);Item->SetActorScale3D(FVector(Scale));
   Item->RestLocation=FVector(0,0,(WaterCase?10:2)-(B.Origin.Z-B.BoxExtent.Z)*Scale);
   Item->SetActorLocation(Item->RestLocation);Item->bWaterShell=WaterCase;Item->ResourceId=Region+TEXT("_probe");
   Z->BeginResourceDay(1);Z->RegisterResource(Item,Region,1);Z->Growing.Reset();
   Camera->SetActorLocationAndRotation(FVector(0,0,30)-View.Vector()*650,View);
   auto State=[&](const TCHAR* Id)
   {
    Z->Layout.Controls.Reset();
    if(*Id)
    {
     FForestZoneControlRow Row;Row.ZoneId=Z->Zones[1].ZoneId;Row.TargetDay=1;Row.bEnabled=true;
     Row.State.MapStateId=Id;Row.State.ResourceAvailabilityScale=0;Z->Layout.Controls.Add(Row);
    }
    Z->ApplyResources();Z->ApplyEnvironment();
    C.Check(Label+TEXT(" interaction ")+Id,Item->bZoneAvailable==(!*Id) && Item->GetActorEnableCollision()==(!*Id));
   };
   const auto InitialPose=Item->GetActorTransform();
   State(TEXT(""));const auto Start=SaveCapture(Label+TEXT("_site_normal"));
   TArray<TArray<FColor>> Damaged;
   for(const TCHAR* Id:{TEXT("weakened_s3"),TEXT("disturbed_s3"),TEXT("inactive_s3")})
   {
    State(Id);
    auto* Spent=Cast<UMaterialInstanceDynamic>(Item->Mesh->GetMaterial(0));
    UTexture* Diffuse=nullptr;
    const FName Param(WaterCase?TEXT("Diffuse"):TEXT("Main_Color"));
    auto* Original=Model->GetMaterial(0);
    C.Check(Label+TEXT(" original pigment pattern ")+Id,Spent && Original &&
     Original->GetTextureParameterValue(FMaterialParameterInfo(Param),Diffuse) && Diffuse &&
     Spent->K2_GetTextureParameterValue(TEXT("Surface"))==Diffuse);
    if(!WaterCase)
    {
     const FVector Stem(0,0,B.Origin.Z-B.BoxExtent.Z);
     C.Check(Label+TEXT(" anchored stem ")+Id,
       InitialPose.TransformPosition(Stem).Equals(Item->GetActorTransform().TransformPosition(Stem),.01));
    }
    const auto Changed=SaveCapture(Label+TEXT("_site_")+Id);
    const double D=Difference(Start,Changed,24,104);
    bool Distinct=true;
    for(const auto& Other:Damaged)Distinct&=Difference(Changed,Other,48,80)>.2;
    if(!Damaged.IsEmpty())C.Check(Label+FString::Printf(TEXT(" distinct site %s"),Id),Distinct);
    Damaged.Add(Changed);
    C.Check(Label+FString::Printf(TEXT(" %s site delta %.3f"),Id,D),D>1);
   }
   State(TEXT("overgrown_s3"));
   const auto Excess=SaveCapture(Label+TEXT("_site_excess_s3"));
   C.Check(Label+TEXT(" excess and weakened site pixels are identical"),
     Damaged.Num()>0 && Excess.Num()==128*128 && Excess==Damaged[0]);
   State(TEXT(""));const auto Back=SaveCapture(Label+TEXT("_site_reset"));
   C.Check(Label+TEXT(" restored harvest pose"),InitialPose.Equals(Item->GetActorTransform()));
   const double Recovery=Difference(Start,Back,24,104);
   C.Check(Label+FString::Printf(TEXT(" site restored delta %.3f"),Recovery),Recovery>=0 && Recovery<1);
   Item->Destroy();
  }
 }
 else C.Check(TEXT("Site subsystems available"),false);
 W->DestroyWorld(false);return C.Report();
#else
 return TEXT("{\"passed\":false,\"error\":\"development checks unavailable\"}");
#endif
}

TArray<UMaterialExpression*> UForestEnvironmentValidation::CreateAttributeBridge(UMaterial* Material,bool bWater)
{
#if WITH_EDITOR
 if(!Material)return {};
 auto* Root=Material->GetExpressionInputForProperty(MP_MaterialAttributes);if(!Root || !Root->Expression)return {};
 auto* Get=Cast<UMaterialExpressionGetMaterialAttributes>(UMaterialEditingLibrary::CreateMaterialExpression(Material,UMaterialExpressionGetMaterialAttributes::StaticClass(),-900,0));
 auto* Set=Cast<UMaterialExpressionSetMaterialAttributes>(UMaterialEditingLibrary::CreateMaterialExpression(Material,UMaterialExpressionSetMaterialAttributes::StaticClass(),-200,0));
 if(!Get || !Set)return {};
 Get->Desc=TEXT("ForestZoneEnvironment_v2");Set->Desc=Get->Desc;
 Get->MaterialAttributes.Connect(Root->OutputIndex,Root->Expression);
 if(Set->Inputs.IsEmpty())Set->Inputs.SetNum(1);Set->Inputs[0]=*Root;
 TArray<EMaterialProperty> Properties={MP_BaseColor,MP_Roughness};
 if(bWater){Properties.Add(MP_Normal);Properties.Add(MP_Opacity);}else Properties.Add(MP_OpacityMask);
 for(const auto Property:Properties){Get->CreateOrGetOutputAttribute(Property);Set->CreateOrGetInputAttribute(Property);}
 Root->Connect(0,Set);return {Get,Set};
#else
 return {};
#endif
}

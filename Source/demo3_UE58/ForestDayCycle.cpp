#include "ForestDayCycle.h"
#include "ForestAlchemy.h"
#include "ForestFrontEnd.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/SkyLight.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"

#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
namespace
{
 FAutoConsoleCommandWithWorldArgsAndOutputDevice DayPreviewCommand(
  TEXT("Forest.DayPreview"),
  TEXT("Preview the day cycle. Usage: Forest.DayPreview day|dusk|night|deep|off"),
  FConsoleCommandWithWorldArgsAndOutputDeviceDelegate::CreateLambda(
   [](const TArray<FString>& Args, UWorld* World, FOutputDevice& Output)
   {
    if (Args.Num() != 1)
    {
     Output.Log(TEXT("Usage: Forest.DayPreview day|dusk|night|deep|off"));
     return;
    }
    if (!World || !World->IsGameWorld() || !World->HasBegunPlay())
    {
     Output.Log(TEXT("Start a game or a PIE session before using Forest.DayPreview."));
     return;
    }
    auto* Cycle = World->GetSubsystem<UForestDayCycle>();
    if (!Cycle || !Cycle->SetPreview(Args[0]))
    {
     Output.Log(TEXT("Usage: Forest.DayPreview day|dusk|night|deep|off"));
     return;
    }
    Output.Logf(TEXT("Forest.DayPreview: %s (%.0f seconds displayed)"), *Args[0], Cycle->GetDisplayedSeconds());
   }));
}

bool UForestDayCycle::SetPreview(const FString& Stage)
{
 using namespace ForestDay;
 const FString Key = Stage.ToLower();
 if (Key == TEXT("day")) PreviewSeconds = 0.;
 else if (Key == TEXT("dusk")) PreviewSeconds = (Dusk + Moonlight) / 2;
 else if (Key == TEXT("night")) PreviewSeconds = (Moonlight + DeepNight) / 2;
 else if (Key == TEXT("deep")) PreviewSeconds = FadeEnd;
 else if (Key == TEXT("off")) PreviewSeconds.Reset();
 else return false;

 if (!bCapturedDaylight) CaptureDaylight();
 LastApplied = FMath::Min(GetDisplayedSeconds(), FadeEnd);
 ApplyLighting(LastApplied);
 return true;
}
#endif

TStatId UForestDayCycle::GetStatId() const
{
 RETURN_QUICK_DECLARE_CYCLE_STAT(UForestDayCycle, STATGROUP_Tickables);
}

void UForestDayCycle::Tick(float)
{
 if (!GetWorld()->IsGameWorld() || !GetWorld()->HasBegunPlay()) return;
 auto* Alchemy = GetWorld()->GetSubsystem<UForestAlchemy>();
 if (!Alchemy || Alchemy->IsCampaignCompleted()) return;

 // A paused menu suspends world time. Measure from the first confirmed departure instead.
 const bool CanProbe = UForestFrontEnd::Playing(this) && Clock.Departure < 0;
 const int Presence = CanProbe ? Alchemy->GetCabinPresence() : -1;
 const bool WasRunning = Clock.Departure >= 0;
 const auto PreviousPhase = Clock.Phase();
 Clock.Update(Alchemy->GetDay(), Presence, FPlatformTime::Seconds());
 if (!WasRunning && Clock.Departure >= 0)
 {
  if (!bCapturedDaylight) CaptureDaylight();
  UE_LOG(LogTemp, Display, TEXT("Forest day %d: left cabin, clock started"), Clock.Day);
 }
 if (PreviousPhase != Clock.Phase() || (WasRunning && Clock.Departure < 0))
 {
  UE_LOG(LogTemp, Display, TEXT("Forest day %d: phase %d at %.1fs"), Clock.Day, int32(Clock.Phase()), Clock.Elapsed);
 }
 const double Seconds = FMath::Min(GetDisplayedSeconds(), ForestDay::FadeEnd);
 if (Seconds == LastApplied || (Seconds > LastApplied && Seconds - LastApplied < .25 && Seconds < ForestDay::FadeEnd)) return;
 ApplyLighting(Seconds);
 LastApplied = Seconds;
}

void UForestDayCycle::CaptureDaylight()
{
 bCapturedDaylight = true;
 UWorld* World = GetWorld();
 Sun = Cast<ADirectionalLight>(UGameplayStatics::GetActorOfClass(World, ADirectionalLight::StaticClass()));
 Ambient = Cast<ASkyLight>(UGameplayStatics::GetActorOfClass(World, ASkyLight::StaticClass()));
 Fog = Cast<AExponentialHeightFog>(UGameplayStatics::GetActorOfClass(World, AExponentialHeightFog::StaticClass()));
 if (Sun.IsValid())
 {
  auto* Light = Sun->FindComponentByClass<UDirectionalLightComponent>();
  DayRotation = Sun->GetActorRotation();
  SunColor = Light->GetLightColor();
  SunIntensity = Light->Intensity;
  Light->SetMobility(EComponentMobility::Movable);
 }
 if (Ambient.IsValid())
 {
  auto* Sky = Ambient->GetLightComponent();
  AmbientColor = Sky->GetLightColor();
  AmbientIntensity = Sky->Intensity;
  if (Sky->Mobility == EComponentMobility::Static) Sky->SetMobility(EComponentMobility::Movable);
 }
 if (Fog.IsValid())
 {
  auto* Haze = Fog->GetComponent();
  FogColor = Haze->FogInscatteringLuminance;
  ScatteringColor = Haze->DirectionalInscatteringLuminance;
  if (Haze->Mobility == EComponentMobility::Static) Haze->SetMobility(EComponentMobility::Movable);
 }

 // DemoMap uses the engine sky sphere. Keep its daytime material intact for the next morning.
 for (TActorIterator<AActor> It(World); It; ++It)
 {
  if (It->GetClass()->GetFName() != TEXT("BP_Sky_Sphere_C")) continue;
  auto* Mesh = It->FindComponentByClass<UStaticMeshComponent>();
  if (!Mesh || !Mesh->GetMaterial(0)) continue;
  SkyMesh = Mesh;
  DaySky = Mesh->GetMaterial(0);
  // A dynamic material cannot have another dynamic material as its parent.
  SkyMaterial = UMaterialInstanceDynamic::Create(DaySky->GetMaterial(), this);
  SkyMaterial->CopyMaterialUniformParameters(DaySky);
  break;
 }
 FActorSpawnParameters Params;
 Params.ObjectFlags |= RF_Transient;
 Grade = World->SpawnActor<APostProcessVolume>(Params);
 if (Grade.IsValid())
 {
  Grade->bUnbound = true;
  Grade->Priority = 100;
  Grade->BlendWeight = 0;
  Grade->Settings.bOverride_ColorGain = true;
 }
 UE_LOG(LogTemp, Display, TEXT("Forest daylight: sun=%d skylight=%d fog=%d sphere=%d grade=%d"),
  Sun.IsValid(), Ambient.IsValid(), Fog.IsValid(), SkyMesh.IsValid(), Grade.IsValid());
}

void UForestDayCycle::ApplyLighting(double Seconds)
{
 using namespace ForestDay;
 auto Blend = [Seconds](double From, double To)
 {
  return float(FMath::SmoothStep(From, To, Seconds));
 };
 const float Afternoon = Blend(0, Dusk);
 const float Sunset = Blend(Dusk, (Dusk + Moonlight) / 2);
 const float Night = Blend((Dusk + Moonlight) / 2, Moonlight);
 const float Dark = Blend(DeepNight, FadeEnd);
 auto Mix = [=](auto Morning, auto Evening, auto BlueHour, auto Midnight)
 {
  return FMath::Lerp(FMath::Lerp(Morning, Evening, Sunset), FMath::Lerp(BlueHour, Midnight, Dark), Night);
 };
 const FLinearColor Amber(1.f,.42f,.16f), Lavender(.43f,.46f,1.f), MidnightBlue(.27f,.36f,.62f);
 if (Sun.IsValid())
 {
  auto* Light = Sun->FindComponentByClass<UDirectionalLightComponent>();
  FRotator Rotation = DayRotation;
  Rotation.Pitch = Mix(FMath::Lerp(DayRotation.Pitch, -22., Afternoon), -4., -32., -32.);
  Sun->SetActorRotation(Rotation);
  Light->SetLightColor(Mix(SunColor, Amber, Lavender, MidnightBlue));
  Light->SetIntensity(SunIntensity * Mix(1.f - .2f*Afternoon, .46f, .16f, .025f));
 }
 if (Ambient.IsValid())
 {
  auto* Sky = Ambient->GetLightComponent();
  Sky->SetLightColor(Mix(AmbientColor, FLinearColor(1,.68f,.5f), Lavender, MidnightBlue));
  Sky->SetIntensity(AmbientIntensity * Mix(1.f, .65f, .34f, .06f));
 }
 const FLinearColor Horizon = Mix(FogColor, FLinearColor(.85f,.29f,.12f), FLinearColor(.078f,.08f,.24f), FLinearColor(.008f,.013f,.032f));
 if (Fog.IsValid())
 {
  Fog->GetComponent()->SetFogInscatteringColor(Horizon);
  Fog->GetComponent()->SetDirectionalInscatteringColor(Mix(ScatteringColor, Amber, Lavender*.14f, MidnightBlue*.03f));
 }
 if (SkyMesh.IsValid() && SkyMaterial)
 {
  if (Seconds <= 0) SkyMesh->SetMaterial(0, DaySky);
  else
  {
   if (SkyMesh->GetMaterial(0) != SkyMaterial) SkyMesh->SetMaterial(0, SkyMaterial);
   auto SkyColor = [&](FName Parameter, FLinearColor Evening, FLinearColor Blue, FLinearColor Deep)
   {
    FLinearColor Original = FLinearColor::White;
    DaySky->GetVectorParameterValue(FMaterialParameterInfo(Parameter), Original);
    SkyMaterial->SetVectorParameterValue(Parameter, Mix(Original, Evening, Blue, Deep));
   };
   SkyColor(TEXT("Zenith Color"), FLinearColor(.18f,.11f,.33f), FLinearColor(.015f,.018f,.085f), FLinearColor(.002f,.003f,.009f));
   SkyColor(TEXT("Horizon color"), Amber, FLinearColor(.12f,.11f,.34f), FLinearColor(.01f,.014f,.034f));
   SkyColor(TEXT("Cloud color"), FLinearColor(1,.45f,.26f), Lavender*.15f, MidnightBlue*.02f);
   if (Sun.IsValid()) SkyMaterial->SetVectorParameterValue(TEXT("Light direction"), FLinearColor(-Sun->GetActorForwardVector()));
   SkyMaterial->SetScalarParameterValue(TEXT("Sun height"), Mix(float(-DayRotation.Pitch/90.), .04f, -.8f, -1.f));
   float Brightness = 0;
   DaySky->GetScalarParameterValue(FMaterialParameterInfo(TEXT("Sun brightness")), Brightness);
   SkyMaterial->SetScalarParameterValue(TEXT("Sun brightness"), Brightness * (1 - Night));
   SkyMaterial->SetScalarParameterValue(TEXT("Stars brightness"), Night * (1.5f - Dark*.8f));
  }
 }
 if (Grade.IsValid())
 {
  Grade->BlendWeight = Sunset;
  Grade->Settings.ColorGain = FVector4(FMath::Lerp(1., .73 - Dark*.31, double(Night)),
   FMath::Lerp(.94, .78 - Dark*.32, double(Night)), FMath::Lerp(.88, 1. - Dark*.43, double(Night)), 1.);
 }
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FForestDayLightingTest, "Forest.DayCycle.Lighting",
 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FForestDayLightingTest::RunTest(const FString&)
{
 UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, TEXT("ForestDayLightingTest"));
 if (!TestNotNull(TEXT("Test world"), World)) return false;
 auto* SunActor = World->SpawnActor<ADirectionalLight>();
 auto* SunLight = SunActor->FindComponentByClass<UDirectionalLightComponent>();
 auto* SkyLight = World->SpawnActor<ASkyLight>()->GetLightComponent();
 auto* Haze = World->SpawnActor<AExponentialHeightFog>()->GetComponent();
 auto* Cycle = World->GetSubsystem<UForestDayCycle>();
 if (!TestNotNull(TEXT("Day cycle subsystem"), Cycle))
 {
  World->DestroyWorld(false);
  return false;
 }
 const float Morning = SunLight->Intensity;
 const float SkyMorning = SkyLight->Intensity;
 const auto OriginalRotation = SunActor->GetActorRotation();
 const auto OriginalFog = Haze->FogInscatteringLuminance;
 Cycle->CaptureDaylight();
 Cycle->ApplyLighting((ForestDay::Dusk + ForestDay::Moonlight) / 2);
 TestTrue(TEXT("Warm dusk"), SunLight->GetLightColor().R > SunLight->GetLightColor().B);
 Cycle->ApplyLighting(ForestDay::Moonlight);
 const float MoonIntensity = SunLight->Intensity;
 TestTrue(TEXT("Cool moonlight"), SunLight->GetLightColor().B > SunLight->GetLightColor().R);
 Cycle->ApplyLighting(ForestDay::FadeEnd);
 TestTrue(TEXT("Deep night is darker"), SunLight->Intensity < MoonIntensity && MoonIntensity < Morning);
 TestTrue(TEXT("Sky dims"), SkyLight->Intensity < SkyMorning);
 Cycle->ApplyLighting(0);
 TestEqual(TEXT("Daylight restored"), SunLight->Intensity, Morning);
 TestEqual(TEXT("Skylight restored"), SkyLight->Intensity, SkyMorning);
 TestTrue(TEXT("Sun direction restored"), OriginalRotation.Equals(SunActor->GetActorRotation()));
 TestTrue(TEXT("Fog restored"), OriginalFog.Equals(Haze->FogInscatteringLuminance));
 World->DestroyWorld(false);
 return true;
}
#endif

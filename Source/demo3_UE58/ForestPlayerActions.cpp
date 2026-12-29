#include "ForestIsometricPlayer.h"
#include "ForestGatherAnim.h"
#include "ForestGatherMotion.h"
#include "ForestClimbContact.h"
#include "ForestElementRegions.h"
#include "ForestHarvestMagic.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
 bool ClimbNormalAllowed(const FHitResult& Hit)
 {
  // These cliff meshes have overhanging skirts/bands before the vertical face.
  // Keep the general limit unchanged and still reject horizontal undersides.
  const auto* Mesh=Cast<UStaticMeshComponent>(Hit.GetComponent());
  const bool ExtendedOverhang=(Mesh && Mesh->GetStaticMesh() && (Mesh->GetStaticMesh()->GetName()==TEXT("SM_Cliff_04") || Mesh->GetStaticMesh()->GetName()==TEXT("SM_Cliff_02")))
   || (Hit.GetComponent() && Hit.GetComponent()->ComponentHasTag(TEXT("ForestClimbOverhang")));
  return Hit.ImpactNormal.Z<.65f && Hit.ImpactNormal.Z>(ExtendedOverhang?-.65f:-.2f);
 }
 bool NaturalClimbSurface(const FHitResult& Hit)
 {
  auto* Component=Hit.GetComponent();auto* Actor=Hit.GetActor();
  if(!Component || !Actor || Component->Mobility!=EComponentMobility::Static || Component->ComponentHasTag(TEXT("ForestNoClimb")) || Actor->ActorHasTag(TEXT("ForestNoClimb")))return false;
  if(Actor->IsHidden())return false;
  // Landscape collision components need not be drawn themselves. A hidden
  // static mesh, however, must not leave a climbable wall in its old place.
  if(const auto* VisibleMesh=Cast<UStaticMeshComponent>(Component))
   if(!VisibleMesh->GetStaticMesh() || !VisibleMesh->IsVisible() || VisibleMesh->bHiddenInGame)return false;
  if(Component->ComponentHasTag(TEXT("ForestClimbable")) || Actor->ActorHasTag(TEXT("ForestClimbable")))return true;
  if(Actor->GetClass()->GetName().Contains(TEXT("Landscape")))return true;
  const auto* Mesh=Cast<UStaticMeshComponent>(Component);if(!Mesh || !Mesh->GetStaticMesh())return false;
  const FString Name=Mesh->GetStaticMesh()->GetName();
  return Name.Contains(TEXT("Rock")) || Name.Contains(TEXT("Cliff")) || Name.Contains(TEXT("Terrain")) || Name.Contains(TEXT("Ground")) || Name.Contains(TEXT("Boulder"));
 }
 bool SameClimbPiece(const FHitResult& A,const FHitResult& B)
 {
  return A.GetComponent()==B.GetComponent() && A.Item==B.Item;
 }
}

void UForestIsometricPlayer::InitializeActions()
{
 // Called by the component constructor: hard references retain the assets in cooks.
 for(const TCHAR* Name:{TEXT("GatherCrouchedStart"),TEXT("GatherCrouchedLoop"),TEXT("GatherCrouchedEnd")})
 {
  const FString Path=FString::Printf(TEXT("/Game/Characters/Actions/AS_%s.AS_%s"),Name,Name);
  ConstructorHelpers::FObjectFinder<UAnimSequence> Asset(*Path);GatherAnimations.Add(Asset.Object);
 }
 for(const TCHAR* Name:{TEXT("ClimbIdle"),TEXT("ClimbUpLoop"),TEXT("ClimbDown"),TEXT("ClimbLeft"),TEXT("ClimbRight"),TEXT("ClimbTop")})
 {
  const FString Path=FString::Printf(TEXT("/Game/Characters/Actions/AS_%s.AS_%s"),Name,Name);
  ConstructorHelpers::FObjectFinder<UAnimSequence> Asset(*Path);ClimbAnimations.Add(Asset.Object);
 }
}

void UForestIsometricPlayer::PlayAction(UAnimSequence* Animation,bool Loop)
{
 auto* C=Character.Get();if(!C || !Animation || ActiveActionAnimation==Animation)return;
 ActiveActionAnimation=Animation;C->GetMesh()->PlayAnimation(Animation,Loop);
 if(auto* Instance=C->GetMesh()->GetSingleNodeInstance())Instance->SetPlayRate(1.f);
}
void UForestIsometricPlayer::RestoreLocomotion()
{
 ActiveActionAnimation=nullptr;
 if(auto* C=Character.Get())
 {
  if(bSwimming)C->GetMesh()->PlayAnimation(SwimmingAnimation,true);
  else {C->GetMesh()->SetAnimationMode(EAnimationMode::AnimationBlueprint);C->GetMesh()->SetAnimInstanceClass(WalkingAnimClass);}
 }
}
bool UForestIsometricPlayer::BeginGather(AForestElementResource* Resource)
{
 auto* C=Character.Get();if(!C || !IsValid(Resource) || Resource->bCollected || ActionBusy() || MenuOpen())return false;
 auto* Bag=GetWorld()->GetSubsystem<UForestHarvestMagic>();
 if(!Bag || !Bag->HasBagSpace())return false;
 if(!bSwimming && !C->GetCharacterMovement()->IsMovingOnGround())return false;
 auto* Mesh=C->GetMesh();
 if(!Mesh)return false;
 if(bSwimming)
 {
  // Continue the stroke already in progress. Never play a standing pickup on water.
  auto* Stroke=Mesh->GetSingleNodeInstance();
  if(!Stroke || !SwimmingAnimation || Stroke->GetCurrentAsset()!=SwimmingAnimation)return false;
  GatherSwimRate=Stroke->GetPlayRate();
 }
 else for(int32 I=0;I<3;++I)
  if(!GatherAnimations.IsValidIndex(I) || !GatherAnimations[I] || GatherAnimations[I]->GetPlayLength()<=0)return false;
 auto* Regions=GetWorld()->GetSubsystem<UForestElementRegions>();if(!Regions || !Regions->CanHarvestResource(C,bSwimming,Resource))return false;
 GatheringResource=Resource;bGathering=true;bGatherInWater=bSwimming;bGatherAnimationStarted=false;ActionAge=-FMath::Clamp(GatherHighlightDuration,.05f,.5f);
 Resource->SetHarvestHighlighted(true);
 C->GetCharacterMovement()->StopMovementImmediately();C->ConsumeMovementInputVector();
 // Keep the existing camera/controller direction. Only the visible body reaches toward the target.
 const FVector Direction=(Resource->GetActorLocation()-C->GetActorLocation()).GetSafeNormal2D();
 GatherMeshOffset=Mesh->GetRelativeLocation();
 GatherFacingStart=Mesh->GetRelativeRotation().Quaternion();
 GatherFacingTarget=Direction.IsNearlyZero()?GatherFacingStart:
  C->GetActorQuat().Inverse()*FRotator(0,Direction.Rotation().Yaw-90.f,0).Quaternion();
 return true;
}
void UForestIsometricPlayer::FinishGather(bool Commit)
{
 auto* Resource=GatheringResource.Get();if(Resource)Resource->SetHarvestHighlighted(false);GatheringResource.Reset();bGathering=false;bGatherAnimationStarted=false;
 if(auto* C=Character.Get())
 {
  auto* Mesh=C->GetMesh();
  // LeaveWater / UpdateSwimming already own the new transform on a shore crossing.
  if(bGatherInWater==bSwimming)
  {
   Mesh->SetRelativeLocation(GatherMeshOffset);
   Mesh->SetRelativeRotation(GatherFacingStart);
   if(bGatherInWater)
   {
    if(auto* Stroke=Mesh->GetSingleNodeInstance())Stroke->SetPlayRate(GatherSwimRate);
   }
   else if(Mesh->GetAnimClass()==UForestGatherAnim::StaticClass())
    Mesh->SetAnimInstanceClass(WalkingAnimClass);
  }
  else Mesh->SetRelativeRotation(FRotator(0,-90,0));
  if(Commit)if(auto* Regions=GetWorld()->GetSubsystem<UForestElementRegions>())Regions->CollectResource(C,bSwimming,Resource);
 }
}

bool UForestIsometricPlayer::IsClimbCapsuleClear(const FVector& Position,UPrimitiveComponent* Ignore) const
{
 auto* C=Character.Get();if(!C)return false;
 auto* Capsule=C->GetCapsuleComponent();
 FCollisionQueryParams Query(SCENE_QUERY_STAT(ForestClimbClearance),false,C);
 if(Ignore)Query.AddIgnoredComponent(Ignore);
 return !GetWorld()->OverlapBlockingTestByChannel(Position,FQuat::Identity,Capsule->GetCollisionObjectType(),
  FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius(),Capsule->GetScaledCapsuleHalfHeight()),Query);
}
void UForestIsometricPlayer::RestoreClimbCollision()
{
 if(auto* C=Character.Get())if(auto* Surface=ClimbSurface.Get(true))
  C->GetCapsuleComponent()->IgnoreComponentWhenMoving(Surface,bClimbSurfaceWasIgnored);
 ClimbSurface.Reset();bClimbSurfaceWasIgnored=false;
}
bool UForestIsometricPlayer::FindSafeClimbExit(FVector& Position) const
{
 auto* C=Character.Get();if(!C)return false;
 Position=C->GetActorLocation();if(IsClimbCapsuleClear(Position))return true;
 auto* Capsule=C->GetCapsuleComponent();
 FCollisionQueryParams Query(SCENE_QUERY_STAT(ForestClimbExit),false,C);
 if(ClimbSurface.IsValid())Query.AddIgnoredComponent(ClimbSurface.Get());
 const auto Shape=FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius(),Capsule->GetScaledCapsuleHalfHeight());
 const FVector Outward=ClimbNormal.GetSafeNormal2D();
 if(Outward.IsNearlyZero())return false;
 const FVector Side=FVector::CrossProduct(FVector::UpVector,Outward);
 const auto Clear=[&](double Distance,double Lateral,double Lift)
 {
  const FVector Candidate=C->GetActorLocation()+Outward*Distance+Side*Lateral+FVector(0,0,Lift);
  FHitResult Block;
  if(IsClimbCapsuleClear(Candidate) && !GetWorld()->SweepSingleByChannel(Block,C->GetActorLocation(),Candidate,FQuat::Identity,Capsule->GetCollisionObjectType(),Shape,Query))
  {
   // The full capsule deliberately ignores the held rock only along the
   // path. A sideways escape must never take the torso through an outcrop.
   if(Lateral!=0. || Lift<0.)
   {
    FCollisionQueryParams Body(SCENE_QUERY_STAT(ForestClimbExitCore),false,C);
    const auto Core=FCollisionShape::MakeSphere(FMath::Min(14.f,Capsule->GetScaledCapsuleRadius()*.35f));
    for(float Height:{-24.f,0.f,24.f})
    {
     const FVector Offset(0,0,Height);
     if(GetWorld()->SweepSingleByChannel(Block,C->GetActorLocation()+Offset,Candidate+Offset,FQuat::Identity,Capsule->GetCollisionObjectType(),Core,Body))return false;
    }
   }
   Position=Candidate;return true;
  }
  return false;
 };
 for(float Lift:{0.f,24.f,48.f})for(float Distance=8.f;Distance<=160.f;Distance+=8.f)
  if(Clear(Distance,0.,Lift))return true;
 // Lateral clearance is for releasing a trapped climber, never for jumping
 // sideways between wall components during normal traversal.
 return bClimbExitPending && ForestClimbContact::AlternateExit(Capsule->GetScaledCapsuleRadius(),Clear);
}
bool UForestIsometricPlayer::SetClimbCollisionSurface(UPrimitiveComponent* Surface)
{
 auto* C=Character.Get();if(!C || !IsValid(Surface) || Surface->Mobility!=EComponentMobility::Static)return false;
 if(ClimbSurface==Surface)return true;
 // Never restore the old component while the capsule is still embedded in it.
 // During a seam transition there is still exactly one component on our list.
 if(ClimbSurface.IsValid() && !IsClimbCapsuleClear(C->GetActorLocation(),Surface))
 {
  FVector Exit;if(!FindSafeClimbExit(Exit))return false;
  FHitResult Block;C->GetCharacterMovement()->SafeMoveUpdatedComponent(Exit-C->GetActorLocation(),C->GetActorQuat(),true,Block);
  if(!IsClimbCapsuleClear(C->GetActorLocation(),Surface))return false;
 }
 RestoreClimbCollision();
 auto* Capsule=C->GetCapsuleComponent();bClimbSurfaceWasIgnored=Capsule->GetMoveIgnoreComponents().Contains(Surface);
 ClimbSurface=Surface;Capsule->IgnoreComponentWhenMoving(Surface,true);return true;
}
void UForestIsometricPlayer::MoveClimbing(const FVector& Delta,const FQuat& Rotation,FHitResult& Hit)
{
 auto* C=Character.Get();if(!C)return;
 // Independent world queries deliberately do NOT copy the capsule's movement
 // ignore list. A small torso core still blocks going through the rock itself;
 // the full capsule continues sweeping against every other component.
 FCollisionQueryParams Query(SCENE_QUERY_STAT(ForestClimbBodyCore),false,C);
 const auto* Capsule=C->GetCapsuleComponent();
 const auto Core=FCollisionShape::MakeSphere(FMath::Min(14.f,Capsule->GetScaledCapsuleRadius()*.35f));
 float Fraction=1.f;FHitResult CoreHit;
 if(!Delta.IsNearlyZero())for(float Height:{-24.f,0.f,24.f})
 {
  FHitResult Block;const FVector Start=C->GetActorLocation()+FVector(0,0,Height);
  if(GetWorld()->SweepSingleByChannel(Block,Start,Start+Delta,FQuat::Identity,Capsule->GetCollisionObjectType(),Core,Query) && Block.Time<Fraction)
  {Fraction=FMath::Max(0.f,Block.Time-.01f);CoreHit=Block;}
 }
 C->GetCharacterMovement()->SafeMoveUpdatedComponent(Delta*Fraction,Rotation,true,Hit);
 if(Fraction<1.f && !Hit.bBlockingHit)Hit=CoreHit;
}
bool UForestIsometricPlayer::FindClimbSurface(const FVector& Position,const FVector& Direction,FHitResult& Hit,bool bRequireContact) const
{
 auto* C=Character.Get();if(!C)return false;
 // Use the detailed surface for grip queries, independently of movement
 // ignores. A broad convex collision hull can span empty space in a cliff.
 FCollisionQueryParams Query(SCENE_QUERY_STAT(ForestClimbWall),true,C);
 const FVector Forward=Direction.GetSafeNormal2D();if(Forward.IsNearlyZero())return false;
 const FVector Right=FVector::CrossProduct(FVector::UpVector,Forward);
 const auto* Capsule=C->GetCapsuleComponent();
 const double Radius=Capsule->GetScaledCapsuleRadius();
 const double Reach=ForestClimbContact::Reach(Radius,bRequireContact);
 const auto Sample=[&](const FVector& Start,FHitResult& Out)
 {
  return GetWorld()->LineTraceSingleByChannel(Out,Start,Start+Forward*Reach,Capsule->GetCollisionObjectType(),Query)
   && !Out.bStartPenetrating && NaturalClimbSurface(Out) && ClimbNormalAllowed(Out)
   && ForestClimbContact::InReach(Radius,bRequireContact,Out.Distance,FVector::DotProduct(Out.ImpactNormal,-Forward));
 };
 // The centre must see rock. A side ray by itself is not a handhold.
 FHitResult Centre;if(!Sample(Position,Centre))return false;
 FVector Normal=Centre.ImpactNormal;int32 Count=1;
 for(const FVector2D Offset:{FVector2D(0,32),FVector2D(0,-28),FVector2D(-Radius*.55,12),FVector2D(Radius*.55,12)})
 {
  FHitResult Support;
  if(!Sample(Position+Right*Offset.X+FVector::UpVector*Offset.Y,Support))continue;
  if(!ForestClimbContact::ConfirmsCentre(SameClimbPiece(Centre,Support),
   FVector::DotProduct(Support.ImpactNormal,Centre.ImpactNormal),
   FVector::DotProduct(Support.ImpactPoint-Centre.ImpactPoint,Centre.ImpactNormal)))continue;
  Normal+=Support.ImpactNormal;++Count;
 }
 if(Count<2)return false;
 Hit=Centre;Hit.ImpactNormal=Normal.GetSafeNormal();return true;
}
bool UForestIsometricPlayer::FindClimbCandidate(FHitResult& Hit) const
{
 auto* C=Character.Get();auto* PC=Player.Get();if(!C || !PC)return false;
 FVector Forward=C->GetActorForwardVector();
 if(ViewMode==EForestViewMode::Overhead)Forward=C->GetMesh()->GetRightVector();
 else if(!C->GetLastMovementInputVector().IsNearlyZero())Forward=C->GetLastMovementInputVector();
 else Forward=PC->GetControlRotation().Vector();
 Forward=Forward.GetSafeNormal2D();
 for(float Angle:{0.f,-20.f,20.f})
  if(FindClimbSurface(C->GetActorLocation(),Forward.RotateAngleAxis(Angle,FVector::UpVector),Hit))return true;
 return false;
}
void UForestIsometricPlayer::ToggleClimbing()
{
 if(bClimbing){StopClimbing();return;}
 auto* C=Character.Get();if(!C || bGathering || bSwimming || MenuOpen())return;
 if(ClimbReattachCooldown>0)return;
 ClimbRequestRemaining=ClimbInputBuffer;
 FHitResult Hit;if(FindClimbCandidate(Hit))BeginClimbing(Hit);
}
bool UForestIsometricPlayer::BeginClimbing(const FHitResult& Hit)
{
 auto* C=Character.Get();if(!C)return false;
 for(const auto& Animation:ClimbAnimations)if(!Animation)return false;
 if(!SetClimbCollisionSurface(Hit.GetComponent()))return false;
 // Align to a collision-safe contact before entering the climbing state.
 const auto* Capsule=C->GetCapsuleComponent();
 const FVector Outward=Hit.ImpactNormal.GetSafeNormal2D();
 const double Clearance=ForestClimbContact::StandOff(Capsule->GetScaledCapsuleRadius(),Hit.ImpactNormal.Z);
 const double Distance=FVector::DotProduct(C->GetActorLocation()-Hit.ImpactPoint,Outward);
 const FVector Correction=Outward*(Clearance-Distance);
 const FVector Before=C->GetActorLocation();
 FHitResult Contact;MoveClimbing(Correction,C->GetActorQuat(),Contact);
 FHitResult Grip;
 if(Contact.bStartPenetrating || !FindClimbSurface(C->GetActorLocation(),-Outward,Grip,true) || !SameClimbPiece(Hit,Grip))
 {
  FHitResult Back;MoveClimbing(Before-C->GetActorLocation(),C->GetActorQuat(),Back);
  RestoreClimbCollision();return false;
 }
 ClimbRequestRemaining=0;ClimbLostSurfaceAge=0;bCanClimb=false;bClimbExitPending=false;
 auto* Move=C->GetCharacterMovement();
 bSavedControllerYaw=C->bUseControllerRotationYaw;bSavedOrientToMovement=Move->bOrientRotationToMovement;
 C->bUseControllerRotationYaw=false;Move->bOrientRotationToMovement=false;
 C->StopJumping();C->ConsumeMovementInputVector();Move->StopMovementImmediately();Move->SetMovementMode(MOVE_Flying);
 ClimbNormal=Grip.ImpactNormal;bClimbing=true;bMantling=false;
 C->SetActorRotation((-ClimbNormal).GetSafeNormal2D().Rotation());C->GetMesh()->SetRelativeRotation(FRotator(0,-90,0));
 PlayAction(ClimbAnimations[0],true);
 return true;
}
void UForestIsometricPlayer::StopClimbing(bool bForce)
{
 if(!bClimbing){RestoreClimbCollision();return;}
 if(!bForce)if(auto* C=Character.Get())
 {
  FVector Exit;
  if(!FindSafeClimbExit(Exit)){bClimbExitPending=true;bMantling=false;ClimbProbeAge=.1f;return;}
  FHitResult Block;C->GetCharacterMovement()->SafeMoveUpdatedComponent(Exit-C->GetActorLocation(),C->GetActorQuat(),true,Block);
  if(!IsClimbCapsuleClear(C->GetActorLocation())){bClimbExitPending=true;bMantling=false;ClimbProbeAge=.1f;return;}
 }
 RestoreClimbCollision();bClimbExitPending=false;
 bClimbing=bMantling=false;
 ClimbRequestRemaining=0;ClimbReattachCooldown=.4f;ClimbLostSurfaceAge=0;bCanClimb=false;
 if(auto* C=Character.Get())
 {
  C->bUseControllerRotationYaw=bSavedControllerYaw;
  auto* Move=C->GetCharacterMovement();Move->bOrientRotationToMovement=bSavedOrientToMovement;
  Move->StopMovementImmediately();if(!bForce)Move->SetMovementMode(MOVE_Falling);
 }
 if(!bForce)RestoreLocomotion();
}
bool UForestIsometricPlayer::TryMantle(const FHitResult& Grip)
{
 auto* C=Character.Get();if(!C || !ClimbSurface.IsValid() || Grip.GetComponent()!=ClimbSurface.Get())return false;
 const auto* Capsule=C->GetCapsuleComponent();const float Half=Capsule->GetScaledCapsuleHalfHeight(),Radius=Capsule->GetScaledCapsuleRadius();
 const FVector Position=C->GetActorLocation(),Inward=-Grip.ImpactNormal.GetSafeNormal2D();
 FCollisionQueryParams Trace(SCENE_QUERY_STAT(ForestClimbLip),true,C);
 FHitResult Top;
 const auto Channel=Capsule->GetCollisionObjectType();
 // Confirm the lip on the held rock, then a continuous walkable landing.
 // A distant shelf behind an empty gap cannot start the pull-up.
 const double Step=Radius*.5;
 double PreviousZ=0.;
 for(int32 I=0;I<3;++I)
 {
  const FVector Probe=Grip.ImpactPoint+Inward*(12.+I*Step);
  if(!GetWorld()->LineTraceSingleByChannel(Top,Probe+FVector(0,0,Half+12.f),Probe-FVector(0,0,Half),Channel,Trace)
   || Top.bStartPenetrating || !NaturalClimbSurface(Top) || !C->GetCharacterMovement()->IsWalkable(Top))return false;
  if(I==0)
  {
   if(!SameClimbPiece(Grip,Top) || !ForestClimbContact::LipInReach(Half,Top.ImpactPoint.Z-Position.Z))return false;
  }
  else if(!ForestClimbContact::ContinuousTop(PreviousZ,Top.ImpactPoint.Z,Step))return false;
  PreviousZ=Top.ImpactPoint.Z;
 }
 FCollisionQueryParams Query(SCENE_QUERY_STAT(ForestClimbTop),false,C);
 const FVector End=Top.ImpactPoint+FVector(0,0,Half+5.f);
 const FVector Lift(Position.X,Position.Y,End.Z+6.f);
 const FCollisionShape Shape=FCollisionShape::MakeCapsule(Radius,Half);
 if(GetWorld()->OverlapBlockingTestByChannel(End,FQuat::Identity,Channel,Shape,Query))return false;
 if(ClimbSurface.IsValid())Query.AddIgnoredComponent(ClimbSurface.Get());
 FHitResult Block;
 if(GetWorld()->SweepSingleByChannel(Block,Position,Lift,FQuat::Identity,Channel,Shape,Query)
  || GetWorld()->SweepSingleByChannel(Block,Lift,End,FQuat::Identity,Channel,Shape,Query))return false;
 MantleStart=Position;MantleLift=Lift;MantleEnd=End;MantleAge=0;bMantling=true;
 PlayAction(ClimbAnimations[5],false);return true;
}
void UForestIsometricPlayer::UpdateActions(float DT,bool Blocked)
{
 auto* C=Character.Get();auto* PC=Player.Get();if(!C || !PC)return;
 auto* Move=C->GetCharacterMovement();
 ClimbReattachCooldown=FMath::Max(0.f,ClimbReattachCooldown-DT);
 if(!bClimbing)
 {
  if(Blocked || bGathering || bSwimming){ClimbRequestRemaining=0;bCanClimb=false;}
  else if(ClimbReattachCooldown<=0)
  {
   ClimbProbeAge-=DT;
   if(ClimbRequestRemaining>0 || ClimbProbeAge<=0)
   {
    ClimbProbeAge=.08f;FHitResult Candidate;bCanClimb=FindClimbCandidate(Candidate);
    if(bCanClimb && ClimbRequestRemaining>0)BeginClimbing(Candidate);
   }
   ClimbRequestRemaining=FMath::Max(0.f,ClimbRequestRemaining-DT);
  }
 }
 if(bGathering)
 {
  if(Blocked || bSwimming!=bGatherInWater || !GatheringResource.IsValid() || !GatheringResource->bZoneAvailable || (!bSwimming && !Move->IsMovingOnGround())){FinishGather(false);return;}
  C->ConsumeMovementInputVector();Move->StopMovementImmediately();ActionAge+=DT;
  const float Duration=FMath::Max(.2f,GatherDuration);
  const float Phase=ActionAge<0?ActionAge*.18f/FMath::Clamp(GatherHighlightDuration,.05f,.5f):ActionAge/Duration;
  auto* Mesh=C->GetMesh();
  Mesh->SetRelativeRotation(FQuat::Slerp(GatherFacingStart,GatherFacingTarget,ForestGatherMotion::Facing(Phase)));
  if(Phase<0)return;
  if(!bGatherAnimationStarted)
  {
   bGatherAnimationStarted=true;GatheringResource->SetHarvestHighlighted(false);
   if(!bGatherInWater)
   {
    auto Pose=Mesh->GetBoneSpaceTransforms();
    Mesh->SetAnimInstanceClass(UForestGatherAnim::StaticClass());
    if(auto* Anim=Cast<UForestGatherAnim>(Mesh->GetAnimInstance()))
    {
     Anim->Begin(GatherAnimations,MoveTemp(Pose));
     // InitAnim may have evaluated a reference pose before we supplied the
     // snapshot. Publish the entry pose even if this mesh has ticked already.
     Mesh->RefreshBoneTransforms();
    }
   }
  }
  if(bGatherInWater)
  {
   const float Dip=ForestGatherMotion::Dip(Phase);
   // Only dip the visible swimmer. Movement, capsule depth and camera stay on the surface.
   Mesh->SetRelativeLocation(GatherMeshOffset-FVector(0,0,9.f*Dip));
   if(auto* Stroke=Mesh->GetSingleNodeInstance())Stroke->SetPlayRate(FMath::Lerp(GatherSwimRate,1.05f,Dip));
  }
  else if(auto* Anim=Cast<UForestGatherAnim>(Mesh->GetAnimInstance()))Anim->SetPhase(Phase);
  else {FinishGather(false);return;}
  if(ActionAge>=Duration)FinishGather(true);
  return;
 }
 if(!bClimbing)return;
 if(Move->MovementMode!=MOVE_Flying)
 {
  // Another system has taken over movement. Keep its mode, but don't
  // leave our looping climb animation on a walking or falling character.
  auto* Action=C->GetMesh()->GetSingleNodeInstance();
  const bool OwnsPose=Action && ActiveActionAnimation && Action->GetCurrentAsset()==ActiveActionAnimation.Get();
  StopClimbing(true);
  if(OwnsPose)RestoreLocomotion();
  else ActiveActionAnimation=nullptr;
  return;
 }
 C->ConsumeMovementInputVector();Move->StopMovementImmediately();
 if(bClimbExitPending || !ClimbSurface.IsValid())
 {
  if(bClimbExitPending)
  {
   PlayAction(ClimbAnimations[0],true);
   if(auto* Animation=C->GetMesh()->GetSingleNodeInstance())Animation->SetPlaying(false);
   ClimbProbeAge-=DT;
   if(ClimbProbeAge>0.f)return;
  }
  StopClimbing();
  return;
 }
 if(Blocked){if(auto* Animation=C->GetMesh()->GetSingleNodeInstance())Animation->SetPlaying(false);return;}
 if(auto* Animation=C->GetMesh()->GetSingleNodeInstance())Animation->SetPlaying(true);
 if(bMantling)
 {
  MantleAge+=DT;const float Length=FMath::Max(.1f,ClimbAnimations[5]->GetPlayLength());
  const float Alpha=FMath::Clamp(MantleAge/Length,0.f,1.f);
  const FVector Position=Alpha<.55f?FMath::Lerp(MantleStart,MantleLift,Alpha/.55f):FMath::Lerp(MantleLift,MantleEnd,(Alpha-.55f)/.45f);
  FHitResult Hit;MoveClimbing(Position-C->GetActorLocation(),C->GetActorQuat(),Hit);
  if(Hit.bBlockingHit || Alpha>=1.f)StopClimbing();
  return;
 }
 const float Up=(PC->IsInputKeyDown(EKeys::W)?1.f:0.f)-(PC->IsInputKeyDown(EKeys::S)?1.f:0.f)+PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftY);
 const float Right=(PC->IsInputKeyDown(EKeys::D)?1.f:0.f)-(PC->IsInputKeyDown(EKeys::A)?1.f:0.f)+PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
 const FVector2D Axis=FVector2D(Right,Up).GetClampedToMaxSize(1.f);
 const FVector AlongUp=FVector::VectorPlaneProject(FVector::UpVector,ClimbNormal).GetSafeNormal();
 const FVector AlongRight=FVector::CrossProduct(FVector::UpVector,-ClimbNormal).GetSafeNormal();
 const FVector Delta=(AlongUp*Axis.Y+AlongRight*Axis.X)*ClimbSpeed*FMath::Min(DT,.05f);
 // Check the actual body position first. A proposed step (or a ledge
 // farther ahead) must never serve as proof that we are still attached.
 FHitResult Current;
 if(!FindClimbSurface(C->GetActorLocation(),-ClimbNormal,Current,true))
 {
  ClimbLostSurfaceAge+=DT;PlayAction(ClimbAnimations[0],true);
  if(ClimbLostSurfaceAge>=ClimbSurfaceGrace)StopClimbing();
  return;
 }
 ClimbLostSurfaceAge=0;
 FHitResult Surface=Current;
 if(!Delta.IsNearlyZero() && !FindClimbSurface(C->GetActorLocation()+Delta,-ClimbNormal,Surface,true))
 {
  if(Axis.Y>0 && TryMantle(Current))return;
  PlayAction(ClimbAnimations[0],true);return;
 }
 const FVector BeforeTransfer=C->GetActorLocation();
 if(!SetClimbCollisionSurface(Surface.GetComponent())){PlayAction(ClimbAnimations[0],true);return;}
 // A seam transfer can move the body to clear the old collision. Discard
 // the old prediction and re-probe before allowing another climbing step.
 if(!BeforeTransfer.Equals(C->GetActorLocation(),.1f)){PlayAction(ClimbAnimations[0],true);return;}
 const float Radius=C->GetCapsuleComponent()->GetScaledCapsuleRadius(),Half=C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
 const FVector Outward=Surface.ImpactNormal.GetSafeNormal2D();
 const double Clearance=ForestClimbContact::StandOff(Radius,Surface.ImpactNormal.Z);
 const double Distance=FVector::DotProduct(C->GetActorLocation()+Delta-Surface.ImpactPoint,Outward);
 const FVector Correction=Outward*FMath::Clamp((Clearance-Distance)*(1.-FMath::Exp(-18.*DT)),-220.*DT,220.*DT);
 ClimbNormal=FMath::VInterpTo(ClimbNormal,Surface.ImpactNormal,DT,12.f).GetSafeNormal();
 const FVector BeforeMove=C->GetActorLocation();
 FHitResult Hit;MoveClimbing(Delta+Correction,(-ClimbNormal).GetSafeNormal2D().Rotation().Quaternion(),Hit);
 // At a lip the full capsule can stop before the centre trace loses the wall.
 if(Axis.Y>0 && (Hit.bBlockingHit || !FindClimbSurface(C->GetActorLocation()+FVector(0,0,Half*.7f),-ClimbNormal,Surface,true)))
 {
  FHitResult Grip;
  if(FindClimbSurface(C->GetActorLocation(),-ClimbNormal,Grip,true) && TryMantle(Grip))return;
 }
 if(Axis.Y<0)
 {
  FHitResult Floor;FCollisionQueryParams Query(SCENE_QUERY_STAT(ForestClimbLand),false,C);
  if(GetWorld()->LineTraceSingleByChannel(Floor,C->GetActorLocation(),C->GetActorLocation()-FVector(0,0,Half+12),C->GetCapsuleComponent()->GetCollisionObjectType(),Query) && Move->IsWalkable(Floor)){StopClimbing();return;}
 }
 const float ActualSpeed=FVector::VectorPlaneProject(C->GetActorLocation()-BeforeMove,ClimbNormal).Size()/FMath::Max(DT,.001f);
 const int32 Index=Axis.IsNearlyZero() || ActualSpeed<3.f?0:FMath::Abs(Axis.Y)>=FMath::Abs(Axis.X)?(Axis.Y>0?1:2):(Axis.X<0?3:4);
 PlayAction(ClimbAnimations[Index],true);
 if(auto* Animation=C->GetMesh()->GetSingleNodeInstance())Animation->SetPlayRate(Index==0?1.f:Index==1?FMath::Clamp(ActualSpeed*ClimbAnimations[1]->GetPlayLength()/70.f,.25f,2.8f):FMath::Clamp(ActualSpeed/ClimbSpeed,.25f,1.35f));
}

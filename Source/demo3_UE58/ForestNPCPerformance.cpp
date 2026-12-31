#include "ForestNPCPerformance.h"
#include "ForestGesture.h"
#include "GameFramework/Character.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimSequence.h"
#include "Engine/SkeletalMesh.h"
#include "Misc/PackageName.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"
UForestNPCPerformance::UForestNPCPerformance()
{
 PrimaryComponentTick.bCanEverTick=true;
 for(const FString Person:{TEXT("Morganna"),TEXT("Natta"),TEXT("Fawnia")})
 for(const FString Action:{TEXT("greet"),TEXT("explain"),TEXT("think"),TEXT("inspect"),TEXT("warm"),TEXT("firm")})
 {
  const FString Path=TEXT("/Game/Characters/Dialogue/")+Person+TEXT("/AS_")+Action;
  if(!FPackageName::DoesPackageExist(Path))continue;
  ConstructorHelpers::FObjectFinder<UAnimSequence> Asset(*(Path+TEXT(".AS_")+Action));
  if(Asset.Object)Clips.Add(FName(*(Person+TEXT(".")+Action)),Asset.Object);
 }
}
UForestNPCPerformance* UForestNPCPerformance::Ensure(AActor* Actor)
{
 if(!Actor)return nullptr;if(auto* C=Actor->FindComponentByClass<UForestNPCPerformance>())return C;
 auto* C=NewObject<UForestNPCPerformance>(Actor);Actor->AddInstanceComponent(C);C->RegisterComponent();return C;
}
void UForestNPCPerformance::BeginConversation(){EndConversation();Active=true;Cue(TEXT("greet"));}
void UForestNPCPerformance::EndConversation(){Active=false;Pending=NAME_None;Last=NAME_None;NextCueAt=0;Restore();}
void UForestNPCPerformance::Cue(FName Action)
{
 if(!Active || Action.IsNone() || Action==TEXT("neutral"))return;
 if(Action!=TEXT("greet") && Action!=TEXT("explain") && Action!=TEXT("think") && Action!=TEXT("inspect") && Action!=TEXT("warm") && Action!=TEXT("firm"))return;
 auto* C=Cast<ACharacter>(GetOwner());if(!C)return;
 if(C->GetVelocity().SizeSquared()>25)
 {
  Pending=Action;PendingUntil=GetWorld()->GetTimeSeconds()+.7;return;
 }
 auto* M=C->GetMesh();if(!M || !M->GetSkeletalMeshAsset())return;
 const FString Identity=GetOwner()->GetClass()->GetPathName();
 const FString Person=Identity.Contains(TEXT("Natta"))?TEXT("Natta"):Identity.Contains(TEXT("Fawnia"))?TEXT("Fawnia"):Identity.Contains(TEXT("WanderTest"))?TEXT("Morganna"):TEXT("");
 const auto* Found=Clips.Find(FName(*(Person+TEXT(".")+Action.ToString())));
 if(!Found || !*Found || (*Found)->GetSkeleton()!=M->GetSkeletalMeshAsset()->GetSkeleton())return;
 const double Now=GetWorld()->GetTimeSeconds();
 if(Playing || Now<NextCueAt)
 {
  if(Pending!=TEXT("inspect") || Now>=PendingUntil)
  {Pending=Action;PendingUntil=NextCueAt+.7;}
  return;
 }
 // Do not mechanically repeat the same gesture on every answer.
 if(Action==Last && Action!=TEXT("inspect") && Now-LastAt<8)return;
 Mesh=M;PreviousMode=uint8(M->GetAnimationMode());PreviousInstance=M->GetAnimInstance();
 if(auto* Node=M->GetSingleNodeInstance()){PreviousAsset=Node->GetCurrentAsset();PreviousTime=Node->GetCurrentTime();PreviousRate=Node->GetPlayRate();PreviousLoop=Node->IsLooping();PreviousPlaying=Node->IsPlaying();}
 bWideBrim=Person==TEXT("Morganna");
 Accent=Person==TEXT("Natta")?.8f:Person==TEXT("Fawnia")?1.1f:1.f;
 Pending=NAME_None;
 Playing=*Found;Last=Action;LastAt=Now;M->PlayAnimation(Playing,false);
 if(auto* Node=M->GetSingleNodeInstance();Node && !Node->PostEvaluateAnimEvent.IsBound())
  Node->PostEvaluateAnimEvent.BindDynamic(this,&UForestNPCPerformance::ApplyGesture);
 EndsAt=Now+Playing->GetPlayLength();NextCueAt=EndsAt+1.2;
}
// UE evaluates the single-node sequence before flipping the component buffers.
// Touch only this component's own short clips. Do not edit the source animation,
// the actor transform, the physics capsule or any finger's local pose.
void UForestNPCPerformance::ApplyGesture()
{
 if(!Active || !Mesh || !Playing || !GetOwner() || !Mesh->GetSkeletalMeshAsset())return;
 auto* Node=Mesh->GetSingleNodeInstance();
 if(!Node || Node->GetCurrentAsset()!=Playing)return;
 const bool Greet=Last==TEXT("greet"),Inspect=Last==TEXT("inspect"),Explain=Last==TEXT("explain");
 if(!Greet && !Inspect && !Explain)return;
 const double Phase=Node->GetCurrentTime()/FMath::Max(.001f,Playing->GetPlayLength());
 if(Phase<=0 || Phase>=1)return;
 const auto Angles=ForestGesture::Sample(Phase,Accent,Greet,Inspect,Explain,bWideBrim);
 const auto& Ref=Mesh->GetSkeletalMeshAsset()->GetRefSkeleton();
 auto& Bones=Mesh->GetEditableComponentSpaceTransforms();
 if(Bones.Num()!=Ref.GetNum())return;
 const FVector Right=Mesh->GetComponentTransform().InverseTransformVectorNoScale(GetOwner()->GetActorRightVector()).GetSafeNormal();
 if(Right.IsNearlyZero())return;
 auto RotateChain=[&](int32 Root,const FQuat& Turn)
 {
  if(!Bones.IsValidIndex(Root) || Turn.ContainsNaN())return;
  const FVector Origin=Bones[Root].GetTranslation();
  for(int32 I=Root;I<Bones.Num();++I)
  {
   if(I!=Root && !Ref.BoneIsChildOf(I,Root))continue;
   auto& B=Bones[I];
   B.SetTranslation(Origin+Turn.RotateVector(B.GetTranslation()-Origin));
   B.SetRotation((Turn*B.GetRotation()).GetNormalized());
  }
 };
 if(Greet || Inspect)
 {
  // The original head track was authored about local Y. On these rigs that
  // rolls the hat sideways. Undo exactly that local rotation before bowing.
  const int32 Head=Mesh->GetBoneIndex(TEXT("head"));
  if(Bones.IsValidIndex(Head))
  {
   const double OldPitch=Accent*(Greet?9*FMath::Sin(2*PI*Phase):12)*FMath::Square(FMath::Sin(PI*Phase));
   const FQuat Original=Bones[Head].GetRotation();
   const FQuat Undo=Original*FRotator(-OldPitch,0,0).Quaternion()*Original.Inverse();
   RotateChain(Head,FQuat(Right,FMath::DegreesToRadians(Angles.Bow))*Undo);
  }
 }
 if(Inspect || Explain)
 {
  // A small shoulder lead precedes the elbow. Keep the original wrist and
  // fingers together as a rigid subtree, independent of the rig's local axes.
  RotateChain(Mesh->GetBoneIndex(TEXT("upperarm_l")),FQuat(Right,-FMath::DegreesToRadians(Angles.Arm)));
  RotateChain(Mesh->GetBoneIndex(TEXT("lowerarm_l")),FQuat(Right,-FMath::DegreesToRadians(Angles.Elbow)));
 }
}

void UForestNPCPerformance::Restore()
{
 if(Mesh && Playing)
 {
  if(auto* Node=Mesh->GetSingleNodeInstance();Node && Node->PostEvaluateAnimEvent.IsBoundToObject(this))
   Node->PostEvaluateAnimEvent.Unbind();
  // An external animation system taking control owns restoration from then on.
  if(auto* Node=Mesh->GetSingleNodeInstance();Node && Node->GetCurrentAsset()==Playing)
  {Mesh->SetAnimationMode(EAnimationMode::Type(PreviousMode));if(PreviousMode==uint8(EAnimationMode::AnimationBlueprint) && PreviousInstance)Mesh->SetAnimInstanceClass(PreviousInstance->GetClass());
   if(PreviousMode==uint8(EAnimationMode::AnimationSingleNode) && PreviousAsset){Mesh->SetAnimation(PreviousAsset);if(auto* Previous=Mesh->GetSingleNodeInstance()){Previous->SetPosition(PreviousTime,false);Previous->SetPlayRate(PreviousRate);Previous->SetLooping(PreviousLoop);Previous->SetPlaying(PreviousPlaying);}}}
 }
 Playing=nullptr;Mesh=nullptr;PreviousInstance=nullptr;PreviousAsset=nullptr;
}
void UForestNPCPerformance::TickComponent(float DT,ELevelTick Tick,FActorComponentTickFunction* Function)
{
 Super::TickComponent(DT,Tick,Function);if(!Active)return;
 if(!GetOwner()){EndConversation();return;}
 const double Now=GetWorld()->GetTimeSeconds();
 if(Now>PendingUntil)Pending=NAME_None;
 // Braking at the start of a conversation must not cancel later replies.
 if(GetOwner()->GetVelocity().SizeSquared()>25)
 {
  if(Playing){Restore();NextCueAt=Now+.12;}
  return;
 }
 if(Playing && Now>=EndsAt)Restore();
 if(!Playing && !Pending.IsNone() && Now>=NextCueAt){const FName Next=Pending;Pending=NAME_None;Cue(Next);}
}
void UForestNPCPerformance::EndPlay(const EEndPlayReason::Type Reason){EndConversation();Super::EndPlay(Reason);}

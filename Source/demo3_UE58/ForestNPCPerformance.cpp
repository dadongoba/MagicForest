#include "ForestNPCPerformance.h"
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
 auto* C=Cast<ACharacter>(GetOwner());if(!C || C->GetVelocity().SizeSquared()>25)return;
 auto* M=C->GetMesh();if(!M || !M->GetSkeletalMeshAsset())return;
 const FString Identity=GetOwner()->GetClass()->GetPathName();
 const FString Person=Identity.Contains(TEXT("Natta"))?TEXT("Natta"):Identity.Contains(TEXT("Fawnia"))?TEXT("Fawnia"):Identity.Contains(TEXT("WanderTest"))?TEXT("Morganna"):TEXT("");
 const auto* Found=Clips.Find(FName(*(Person+TEXT(".")+Action.ToString())));
 if(!Found || !*Found || (*Found)->GetSkeleton()!=M->GetSkeletalMeshAsset()->GetSkeleton())return;
 const double Now=GetWorld()->GetTimeSeconds();
 if(Playing || Now<NextCueAt){Pending=Action;return;}
 // Do not mechanically repeat the same gesture on every answer.
 if(Action==Last && Action!=TEXT("inspect") && Now-LastAt<8)return;
 Mesh=M;PreviousMode=uint8(M->GetAnimationMode());PreviousInstance=M->GetAnimInstance();
 if(auto* Node=M->GetSingleNodeInstance()){PreviousAsset=Node->GetCurrentAsset();PreviousTime=Node->GetCurrentTime();PreviousRate=Node->GetPlayRate();PreviousLoop=Node->IsLooping();PreviousPlaying=Node->IsPlaying();}
 Playing=*Found;Last=Action;LastAt=Now;M->PlayAnimation(Playing,false);
 EndsAt=Now+Playing->GetPlayLength();NextCueAt=EndsAt+1.2;
}
void UForestNPCPerformance::Restore()
{
 if(Mesh && Playing)
 {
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
 if(!GetOwner() || GetOwner()->GetVelocity().SizeSquared()>25){EndConversation();return;}
 const double Now=GetWorld()->GetTimeSeconds();if(Playing && Now>=EndsAt)Restore();
 if(!Playing && !Pending.IsNone() && Now>=NextCueAt){const FName Next=Pending;Pending=NAME_None;Cue(Next);}
}
void UForestNPCPerformance::EndPlay(const EEndPlayReason::Type Reason){EndConversation();Super::EndPlay(Reason);}

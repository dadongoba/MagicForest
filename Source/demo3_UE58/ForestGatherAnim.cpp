#include "ForestGatherAnim.h"
#include "ForestGatherMotion.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimationPoseData.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"

namespace ForestGather
{
 enum class ERule : uint8 { Follow, PreserveLength, KeepLocal };
 struct FProxy final : FAnimInstanceProxy
 {
  explicit FProxy(UAnimInstance* Instance):FAnimInstanceProxy(Instance){}
  // The owning instance retains the assets. All proxy writes go through
  // GetProxyOnGameThread, which waits for any outstanding animation worker.
  UAnimSequence* Clips[3]={};
  TArray<FTransform> EntryPose;
  TArray<ERule> Rules;
  float Phase=0.f;
  void Configure(const FReferenceSkeleton& Bones)
  {
   Rules.Init(ERule::Follow,Bones.GetNum());
   for(int32 I=0;I<Bones.GetNum();++I)
   {
    const FName Bone=Bones.GetBoneName(I);
    const int32 Parent=Bones.GetParentIndex(I);
    // Keep the complete hand subtree, not just a fixed list of finger names.
    // A neutral local wrist still follows its animated parent in world space.
    if(Bone==TEXT("hand_r") || Bone==TEXT("hand_l") ||
       (Parent!=INDEX_NONE && Rules[Parent]==ERule::KeepLocal))
     Rules[I]=ERule::KeepLocal;
    else if(Bone==TEXT("upperarm_l") || Bone==TEXT("upperarm_r") ||
            Bone==TEXT("lowerarm_l") || Bone==TEXT("lowerarm_r") ||
            Bone==TEXT("clavicle_l") || Bone==TEXT("clavicle_r"))
     Rules[I]=ERule::PreserveLength;
    else if(Bone==TEXT("lowerarm_twist_01_l") || Bone==TEXT("lowerarm_twist_01_r") ||
            Bone==TEXT("upperarm_twist_01_l") || Bone==TEXT("upperarm_twist_01_r"))
     Rules[I]=ERule::KeepLocal;
   }
  }
  static void Sample(FPoseContext& Out,UAnimSequence* Clip,float Ratio)
  {
   Out.ResetToRefPose();
   FAnimationPoseData Data(Out);
   Clip->GetAnimationPose(Data,FAnimExtractContext(double(FMath::Clamp(Ratio,0.f,1.f))*Clip->GetPlayLength()));
  }
  virtual bool Evaluate(FPoseContext& Out) override
  {
   if(!Clips[0] || !Clips[1] || !Clips[2]){Out.ResetToRefPose();return true;}
   const auto S=ForestGatherMotion::Ground(Phase);
   Sample(Out,Clips[S.First],S.TimeA);
   FPoseContext Next(Out);
   if(S.Second!=S.First)Sample(Next,Clips[S.Second],S.TimeB);
   const auto& Bones=Out.Pose.GetBoneContainer();
   for(const auto Bone:Out.Pose.ForEachBoneIndex())
   {
    // Compact pose indices change with LOD; masks and snapshots use mesh indices.
    const int32 Index=Bones.MakeMeshPoseIndex(Bone).GetInt();
    const auto& Bind=Bones.GetRefPoseTransform(Bone);
    const FTransform& Initial=EntryPose.IsValidIndex(Index) && !EntryPose[Index].ContainsNaN()?
     EntryPose[Index]:Bind;
    auto& Value=Out.Pose[Bone];
    const ERule Rule=Rules.IsValidIndex(Index)?Rules[Index]:ERule::Follow;
    if(Rule==ERule::KeepLocal){Value=Initial;continue;}
    FTransform Target=Value;
    if(S.Second!=S.First)Target.Blend(Value,Next.Pose[Bone],S.Blend);
    if(Rule==ERule::PreserveLength)
    {
     Target.SetTranslation(Initial.GetTranslation());
     Target.SetScale3D(Initial.GetScale3D());
    }
    if(Target.ContainsNaN())Target=Initial;
    Value.Blend(Initial,Target,S.Weight);
    Value.NormalizeRotation();
   }
   return true;
  }
 };
}

FAnimInstanceProxy* UForestGatherAnim::CreateAnimInstanceProxy(){return new ForestGather::FProxy(this);}
void UForestGatherAnim::DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy){delete Proxy;}
void UForestGatherAnim::Begin(const TArray<TObjectPtr<UAnimSequence>>& Clips,TArray<FTransform>&& LocalPose)
{
 auto& Proxy=GetProxyOnGameThread<ForestGather::FProxy>();
 auto* Mesh=GetSkelMeshComponent();
 if(Clips.Num()<3 || !Mesh || !Mesh->GetSkeletalMeshAsset())return;
 Sources=Clips;
 Proxy.EntryPose=MoveTemp(LocalPose);
 Proxy.Configure(Mesh->GetSkeletalMeshAsset()->GetRefSkeleton());
 for(int32 I=0;I<3;++I)Proxy.Clips[I]=Sources[I].Get();
}
void UForestGatherAnim::SetPhase(float NormalizedTime)
{
 GetProxyOnGameThread<ForestGather::FProxy>().Phase=NormalizedTime;
}

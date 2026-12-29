#pragma once
#include <algorithm>

// One clock drives animation, pickup and cancellation. No source asset edits.
namespace ForestGatherMotion
{
 inline float Ramp(float T,float Start,float End)
 {
  const float X=std::clamp((T-Start)/(End-Start),0.f,1.f);
  return X*X*(3.f-2.f*X);
 }
 struct FSample
 {
  int First,Second;
  float TimeA,TimeB,Blend,Weight;
 };
 inline FSample Ground(float Phase)
 {
  const float T=std::clamp(Phase,0.f,1.f);
  const float Start=std::min(1.f,T/.33f);
  const float Reach=std::clamp((T-.25f)/.5f,0.f,1.f);
  const float Recover=std::max(0.f,(T-.67f)/.33f);
  const float Weight=Ramp(T,0.f,.12f)*(1.f-Ramp(T,.86f,1.f));
  if(T<.25f)return {0,0,Start,Start,0,Weight};
  if(T<.33f)return {0,1,Start,Reach,Ramp(T,.25f,.33f),Weight};
  if(T<.67f)return {1,1,Reach,Reach,0,Weight};
  if(T<.75f)return {1,2,Reach,Recover,Ramp(T,.67f,.75f),Weight};
  return {2,2,Recover,Recover,0,Weight};
 }
 inline float Dip(float Phase)
 {
  return Ramp(Phase,0.f,.45f)*(1.f-Ramp(Phase,.48f,1.f));
 }
 inline float Facing(float Phase)
 {
  return Ramp(Phase,-.18f,.18f)*(1.f-Ramp(Phase,.72f,1.f));
 }
}

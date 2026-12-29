#include "ForestGatherMotion.h"
#include <cassert>
#include <cmath>
#include <cstdio>

using namespace ForestGatherMotion;

// Three synthetic, deliberately mismatched tracks exercise both crossfades.
static float Pose(float Phase)
{
 const auto S=Ground(Phase);
 const float A=S.First*10.f+S.TimeA;
 const float B=S.Second*10.f+S.TimeB;
 return (A+(B-A)*S.Blend)*S.Weight;
}
int main()
{
 int Seen=0;
 for(int I=0;I<=10000;++I)
 {
  const float Phase=float(I)/10000;
  const auto S=Ground(Phase);
  assert(S.First>=0 && S.First<=S.Second && S.Second<=2);
  for(float V:{S.TimeA,S.TimeB,S.Weight,S.Blend,Dip(Phase),Facing(Phase)})
   assert(std::isfinite(V)&&V>=0.f&&V<=1.000001f);
  if(I)assert(std::abs(Pose(Phase)-Pose(Phase-.0001f))<.04f);
  if(S.First==S.Second && S.Weight>.99f)Seen|=1<<S.First;
 }
 assert(Seen==7);
 assert(Pose(0)==0 && Pose(1)==0 && Dip(-.18f)==0 && Dip(1)==0);
 assert(Dip(.46f)==1 && Facing(-.18f)==0 && Facing(1)==0);
 for(int Hz:{15,24,30,60,90,120})
 for(float Duration:{.2f,.6f,1.f,1.33f,2.f})
 {
  float T=-.18f;
  while(T<Duration)
  {
   T+=1.f/Hz;
   const float Phase=T/Duration;
   if(T<0)assert(Dip(Phase)==0 && Ground(Phase).Weight==0);
  }
  assert(Dip(T/Duration)==0 && Facing(T/Duration)==0 && Ground(T/Duration).Weight==0);
 }
 std::puts("PASS: 10001 phases, three clips, two crossfades, 30 duration/frame-rate combinations");
}

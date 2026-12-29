#include "ForestClimbContact.h"
#include <cassert>
#include <cmath>
#include <cstdio>

int main()
{
 using namespace ForestClimbContact;
 // Only a wall inside the smaller envelope can support an ongoing climb.
 assert(InReach(42,false,80,1));
 assert(!InReach(42,true,80,1));
 assert(!InReach(42,true,61,1));
 assert(InReach(42,true,44,1));
 assert(!InReach(42,false,101,1));
 assert(!InReach(42,false,35,.26));
 assert(!InReach(42,true,0,1));
 assert(!ConfirmsCentre(false,1,0));
 assert(!ConfirmsCentre(true,.3,0));
 assert(!ConfirmsCentre(true,.9,17));
 assert(ConfirmsCentre(true,.92,-6));
 int count=0;
 for(int i=-649;i<=649;++i)
 {
  const double Z=i/1000.;
  const double Facing=std::sqrt(1.-Z*Z);
  for(double Radius:{34.,42.,50.})
  {
   const double Gap=StandOff(Radius,Z);
   // Uphill and downhill: hold both the current torso and a 50ms step.
   assert(Gap<=Radius+8.);
   assert(Gap*Facing-24.*std::abs(Z)>=std::min(14.,Radius*.35)+2.99);
   assert(InReach(Radius,true,Gap,Facing));
   for(double Sign:{-1.,1.})
   {
    const double Step=Sign*110.*.05;
    assert(InReach(Radius,true,Gap+Step*Z/Facing,Facing));
   }
   ++count;
  }
 }
 assert(LipInReach(96,62));
 assert(!LipInReach(96,150));
 assert(!LipInReach(96,-50));
 assert(ContinuousTop(60,68,21));
 assert(!ContinuousTop(60,-20,21));
 assert(!ContinuousTop(60,91,21));
 int Attempts=0;
 assert(!AlternateExit(42.,[&](double Back,double Side,double Down){
  ++Attempts;
  assert(Back>=0. && Down<=0. && std::abs(Side)<=84. && std::abs(Down)<=84.);
  return false;
 }));
 assert(Attempts==45);
 for(double Direction:{-1.,1.})
 {
  assert(AlternateExit(42.,[&](double Back,double Side,double Down){
   if(Side*Direction<=0. || Down!=0. || Back<22.)return false;
   // Sweep a circle past the near corner of a four-centimetre half-width post.
   for(int I=0;I<=100;++I)
   {
    const double T=I*.01;
    if(std::hypot(60.-T*Back,std::max(0.,T*std::abs(Side)-4.))<=42.)return false;
   }
   return true;
  }));
 }
 assert(AlternateExit(42.,[](double Back,double Side,double Down){
  return Side==0. && Back>22. && Down<=-50.;
 }));
 std::printf("PASS: %d incline/radius cases plus near/far grips, seams and ledge continuity\n",count);
}

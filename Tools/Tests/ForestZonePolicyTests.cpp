#include "ForestZonePolicy.h"
#include <cassert>
#include <iostream>
#include <limits>
#include <vector>
int main()
{
 using namespace ForestZonePolicy;
 for(double Radius:{4000.,6000.})
 {
  assert(WithinProduction(Radius*Radius,Radius));
  assert(!WithinProduction((Radius+1)*(Radius+1),Radius));
  assert(!WithinProduction(1.e10,Radius));
 }
 assert(WithinProduction(100,0)); // Unbounded synthetic test fixture.
 for(bool Water:{false,true})
 {
  auto C=Channels(Water,.5,.8,.6,.4,.2);
  assert(C.Wilt==.4 && C.Loss==.3);
  assert(C.Turbidity==(Water?.2:0.) && C.Agitation==(Water?.1:0.));
  auto Protected=Channels(Water,0,1,1,1,1);
  assert(!Protected.Wilt && !Protected.Loss && !Protected.Turbidity && !Protected.Agitation);
 }
 constexpr double Cos60=.5;
 assert(Classify(10,0,Cos60)==Part::Entry);
 assert(Classify(0,10,Cos60)==Part::A);
 assert(Classify(0,-10,Cos60)==Part::B);
 assert(Classify(-10,0,Cos60)==Part::A); // Stable back boundary tie.
 assert(Classify(0,0,Cos60)==Part::Entry);
 assert(Classify(1,std::sqrt(3.),Cos60)==Part::Entry);
 // Neutral state leaves every existing candidate available at every hash.
 const std::vector<std::uint32_t> Hashes={0,1,0x7fffffff,0x80000000,0xffffffff};
 for(auto Hash:Hashes)for(int I=0;I<150;++I)assert(Available(false,true,1,Hash,I,-1));
 assert(!Available(false,false,1,0,0,-1));
 assert(!Available(false,true,0,0,0,-1));
 assert(Available(false,true,.5,0x7fffffff,0,-1));
 assert(!Available(false,true,.5,0x80000000,0,-1));
 assert(Available(false,true,1,0,1,2));
 assert(!Available(false,true,1,0,2,2));
 assert(Available(true,false,0,0xffffffff,150,0)); // Entry/reserve protection.
 assert(!Available(false,true,std::numeric_limits<double>::quiet_NaN(),0,0,-1));
 // The DemoMap capture contains only six wind A sites, all of which used to
 // survive the 80% per-ID filter. Fire A used to retain 4/11 at both 60% and 40%.
 assert(ReceiptQuota(6,true,.8f)==5);
 assert(ReceiptQuota(11,true,.6f)==7 && ReceiptQuota(11,true,.4f)==4);
 assert(ReceiptQuota(5,true,.8f)==4 && ReceiptQuota(5,true,.6f)==3);
 assert(1+ReceiptQuota(21,true,.85f)==19); // Wind B has one protected site.
 assert(ReceiptQuota(10,true,.85f)==9); // Half a site rounds up.
 assert(ReceiptQuota(12,false,1)==0 && ReceiptQuota(12,true,0)==0);
 assert(ReceiptQuota(12,true,std::numeric_limits<double>::quiet_NaN())==0);
 for(int Sites=0;Sites<=150;++Sites)
 {
  int Last=0;
  for(int Percent:{0,40,60,80,85,100})
  {
   const auto Count=ReceiptQuota(Sites,true,Percent/100.f);
   assert(Count>=Last && Count<=Sites && Count==(Sites*Percent+50)/100);
   Last=Count;
  }
 }
 // A neighbouring zone's state is independent: closing A does not close B.
 assert(!Available(false,false,1,0,0,-1));
 assert(Available(false,true,1,0,0,-1));
 const auto NormalShell=ResourcePresentation(false,true,true,true);
 assert(!NormalShell.Hidden && NormalShell.Collision && NormalShell.Tick);
 const auto Inactive=ResourcePresentation(false,false,true,true);
 assert(Inactive.Hidden && !Inactive.Collision && !Inactive.Tick);
 const auto VisibleInactive=ResourcePresentation(false,false,false,true);
 assert(!VisibleInactive.Hidden && !VisibleInactive.Collision && !VisibleInactive.Tick);
 const auto SpentAfterReset=ResourcePresentation(true,true,true,true);
 assert(SpentAfterReset.Hidden && !SpentAfterReset.Collision && !SpentAfterReset.Tick);
 std::cout<<"PASS: sector boundaries, independent controls, reserves, caps and 906 receipt quotas\n";
}

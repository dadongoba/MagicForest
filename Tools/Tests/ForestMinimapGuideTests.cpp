#include "ForestMinimapGuide.h"
#include <cassert>
#include <cstdio>

int main()
{
 using namespace ForestMinimapGuide;
 for(double Side:{150.,180.,230.,260.})
 {
  const double R=Side*.5-12.,Size=std::clamp(Side*.042,8.,10.);
  for(double Offset:{0.,.5,.99,1.})
  {
   const FPoint Player{R*Offset,0.};
   for(int Degrees=0;Degrees<360;++Degrees)
   {
    const double A=Degrees*3.141592653589793/180.;
    const FPoint P{Player.X+5*R*std::cos(A),5*R*std::sin(A)};
    FTarget Target;
    assert(!Target.Present);
    assert(!Target.Consider(P,Player,R));
    assert(!Target.Consider({2*P.X,2*P.Y},Player,R));
    const auto Anchor=Target.Anchor(Player,R);
    assert(std::abs(Squared(Anchor)-R*R)<1.e-6);
    assert(std::abs((Anchor.X-Player.X)*P.Y-Anchor.Y*(P.X-Player.X))<1.e-6);
    assert((Anchor.X-Player.X)*(P.X-Player.X)+Anchor.Y*P.Y>=-1.e-6);
    // All three types along one bearing, with north and the player protected.
    FPoint Badges[3];
    for(int i=0;i<3;++i)
    {
     auto Free=[&](FPoint B){
      if(DistanceSquared(B,Player)<(Size+13)*(Size+13) ||
         DistanceSquared(B,{0.,-R+3})<(Size+10)*(Size+10))return false;
      for(int j=0;j<i;++j)if(DistanceSquared(B,Badges[j])<(2*Size+3)*(2*Size+3))return false;
      return true;
     };
     Badges[i]=Place(Anchor,Player,false,R,Size,Free);
     assert(Free(Badges[i]) && std::abs(Squared(Badges[i])-R*R)<1.e-6);
    }
    assert(Target.Consider({0,0},Player,R));
    assert(Target.Local && Squared(Target.Anchor(Player,R))==0);
    assert(!Target.Consider(P,Player,R) && Target.Local);
   }
  }
  FTarget First,AfterPicking,Empty;
  First.Consider({R*3,0},{},R);
  First.Consider({R,0},{},R);
  First.Consider({R/2,0},{},R);
  assert(First.Local && First.Site.X==R/2);
  AfterPicking.Consider({R*3,0},{},R);
  assert(!AfterPicking.Local && AfterPicking.Anchor({},R).X==R);
  assert(!Empty.Present);
  auto ClearCenter=[](FPoint P){return Squared(P)>=23*23;};
  assert(ClearCenter(Place({},{},true,R,Size,ClearCenter)));
  const auto West=Place({-3,0},{},true,R,Size,ClearCenter);
  assert(West.X<=-23. && std::abs(West.Y)<1.e-5);
 }
 std::puts("PASS: 5760 bearings, rim collisions, map bounds, local priority, retarget and empty");
}

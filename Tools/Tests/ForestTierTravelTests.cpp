#include "ForestItemTiers.h"
#include "ForestTravelTiming.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <set>
#include <utility>

int main()
{
 using namespace ForestItemTiers;
 std::set<std::pair<int,int>> Regions;
 for(int E=0;E<3;++E)for(int P=1;P<=10;++P)
 {
  const auto C=Resolve(E,P);
  assert(C.Left>=0 && C.Right<=Width && C.Left<C.Right);
  assert(C.Top>=0 && C.Bottom<=Height && C.Top<C.Bottom);
  assert(C.WidthRatio>0 && C.HeightRatio>0 && C.WidthRatio<=1.00001f && C.HeightRatio<=1.00001f);
  assert(std::abs(C.WidthRatio*(C.Bottom-C.Top)-C.HeightRatio*(C.Right-C.Left))<.001f);
  assert(Regions.emplace(C.Left,C.Top).second);
 }
 assert(Regions.size()==30);
 assert(Resolve(1,6).Left==234 && Resolve(1,6).Top==687);
 assert(Resolve(0,10).Right==Width && Resolve(2,10).Bottom==Height);
 for(int E:{-1,3})assert(Resolve(E,1).WidthRatio==0);
 for(int P:{-1,0,11,24})assert(Resolve(1,P).HeightRatio==0);
 FForestTravelTiming Trip;
 Trip.Start(0);
 assert(!Trip.CanTalk(.2,false) && Trip.CanTalk(.2,true)); // short trip
 assert(Trip.Accept(3) && !Trip.Expired(3));
 Trip.Publish(3,90,false);
 assert(!Trip.Accept(4) && !Trip.CanTalk(12.99,false) && Trip.CanTalk(13,false));
 assert(Trip.CanTalk(18,false)); // already read in transit
 Trip.Start(20);
 assert(!Trip.CanTalk(31,false) && Trip.Expired(32) && !Trip.Accept(32));
 Trip.Publish(32,80,true); // timeout, short local fallback
 assert(!Trip.CanTalk(35,false) && Trip.CanTalk(36,false));
 Trip.Start(40);Trip.Publish(40,850,true);
 assert(!Trip.CanTalk(54,false) && Trip.CanTalk(55,false));
 Trip.Start(65);Trip.Publish(66,208,true);
 assert(!Trip.CanTalk(73,false) && Trip.CanTalk(74,false));
 Trip={};assert(!Trip.Accept(0) && !Trip.Expired(200));
 std::cout<<"PASS 30 distinct tier cells, UV shape, fallbacks, short/long travel, timeout, skip and both reading clocks\n";
}

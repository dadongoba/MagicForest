#include <cassert>
#include <iostream>
#include "ForestBrewMotion.h"
int main()
{
 using namespace ForestBrewMotion;
 static_assert(Drop(true)>Drop(false));
 static_assert(MistFrame(-.01)==-1 && MistFrame(0)==0 && MistFrame(Steam)==-1);
 static_assert(Progress(-.1)==0 && Progress(.8)==1);
 for(int i=0;i<Frames;++i)assert(MistFrame(Steam*(i+.5)/Frames)==i);
 for(int n=3;n<=6;n++)
 {
  assert(ReplayIndex(-1,n)==-1 && ReplayIndex(n*Interval,n)==-1);
  for(int j=0;j<n;j++)
  {
   assert(ReplayIndex((j+.5)*Interval,n)==j);
   for(bool card:{false,true})
   {
    const double delay=Drop(card);
    assert(delay+Steam<Interval);
    assert(MistFrame(-delay)==-1 && MistFrame(Interval-delay)==-1);
    double last=0;
    for(int f=0;f<=200;++f)
    {
     const double next=Progress(f*.01-delay);
     assert(next>=last && next<=1);last=next;
    }
    assert(last==1);
   }
  }
 }
 std::cout<<"PASS: item, fortune, 24 frames, no idle mist, replay for 3-6 slots\n";
}

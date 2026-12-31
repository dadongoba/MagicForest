#include "ForestGesture.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>
#include <limits>

using namespace ForestGesture;

int main()
{
 auto rest=[](Pose p){return p.Bow==0 && p.Arm==0 && p.Elbow==0;};
 assert(Sample(.25,1,true,false,false,true).Bow==-8);
 assert(Sample(.65,1,true,false,false,true).Bow==2);
 assert(rest(Sample(1,1,true,false,false,true)));
 assert(Sample(.50,1,false,true,false,true).Bow<5.1);
 int frames=0;
 for(double strength:{.8,1.,1.1})
 for(int action=0;action<4;++action)
 {
  auto sample=[&](double t){return Sample(t,strength,action==0,action==1,action==2);};
  for(double t:{-1.,0.,.005,.995,1.,2.,std::numeric_limits<double>::quiet_NaN()})
   assert(rest(sample(t)));
  for(int fps:{24,30,60,120})
  {
   Pose prev{}; bool bowed=false, lifted=false, bent=false;
   for(int f=0;f<=std::ceil(fps*1.6);++f)
   {
    const auto p=sample(f/(fps*1.6));
    assert(p.Bow>=0 && p.Bow<=11*strength && p.Elbow>=0 && p.Elbow<=31*strength && p.Arm>=0 && p.Arm<=10*strength);
    if(action==0) assert(!p.Arm && !p.Elbow);
    if(action==2) assert(!p.Bow);
    if(action==3) assert(rest(p));
    auto check=[](double a,double b,bool& fell,int rate){
     if(b<a)fell=true;
     if(fell)assert(b<=a+1.e-6);
     assert(std::abs(a-b)*rate<78.);
    };
    check(prev.Bow,p.Bow,bowed,fps);
    check(prev.Arm,p.Arm,lifted,fps);
    check(prev.Elbow,p.Elbow,bent,fps);
    prev=p;++frames;
   }
   assert(rest(prev));
   assert(bowed==(action==0 || action==1));
   assert(lifted==(action==1 || action==2) && lifted==bent);
  }
  if(action==1)
  {
   assert(sample(.09).Bow>0 && !sample(.09).Arm);
   assert(sample(.15).Arm>0 && !sample(.15).Elbow);
   assert(sample(.5).Elbow==20*strength);
  }
  if(action==2)assert(sample(.075).Arm>0 && !sample(.075).Elbow);
 }
 std::printf("Gesture envelopes passed (%d samples, 24/30/60/120 fps)\n",frames);
}

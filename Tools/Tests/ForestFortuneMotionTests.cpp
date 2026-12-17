#include <cassert>
#include <cstdio>
#include <set>
#include <string>
#define TCHAR char
#define TEXT(x) x
#include "ForestFortuneMotion.h"
int main()
{
 using namespace ForestFortune;
 std::set<std::string> IdSet;
 std::set<long long> Paths;
 int Peak=0;
 for(int Card=0;Card<22;++Card)
 {
  assert(IdSet.insert(Ids[Card]).second);
  long long Signature=0;
  int Frames=0;
  for(int I=0;I<=180;++I)
  {
   int N=0;
   const float Time=I/60.f;
   Paint(Card,Time,[&](float X,float Y,float U,float V,Tone C,float A,float W)
   {
    assert(Time>.36f && Time<Duration);
    assert(C>=Amber && C<=Pearl && A>=0 && A<=1 && W>0 && W<120);
    for(float F:{X-71,Y-256,U-71,V-256})assert(std::isfinite(F)&&std::abs(F)<298);
    Signature+=static_cast<long long>((X+Y*3+U*5+V*7)*A*100);
    ++N;
   });
   if(N)++Frames;
   if(N>Peak)Peak=N;
  }
  assert(Frames>55 && Signature>0 && Paths.insert(Signature).second);
 }
 assert(Peak<200);
 std::printf("PASS 22 distinct print-space effects, 3982 samples, peak %d strokes, no motion beyond 2.4 s\n",Peak);
}

#include "ForestFieldLayout.h"
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>

int main()
{
 using namespace ForestFieldLayout;
 int Count=0;
 for(float W:{360,480,720,800,1024,1280,1440,1600,1920,2560,3440,3840})
 for(float H:{320,480,600,720,768,800,900,1080,1440,2160})
 {
  const FMetrics M=Measure(W,H);
  assert(std::abs(M.Width*M.Scale-W)<.01f && std::abs(M.Height*M.Scale-H)<.01f);
  assert(M.FieldWidth+56.f < M.Width*.55f);
  const float Left=M.Portrait>0?M.Portrait+42.f:M.Margin;
  assert(M.Width-Left-M.Margin >= 500);
  assert(M.Portrait<=.45f*M.Height);
  // 76+34 inset, one heading row, footer, dividers and a wrapped lesson control.
  assert(M.Response+110+60+55+38+115<M.Height);
  if(M.FullHistory)assert(M.History==M.Width);
  else
  {
   const float Margin=std::min(M.Margin,M.Width*.035f);
   assert(M.Width-M.History-2*Margin>480);
   assert(M.History>330);
  }
  ++Count;
 }
 const FMetrics Base=Measure(1600,900);
 assert(Base.History==590 && Base.Portrait>=390 && Base.Portrait<=400);
 const FMetrics HD=Measure(1920,1080);
 assert(std::abs(HD.Width-Base.Width)<.01f && std::abs(HD.Portrait-Base.Portrait)<.01f);
 assert(!Measure(720,900).FullHistory);
 assert(Measure(480,800).FullHistory);
 std::printf("%d field and conversation size checks passed\n",Count);
}

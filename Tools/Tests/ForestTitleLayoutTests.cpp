#include "ForestTitleLayout.h"
#include <cassert>
#include <cmath>
#include <cstdio>

int main()
{
 struct FPage {float Width, Height;};
 constexpr FPage Pages[]={{480,760},{440,410},{500,490},{500,358},{500,740},{530,720}};
 int Count=0;
 for(float W:{360,480,720,799,800,801,1024,1280,1366,1600,1920,2560,3440,3840})
 for(float H:{320,480,600,720,768,800,900,1080,1440,2160})
 for(const auto& Page:Pages)
 {
  const auto M=ForestTitleLayout::Measure(W,H,Page.Width,Page.Height);
  assert(M.Scale>0 && M.Width==Page.Width && M.Height<=Page.Height);
  const float Left=M.Left*M.Scale,Right=(M.Left+M.Width)*M.Scale;
  assert(Left>38*M.Scale && Right<=W-Left+.01f);
  assert((M.Height+48)*M.Scale<=H+.01f);
  assert(M.ShadeEdge>=M.Left+M.Width && M.ShadeEnd>M.ShadeEdge);
  // Keep the navigation and title outside the scroll viewport. Check
  // language rows plus a two-line save error on the shortest screen.
  assert(M.Height-128-64>=160);
  if(Page.Width==440)assert(M.Height-128-64>=152+14+50);
  if(Page.Width==530)assert(M.Height-128-64-80-60>=180);
  if(Page.Width==480)assert(M.Height>=6*56+150+42);
  if(W==800)
  {
   auto Smaller=ForestTitleLayout::Measure(799,H,Page.Width,Page.Height);
   assert(std::abs(Smaller.Width*Smaller.Scale-M.Width*M.Scale)<2.f);
  }
  ++Count;
 }
 std::printf("PASS: %d title, gallery, language and AI page layout combinations\n",Count);
}

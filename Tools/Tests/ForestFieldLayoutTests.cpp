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
  // A tiny previous answer cannot affect a new line's wrap width. Check both
  // side-by-side and single-pane history, with and without portrait art.
  assert(HistoryWrap(M)>=238.f && HistoryWrap(M)+2*HistoryInset(M)+36.f<=M.History+.01f);
  for(bool History:{false,true})for(bool Art:{false,true})
  {
   const float Available=M.Width-(History && !M.FullHistory?M.History:0.f)-
    TalkMargin(M,History)-TalkLeft(M,History,Art);
   assert(TalkWrap(M,History,Art)>=456.f);
   assert(TalkWrap(M,History,Art,true)>=256.f);
   assert(TalkWrap(M,History,Art)+24.f<=Available+.01f);
   assert(TalkWrap(M,History,Art,true)+224.f<=Available+.01f);
   if(History)assert(TalkWrap(M,true,true)==TalkWrap(M,true,false));
  }
  // Test a typed reply, one taught line, three topics, and the completed
  // menu with all three topic buttons plus the switch to free conversation.
  for(bool Topics:{false,true})for(bool Reply:{false,true})
  {
   const float Prose=DialogueProse(M,Topics,Reply);
   const float Controls=(Topics?3*(48+6)+32:0) + (Reply?(Topics?60:120):(Topics?0:54));
   const float Fixed=(M.Height<745?46+18:76+34)+54+16+60;
   assert(Prose>=90 && Prose<=M.Response);
   assert(!MoreText(0,0) && ReadOn(0,0,Prose)==0);
   for(float Content:{80.f,320.f,1200.f,4000.f})
   {
    const float End=std::max(0.f,Content-Prose);
    float Offset=0;
    for(int i=0;i<100 && MoreText(Offset,End);++i)
    {
     const float Next=ReadOn(Offset,End,Prose);
     assert(Next>Offset && Next<Offset+Prose && Next<=End);
     Offset=Next;
    }
    assert(!MoreText(Offset,End) && Offset+Prose>=Content-1.f);
   }
   assert(Fixed+Prose+Controls<=M.Height);
  }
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
 std::printf("%d field sizes, %d pinned conversation layouts passed\n",Count,Count*4);
}

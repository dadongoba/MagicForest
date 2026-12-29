#include "ForestOpeningPolicy.h"
#include <cassert>
#include <iostream>
namespace
{
 void TestRepeatedFrames()
 {
  using namespace ForestOpening;
  FPresentation P;
  FState S;S.Awake=S.Inside=true;
  P.Update(S,false);
  assert(P.Note==ENote::Draw && P.Keys==EShortcuts::Draw);
  for(int Frame=0;Frame<1200;++Frame)
  {
   P.Update(S,Frame%2==0);
   assert(P.Note==ENote::Touch && P.Keys==EShortcuts::Draw);
  }
  P.Dismiss(); // Inventory, journal, map or menu.
  for(int Frame=0;Frame<300;++Frame)
  {
   P.Update(S,Frame%2==0);
   assert(P.Note==ENote::None && P.Keys==EShortcuts::Draw);
  }
  for(int Draw=1;Draw<=3;++Draw)
  {
   S.DrawNote=true;S.DrawCount=Draw;S.RevealOpen=true;
   P.Update(S,true);
   assert(P.Note==ENote::None && P.Keys==EShortcuts::None);
   S.RevealOpen=false;
   S.GuideOpen=true; // J goes directly to the book, including on card three.
   P.Update(S,false);
   assert(P.Note==ENote::None && P.Keys==EShortcuts::None);
   S.GuideOpen=false;S.GuideViewed=true;S.RemainingNote=Draw>1;
   const auto Expected=Draw==3?ENote::Leave:Draw==2?ENote::MoreDraws:ENote::Remaining;
   for(int Frame=0;Frame<1200;++Frame)
   {
    P.Update(S,Frame%2==0);
    assert(P.Note==Expected);
    assert(P.Keys==(Draw==3?EShortcuts::Leave:EShortcuts::Draw));
   }
   // Opening the same menu again must not replay the text.
   S.GuideOpen=true;P.Update(S,false);
   S.GuideOpen=false;P.Update(S,true);
   assert(P.Note==ENote::None);
   assert(P.Keys==(Draw==3?EShortcuts::Leave:EShortcuts::Draw));
  }
  S.DrawCount=1;P.Update(S,true);
  assert(P.Note==ENote::None && P.Keys!=EShortcuts::Draw && P.Keys!=EShortcuts::DrawAndRead);
  S.DrawCount=3;S.Inside=false;S.LeaveNote=true;P.Update(S,false);
  S.Inside=true;P.Update(S,true);
  assert(P.Note==ENote::None && P.Keys==EShortcuts::None);

  // Skipping the book must still permit departure. The post-draw shortcuts
  // never promise an extra draw while the exit text is up.
  for(int Goal:{0,1,2,3,5})
  {
   FPresentation Q;
   FState R;R.Awake=R.Inside=true;R.DrawGoal=Goal;
   const int Limit=Goal?Goal:3;
   for(int Draw=0;Draw<=Limit;++Draw)
   {
    R.DrawCount=Draw;R.DrawNote=Draw>0;
    Q.Update(R,true);
    if(Draw==Limit)assert(Q.Note==ENote::Leave && Q.Keys==EShortcuts::Leave);
    else if(Draw>0)assert(Q.Note==ENote::MoreDraws && Q.Keys==EShortcuts::DrawAndRead);
    else assert(Q.Note==ENote::Touch && Q.Keys==EShortcuts::Draw);
   }
   R.FirstDay=false;Q.Update(R,true);
   assert(Q.Note==ENote::None && Q.Keys==EShortcuts::None);
  }
  FCabinPresence Cabin;Cabin.Reset(1);
  for(int Frame=0;Frame<500;++Frame)
  {
   assert(Cabin.Observe(0)==1);
   assert(Cabin.Observe(Frame%2?-1:1)==1);
  }
  assert(Cabin.Observe(0)==1);
  assert(Cabin.Observe(0)==0);
  assert(Cabin.Observe(1)==0);
  assert(Cabin.Observe(1)==1);
  std::cout<<"PASS: 5100 repeated frames, one-shot notes, mutually exclusive shortcuts, 500 doorway disturbances\n";
 }
}
int main()
{
 using namespace ForestOpening;
 TestRepeatedFrames();
 FState S;S.Awake=true;S.Inside=true;
 assert(Next(S)==ENote::Draw);S.DrawNote=true;assert(Next(S)==ENote::None);
 S.DrawCount=1;assert(Next(S)==ENote::None); // first-card explanation lives in reveal, no duplicate popup
 S.GuideOpen=true;S.GuideViewed=true;assert(Next(S)==ENote::None);
 S.GuideOpen=false;assert(Next(S)==ENote::Remaining); // first actual guide close, two draws left
 S.RemainingNote=true;assert(Next(S)==ENote::None);
 S.DrawCount=2;assert(Next(S)==ENote::None); // no repeated reminder or premature exit
 S.DrawCount=3;S.RevealOpen=true;assert(Next(S)==ENote::None);
 S.RevealOpen=false;assert(Next(S)==ENote::Leave);S.LeaveNote=true;assert(Next(S)==ENote::None);
 S={};S.Awake=true;S.Inside=true;S.DrawCount=3;assert(Next(S)==ENote::Leave); // no forced reading
 S.DrawGoal=2;S.DrawCount=2;assert(Next(S)==ENote::Leave); // follows configured quota
 S.DrawGoal=0;assert(Next(S)!=ENote::Leave);S.DrawCount=3;assert(Next(S)==ENote::Leave);
 int Cases=0;
 for(int Bits=0;Bits<512;++Bits)for(int Draws=0;Draws<=4;++Draws)
 {
  FState R;R.FirstDay=Bits&1;R.Awake=Bits&2;R.Inside=Bits&4;R.RevealOpen=Bits&8;R.GuideOpen=Bits&16;R.GuideViewed=Bits&32;R.DrawNote=Bits&64;R.RemainingNote=Bits&128;R.LeaveNote=Bits&256;R.DrawCount=Draws;
  const auto Step=Next(R);++Cases;
  assert(ShouldCloseCabinDoor(R)==(R.FirstDay&&(Draws<3||R.RevealOpen)));
  if(!R.FirstDay||!R.Awake||!R.Inside||R.RevealOpen||R.GuideOpen)assert(Step==ENote::None);
  if(Step==ENote::Draw)assert(Draws==0&&!R.DrawNote);
  if(Step==ENote::Remaining)assert(Draws>0&&Draws<3&&R.GuideViewed&&!R.RemainingNote);
  if(Step==ENote::Leave)assert(Draws>=3&&!R.LeaveNote);
 }
 assert(!MessengerCanApproach(-1,false));assert(!MessengerCanApproach(1,false));assert(!MessengerCanApproach(0,true));assert(MessengerCanApproach(0,false));
 std::cout<<"PASS: first-guide-close reminder, third-draw-only exit, no duplicate lesson, resume/configured quota, "<<Cases<<" combinations, outdoor messenger\n";
}

#include "ForestOpeningPolicy.h"
#include <cassert>
#include <iostream>
int main()
{
 using namespace ForestOpening;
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

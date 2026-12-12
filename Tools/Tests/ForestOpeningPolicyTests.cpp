#include "ForestOpeningPolicy.h"
#include <cassert>
#include <iostream>
int main()
{
 using namespace ForestOpening;
 FState S;S.Awake=true;S.Inside=true;
 assert(Next(S)==ENote::Draw);S.DrawNote=true;assert(Next(S)==ENote::None); // dismiss is not a draw
 S.Drawn=true;S.RevealOpen=true;assert(Next(S)==ENote::None);S.RevealOpen=false;assert(Next(S)==ENote::Guide);
 S.GuideNote=true;assert(Next(S)==ENote::None); // dismiss is not actually viewing a card
 S.GuideViewed=true;S.GuideOpen=true;assert(Next(S)==ENote::None);S.GuideOpen=false;assert(Next(S)==ENote::Leave);
 S.LeaveNote=true;assert(Next(S)==ENote::None);
 S={};S.Awake=true;S.Inside=true;S.Drawn=true;assert(Next(S)==ENote::Guide); // resumed draw skips obsolete instruction
 for(int Bits=0;Bits<1024;++Bits)
 {
  FState R;R.FirstDay=Bits&1;R.Awake=Bits&2;R.Inside=Bits&4;R.Drawn=Bits&8;R.RevealOpen=Bits&16;R.GuideOpen=Bits&32;R.GuideViewed=Bits&64;R.DrawNote=Bits&128;R.GuideNote=Bits&256;R.LeaveNote=Bits&512;
  const auto Step=Next(R);
  if(!R.FirstDay||!R.Awake||!R.Inside||R.RevealOpen||R.GuideOpen)assert(Step==ENote::None);
  if(Step==ENote::Draw)assert(!R.Drawn&&!R.DrawNote);
  if(Step==ENote::Guide)assert(R.Drawn&&!R.GuideViewed&&!R.GuideNote);
  if(Step==ENote::Leave)assert(R.Drawn&&R.GuideViewed&&!R.LeaveNote);
 }
 assert(!MessengerCanApproach(-1,false));assert(!MessengerCanApproach(1,false));assert(!MessengerCanApproach(0,true));assert(MessengerCanApproach(0,false));
 std::cout<<"PASS: opening progression, no instruction-as-completion, resume, 1024 state combinations, outdoor-only messenger\n";
}

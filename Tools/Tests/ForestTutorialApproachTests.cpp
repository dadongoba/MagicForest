#include "ForestTutorialApproach.h"
#include <cassert>
#include <cstdio>

int main()
{
 using namespace ForestTutorialApproach;
 ForestOpening::FCabinPresence Presence;
 auto Intent=[&](int Sample){return Choose(true,Presence.Observe(Sample),false);};
 assert(Intent(-1)==EIntent::Idle);
 Presence.Reset(1);
 for(int I=0;I<500;++I)assert(Intent(1)==EIntent::WaitOutside);
 assert(Intent(0)==EIntent::WaitOutside); // not enough evidence yet
 assert(Intent(-1)==EIntent::WaitOutside);
 assert(Intent(0)==EIntent::WaitOutside);
 assert(Intent(0)==EIntent::Meet); // same confirmed exit, no time or door dependency
 assert(Intent(1)==EIntent::Meet);
 assert(Intent(1)==EIntent::WaitOutside);
 for(int Sample=-1;Sample<=1;++Sample)
 {
  assert(Choose(false,Sample,false)==EIntent::Idle); // already delivered or later days
  assert(Choose(true,Sample,true)==EIntent::Idle);
 }
 assert(SafeLanding(180.,135.,0.));
 assert(SafeLanding(180.,-135.,-45.));
 assert(!SafeLanding(-180.,135.,0.)); // wrong side of the door
 assert(!SafeLanding(180.,0.,0.)); // blocks the lane
 assert(!SafeLanding(180.,135.,210.)); // wrong floor
 assert(!SafeLanding(180.,-135.,-210.));
 assert(!SafeLanding(550.,135.,0.));
 std::puts("PASS: day-one door wait, confirmed exit, re-entry, suppression, projected landing limits");
}

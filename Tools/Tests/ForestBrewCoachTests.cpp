#include <cassert>
#include <iostream>
#include "ForestBrewCoach.h"

int main()
{
 using namespace ForestBrewCoach;
 Progress P;
 P.Observe(0,0,false,false);
 assert(P.At==Step::Choose);
 P.Observe(4,0,false,false);
 assert(P.At==Step::Intro);
 P.Begin();
 P.Observe(4,0,false,false);
 assert(P.At==Step::Clues);
 P.ReadGuide();
 P.Observe(4,0,false,false);
 assert(P.At==Step::Bag);
 P.Observe(4,1,false,false);
 assert(P.At==Step::Strength);
 P.Advance(true);
 P.Observe(4,1,false,false);
 assert(P.At==Step::Fortune);
 P.Observe(4,2,true,false);
 assert(P.At==Step::Order);
 P.Advance(true);
 assert(P.At==Step::Seal);
 P.Observe(4,0,false,false);
 assert(P.At==Step::Bag);
 P.Observe(4,1,false,false);
 P.Advance(false);
 assert(P.At==Step::Order);
 P.Observe(4,1,false,true);
 assert(P.At==Step::Seal);
 P.Observe(0,0,false,false);
 P.Observe(7,0,false,false);
 assert(P.At==Step::Clues);
 P.Skip();
 P.Observe(7,1,false,false);
 assert(P.At==Step::Done);
 P.Replay();
 P.Observe(7,1,true,false);
 assert(P.At==Step::Order);
 P.Skip();
 P.Replay();
 P.Observe(1,0,false,false);
 assert(P.At==Step::Intro);
 std::cout<<"Brew coach transitions OK\n";
}

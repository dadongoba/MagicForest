#include "ForestMessengerLesson.h"
#include "ForestCommissionAcceptance.h"
#include "ForestDayClock.h"
#include <cassert>
#include <iostream>

int main()
{
 using namespace ForestMessenger;
 assert(Next(EStep::Greeting)==EStep::Cabin);
 assert(Next(EStep::Cabin)==EStep::Offer);
 assert(Next(EStep::Offer)==EStep::Idle);
 assert(Next(EStep::Idle)==EStep::Idle);
 // Opening: greeting / question / cabin / question / offer. The two clicks
 // both precede the offer and neither can count as a player's acceptance.
 for(int Click:{1,3})
  assert(!ForestCommissionAcceptance::EvidenceIsValid(true,4,Click,5,true,true,true,true));
 assert(ForestCommissionAcceptance::EvidenceIsValid(true,4,5,6,true,true,true,true));
 int Started=0;
 for(int Day=1;Day<=3;++Day)
  for(int Mask=0;Mask<8;++Mask)
  {
   bool Messenger=Mask&1,AlreadyKnown=Mask&2,Saved=Mask&4;
   bool Actual=StartsGuide(Day,Messenger,!AlreadyKnown && Saved);
   assert(Actual==(Day==1 && Mask==5));
   Started+=Actual;
  }
 assert(Started==1);
 assert(Next(EStep::Gather)==EStep::Neighbours);
 assert(Next(EStep::Neighbours)==EStep::Brew);
 assert(Next(EStep::Brew)==EStep::Idle);
 assert(StillNeeded(false,false)==EVisit::Both);
 assert(StillNeeded(true,false)==EVisit::Writer);
 assert(StillNeeded(false,true)==EVisit::Smith);
 assert(StillNeeded(true,true)==EVisit::Done);
 ForestDay::FClock Clock;
 Clock.Update(1,1,0);Clock.Update(1,0,10);
 Clock.Update(1,1,10+ForestDay::Dusk);
 assert(Clock.Phase()==ForestDay::EPhase::Dusk && !Clock.IsBrewingTime(1));
 Clock.Update(1,1,10+ForestDay::Moonlight);
 assert(Clock.IsBrewingTime(1));
 std::cout<<"PASS: scripted questions, 24 acceptance cases, 4 neighbour routes, dusk return and indoor moonrise\n";
}

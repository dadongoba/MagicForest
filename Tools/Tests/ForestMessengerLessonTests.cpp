#include "ForestMessengerLesson.h"
#include "ForestCommissionAcceptance.h"
#include "ForestDayClock.h"
#include <cassert>
#include <algorithm>
#include <iostream>

int main()
{
 using namespace ForestMessenger;
 int Order[]={0,1,2};
 int Routes=0;
 do
 {
  FTopics Topics;
  EStep Step=EStep::Greeting;
  assert(!Topics.Advance(Step,0));
  assert(Topics.Advance(Step) && Step==EStep::Topics);
  assert(!Topics.Advance(Step) && !Topics.Advance(Step,TopicCount));
  auto Read=[&](int Topic)
  {
   const int Before=Topics.ReadMask;
   assert(Topics.Advance(Step,Topic));
   int Exchanges=0;
   while(Step!=EStep::Topics)
   {
    assert(TopicOf(Step)==Topic && Topics.ReadMask==Before);
    assert(!Topics.Advance(Step,1));
    assert(Topics.Advance(Step));
    ++Exchanges;
   }
   assert(Exchanges==(Topic==1?6:Topic+2));
   assert(Topics.HasRead(Topic));
  };
  for(int I=0;I<TopicCount;++I)
  {
   assert(!Topics.Complete() && !Topics.Advance(Step));
   Read(Order[I]);
   const int Mask=Topics.ReadMask;
   Read(Order[I]);
   assert(Topics.ReadMask==Mask);
  }
  assert(Topics.Complete());
  Read(Order[0]);
  assert(Topics.Advance(Step) && Step==EStep::FreeTalk);
  assert(!Topics.Advance(Step) && !Topics.Advance(Step,0));
  ++Routes;
 }while(std::next_permutation(Order,Order+TopicCount));
 assert(Routes==6);
 // Only a fresh human turn can follow the offer and invitation as agreement.
 assert(!ForestCommissionAcceptance::EvidenceIsValid(true,0,1,2,true,false,true,true));
 assert(ForestCommissionAcceptance::EvidenceIsValid(true,0,2,3,true,true,true,true));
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
 std::cout<<"PASS: 6 reading orders, repeated topics, free chat gate, 24 acceptance cases, 4 neighbour routes, dusk return and indoor moonrise\n";
}

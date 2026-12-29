#include "ForestDeliveryProgress.h"
#include <cassert>
#include <cstdio>
int main()
{
 using namespace ForestDelivery;
 int Cases=0;
 // Each client may be absent, not yet asked, accepted or sealed.
 for(int Day=1;Day<=3;++Day) for(int Bits=0;Bits<64;++Bits) for(int Last=0;Last<3;++Last)
 {
  if(((Bits>>(Last*2))&3)!=3)continue;
  Progress P;
  int Absent=0,Sealed=0,Waiting=0,Active=0,Latest=0;
  for(int Client=0;Client<3;++Client)
  {
   const int Condition=(Bits>>(Client*2))&3;
   if(!Condition){++Absent;continue;}
   const auto Row=P.Add(Day+Client*3,Day+Last*3,Condition>=2,Condition==3);
   if(Condition==1){++Waiting;assert(Row==State::Ask);}
   if(Condition==2){++Active;assert(Row==State::Ready);}
   if(Condition==3){++Sealed;assert(Row==(Client==Last?State::Latest:State::Sealed));}
   if(Row==State::Latest)++Latest;
  }
  assert(P.Total==3-Absent && P.Delivered==Sealed && Latest==1);
  assert(P.Left()==Waiting+Active && P.Ready==Active && P.Missing()==Waiting);
  int Filled=0,Fresh=0;
  for(int I=0;I<P.Total;++I){Filled+=P.Filled(I);Fresh+=P.Fresh(I);}
  assert(Filled==Sealed && Fresh==1 && !P.Filled(-1) && !P.Fresh(P.Total));
  ++Cases;
 }
 std::printf("PASS %d delivery states across three nights\n",Cases);
}

#include "ForestWhisperPolicy.h"
#include <cassert>
#include <iostream>
#include <initializer_list>
using namespace ForestWhisper;
int main()
{
 for(int n:{12,15,18})
 {
  assert(CanKeep(n-1,n) && !CanKeep(n,n) && !CanKeep(n+1,n));
  assert(CanKeep(n-1,n)); // One item spent after reaching capacity.
 }
 int pairs=0;
 for(int p=1;p<=10;p++)
 {
  for(int used=0;used<2;used++)
  {
   for(auto k:{Kind::Abstract,Kind::Direct,Kind::Chat,Kind::Invalid,Kind::Mixed})
    for(int n=0;n<=10;n++)assert(!Resolve(used,p,k,n,6).Spends);
   assert(!Resolve(used,p,Kind::Ability,0,0).Spends);
   assert(!Resolve(used,p,Kind::Ability,11,0).Spends);
   assert(!Resolve(used,p,Kind::Compare,0,0).Spends);
   assert(!Resolve(used,p,Kind::Compare,2,5).Spends);
   assert(Resolve(used,p,Kind::Nature,0,0).Spends);
   for(int n=1;n<=10;n++)
   {
    const auto cmp=Resolve(used,p,Kind::Compare,0,n);
    const auto job=Resolve(used,p,Kind::Ability,n,0);
    assert(cmp.Spends && job.Spends);
    assert(cmp.What==(p==n?Answer::Equal:p<n?Answer::Weaker:Answer::Stronger));
    assert(job.What==(p==n?Answer::Fit:p<n?Answer::Gentle:Answer::Excess));
    ++pairs;
   }
  }
  for(auto kind:{Kind::Ability,Kind::Compare,Kind::Nature,Kind::Chat})
  {
   const auto r=Resolve(2,p,kind,1,3);
   assert(r.What==Answer::Silent && !r.Spends);
  }
 }
 assert(!Resolve(0,11,Kind::Nature,0,0).Spends);
 assert(!Resolve(0,0,Kind::Nature,0,0).Spends);
 std::cout<<"PASS "<<pairs<<" pairs of comparison and ability checks, invalid rolls, free refusals, two clues, capacity boundaries\n";
}

#include "ForestWhisperPolicy.h"
#include <cassert>
#include <string_view>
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
 // Reopen using the resource ledger's answer count, including after a refusal.
 static_assert(Limit==2);
 const Kind turns[]={Kind::Chat,Kind::Direct,Kind::Mixed,Kind::Abstract,Kind::Nature,Kind::Ability,Kind::Compare};
 for(auto first:turns)for(auto second:turns)
 {
  int saved=0;
  for(auto k:{first,second})
  {
   auto answer=Resolve(saved,5,k,k==Kind::Ability?5:0,0);
   assert(answer.Spends);
   ++saved;
   assert(!Resolve(saved,5,Kind::Invalid,0,0).Spends);
  }
  for(auto third:turns)assert(Resolve(saved,5,third,0,0).What==Answer::Silent);
  assert(Resolve(0,5,Kind::Chat,0,0).What==Answer::Talk);
 }
 int pairs=0;
 for(int p=1;p<=10;p++)
 {
  for(int used=0;used<2;used++)
  {
   for(auto k:{Kind::Abstract,Kind::Direct,Kind::Chat,Kind::Mixed})
    assert(Resolve(used,p,k,0,6).Spends);
   assert(!Resolve(used,p,Kind::Invalid,0,0).Spends);
   assert(!Resolve(used,p,Kind::Ability,0,0).Spends);
   assert(!Resolve(used,p,Kind::Ability,11,0).Spends);
   assert(Resolve(used,p,Kind::Compare,0,0).Spends);
   assert(Resolve(used,p,Kind::Compare,2,5).Spends);
   assert(Resolve(used,p,Kind::Nature,0,0).Spends);
   for(int n=1;n<=10;n++)
   {
    const auto cmp=Resolve(used,p,Kind::Compare,0,n);
    const auto job=Resolve(used,p,Kind::Ability,n,0);
    assert(cmp.Spends && job.Spends);
    assert(cmp.What==(p==n?Answer::Equal:p<n?Answer::Weaker:Answer::Stronger));
    assert(job.What==(p==n?Answer::Fit:p<n?Answer::Gentle:Answer::Excess));
    assert(std::string_view(Outcome(cmp.What))==(p==n?"equal":p<n?"self_weaker":"self_stronger"));
    assert(std::string_view(Outcome(job.What))==(p==n?"fits":p<n?"insufficient":"excessive"));
    ++pairs;
   }
  }
  for(auto kind:{Kind::Ability,Kind::Compare,Kind::Nature,Kind::Chat,Kind::Direct,Kind::Abstract,Kind::Mixed})
  {
   const auto r=Resolve(2,p,kind,1,3);
   assert(r.What==Answer::Silent && !r.Spends);
  }
 }
 assert(!Resolve(0,11,Kind::Nature,0,0).Spends);
 assert(!Resolve(0,0,Kind::Nature,0,0).Spends);
 std::cout<<"PASS "<<pairs<<" pairs of comparison and ability checks, invalid rolls, 49 two-turn sequences including greetings and refusals, capacity boundaries\n";
}

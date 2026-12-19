#include <cassert>
#include <string>
#include <iostream>
using TCHAR=char;
#define TEXT(x) x
#include "ForestFirstBrew.h"
int main()
{
 using namespace ForestFirstBrew;
 State s;
 assert(Select(s)==Hint::Choose);
 s.HasRequest=true;assert(Select(s)==Hint::Gather);
 s.HasItem=true;assert(Select(s)==Hint::Compare);
 s.Count=1;s.Slots=3;s.Selected=true;s.StarWithoutWind=true;
 assert(Select(s)==Hint::NoWind);
 s.StarWithoutWind=false;s.Next=true;assert(Select(s)==Hint::Next);
 s.Next=false;s.Seal=true;assert(Select(s)==Hint::Seal);
 s.Seal=false;s.Side=true;assert(Select(s)==Hint::Side);
 s.Merged=true;assert(Select(s)==Hint::Merge);
 s.Side=s.Merged=false;assert(Select(s)==Hint::Unchanged);
 s.Changed=true;s.Item=true;s.Total=3;assert(Select(s)==Hint::First);
 s.Count=2;s.Total=6;assert(Select(s)==Hint::Combined);
 s.Item=false;assert(Select(s)==Hint::Fortune);
 s.Ignored=true;assert(Select(s)==Hint::Ignored);
 s.Ignored=false;s.Item=true;
 for(int slots=3;slots<=6;++slots){
  s.Slots=slots;s.Count=slots;s.Total=24;assert(Select(s)==Hint::Full);
  s.Selected=false;assert(Select(s)==Hint::Inspect);
  s.Selected=true;s.Confirming=true;assert(Select(s)==Hint::Confirm);
  s.Total=0;assert(Select(s)==Hint::Empty);
  s.Total=25;assert(Select(s)==Hint::Overflow);
  s.Confirming=false;assert(Select(s)==Hint::Overflow);
 }
 for(int n=0;n<=int(Hint::Inspect);++n){
  const std::string Z=Copy(Hint(n),false),E=Copy(Hint(n),true);
  assert(!Z.empty()&&!E.empty()&&E!=Z);
  std::string prose=E;
  if(const auto arrow=prose.find("←");arrow!=std::string::npos)prose.erase(arrow,std::string("←").size());
  for(unsigned char c:prose)assert(c<128);
 }
 std::cout<<"PASS 18 first-night hints in both languages, 3-6 slots, 24/25, ordering, empty and seal warnings\n";
}

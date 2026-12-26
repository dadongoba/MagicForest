#include <cassert>
#include <iostream>
#include <string>
#define TEXT(x) x
using TCHAR=char;
#include "ForestDawnProse.h"
int main()
{
 using namespace ForestDawnProse;
 for(bool en:{false,true})for(int n=0;n<=800;++n)
 {
  bool in=en?(n>=120&&n<=220):(n>=200&&n<=300);
  assert(InRange(en,n)==in);
  assert(CanPolish(en,n,false,false,19.9)==!in);
  assert(CanPolish(en,n,false,true,9.9)==!in);
  assert(!CanPolish(en,n,false,true,10));
  assert(!CanPolish(en,n,false,false,20));
  assert(!CanPolish(en,n,true,false,1));
  assert(!CanPolish(en,n,true,true,1));
  assert(std::string(Instruction(en,n)).find("%d")!=std::string::npos);
 }
 std::cout<<"PASS bilingual dawn lengths, single retry and notice time reserve\n";
}

#include <cassert>
#include <cstring>
#include <iostream>
using TCHAR=char;
#define TEXT(s) s
#include "ForestBrewNotes.h"
int main(){
 using namespace ForestBrewNotes;
 int targets[][3]={{6,0,0},{8,3,0},{8,6,7},{0,5,0},{0,7,2},{5,7,6},{3,2,0},{3,1,3},{7,4,6}};
 int count=0;
 for(int id=1;id<=9;++id){
  auto* target=targets[id-1];
  for(bool en:{true,false})for(int index=0;index<8;++index){
   const char* text=Get(id,index,en);
   assert(std::strlen(text)>5 && !std::strstr(text,"NPC") && !std::strstr(text,"角色"));
   if(en)for(auto* p=text;*p;++p)assert((unsigned char)*p<0xe3);
   ++count;
  }
  assert(Select(0,false,target,target)==0);
  assert(Select(4,true,target,target)==1);
  for(int j=0;j<3;++j)for(int sign:{-1,1}){
   int actual[]={target[0],target[1],target[2]};actual[j]+=sign;
   assert(Select(1,false,target,actual)==0);
   for(int grade:{2,3,4})assert(Select(grade,false,target,actual)==2+2*j+(sign>0));
  }
 }
 std::cout<<"PASS "<<count<<" bilingual lines and routing for all nine commissions\n";
}

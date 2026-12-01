#include "ForestReadingPages.h"
#include <cassert>
#include <iostream>
int main(){
 auto Width=[](char16_t C){return C==u'\n'?0.f:C<128?12.f:24.f;};
 auto Check=[&](const std::u16string& Text,float W,int L){auto Pages=ForestReadingPages::Split(Text,W,L,Width);std::u16string Joined;for(const auto& P:Pages){assert(!P.empty()||Text.empty());Joined+=P;}assert(Joined==Text);return Pages.size();};
 std::u16string Long;for(int I=0;I<70;++I)Long+=u"炉火亮着，她停下来听完来人的话。\n\n";
 const auto Wide=Check(Long,820,9),Narrow=Check(Long,440,5);assert(Narrow>Wide);assert(Wide>1);
 assert(Check(u"一段短文。",820,9)==1);assert(Check(u"",820,9)==1);
 Check(std::u16string(1000,u'甲'),240,4);Check(u"\n\n段落。\n\n下一段。\n",48,2);Check(u"abcdefghi",1,1);
 std::cout<<"pagination: exact text preserved, narrow layouts have more pages, long unbroken text terminates, short/empty/newline cases pass. wide="<<Wide<<" narrow="<<Narrow<<"\n";
}

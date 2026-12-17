#include "ForestDawnPages.h"
#include "ForestDayClock.h"
#include "ForestOpeningPolicy.h"
#include <cassert>
#include <iostream>
#include <string>

int main()
{
 using namespace ForestDawnPages;
 using namespace ForestOpening;
 for(int day=1;day<=3;++day)for(int id=1;id<=9;++id)
  assert(IllustrationRow(id,day)==((id-1)%3+1==day?(id-1)/3:-1));
 assert(IllustrationRow(1,4)==-1 && IllustrationRow(0,1)==-1 && IllustrationRow(10,1)==-1);
 std::u16string text;
 for(int i=0;i<250;++i)text+=u"风停了。河对岸有人在等信。\r\nFawnia opened the bag. A letter fell out! e\u0301 🌱\n";
 for(auto story:{text,std::u16string(255,u'a')+u"🌱word",std::u16string(16000,u'x'),std::u16string(),std::u16string(u"一页。")})
 for(int width:{8,29,63,110,196,256,420,512})
 {
  auto cuts=Breaks(story,(int)story.size(),[&](int start,int end){return end-start<=width;});
  std::u16string joined;
  int start=0;
  for(int end:cuts)
  {
   assert(start<end && end-start<=width && end<=(int)story.size());
   assert(end==(int)story.size() || Safe(story[end-1],story[end]));
   joined+=story.substr(start,end-start);
   start=end;
  }
  assert(joined==story);
 }
 ForestDay::FClock clock;
 for(int day=1;day<=3;++day)
 {
  clock.Update(day,1,0);
  clock.Update(day,1,9999);
  assert(!clock.IsBrewingTime(day));
  clock.Update(day,0,10000);
  for(double seconds:{0.,1079.,1080.,1499.99,1500.,1801.})
  {
   clock.Update(day,1,10000+seconds);
   for(bool accepted:{false,true})for(int draws=0;draws<=3;++draws)
   {
    assert(CanUsePot(clock.IsBrewingTime(day),accepted)==(seconds>=1500 && accepted));
    assert(!CanUsePot(clock.IsBrewingTime(day+1),accepted));
    assert(CanDraw(draws,3)==(draws<3));
    assert(CanDraw(draws,0));
   }
  }
 }
 std::cout<<"PASS: nine illustrations, UTF-16 paging, three mornings, commission and night gates\n";
}

#pragma once

// Session only. Inputs are visible board facts, never hidden recipe values.
namespace ForestBrewCoach
{
 enum class Step { Choose, Intro, Clues, Bag, Strength, Fortune, Order, Seal, Done };
 struct Progress
 {
  Step At=Step::Choose;
  int Request=0,Count=0;
  bool Seen=false,Skipped=false;

  void Observe(int Id,int Items,bool HasFortune,bool Confirming)
  {
   if(Skipped)return;
   if(!Id){Request=Count=0;At=Step::Choose;return;}
   if(Id!=Request)
   {
    Request=Id;
    At=Seen?Step::Clues:Step::Intro;
    Count=0;
   }
   if(Confirming)At=Step::Seal;
   else if(Items==0 && Count>0)At=Step::Bag;
   else if(Items>Count)At=Items==1&&!HasFortune?Step::Strength:Step::Order;
   Count=Items;
  }
  void Begin(){Seen=true;At=Step::Clues;}
  void ReadGuide(){if(At==Step::Clues)At=Step::Bag;}
  void Skip(){Skipped=Seen=true;At=Step::Done;}
  void Replay(){*this=Progress{};}
  void Advance(bool CanUseFortune)
  {
   switch(At)
   {
    case Step::Intro:Begin();break;
    case Step::Clues:ReadGuide();break;
    case Step::Strength:At=CanUseFortune?Step::Fortune:Step::Order;break;
    case Step::Fortune:At=Step::Order;break;
    case Step::Order:At=Step::Seal;break;
    case Step::Seal:Skip();break;
    default:break;
   }
  }
 };
}

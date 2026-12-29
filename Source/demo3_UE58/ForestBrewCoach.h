#pragma once

// Session only. Inputs are visible board facts, never hidden recipe values.
namespace ForestBrewCoach
{
 enum class Step { Choose, Intro, Clues, Bag, Strength, Fortune, Order, Seal, Done };
 struct Progress
 {
  Step At=Step::Intro;
  int Request=0,Count=0;
  bool Seen=false,Skipped=false;
  Step Resume=Step::Choose;

  void Observe(int Id,int Items,bool HasFortune,bool Confirming)
  {
   const bool Changed=Id!=Request;
   const int Previous=Count;
   Request=Id;
   Count=Id?Items:0;
   // Track the visible brew even when the player has skipped the guide.
   // Replaying it never resets the player's recipe or request.
   if(!Request)Resume=Step::Choose;
   else if(Confirming)Resume=Step::Seal;
   else if(!Count)Resume=Step::Clues;
   else Resume=Count==1&&!HasFortune?Step::Strength:Step::Order;
   if(Skipped || !Seen)return;
   if(!Request || Changed || Confirming || Count>Previous)At=Resume;
   else if(!Count && Previous>0)At=Step::Bag;
  }
  void Begin(){if(At==Step::Intro){Seen=true;At=Resume;}}
  void ReadGuide(){if(At==Step::Clues)At=Step::Bag;}
  void Skip(){Skipped=Seen=true;At=Step::Done;}
  void Replay(){Skipped=Seen=false;At=Step::Intro;}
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

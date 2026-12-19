#pragma once

// Only the visible recipe and the selected operation enter this helper.
// It cannot see a commission target, modify the recipe or submit a brew.
namespace ForestFirstBrew
{
 enum class Hint { Choose, Gather, Compare, Empty, Overflow, Confirm, Ignored, Merge, Side,
                   Next, Seal, NoWind, Unchanged, Fortune, First, Combined, Full, Inspect };
 struct State
 {
  bool HasRequest=false,HasItem=false,Confirming=false,Selected=false,Ignored=false,Merged=false,Side=false;
  bool Next=false,Seal=false,StarWithoutWind=false,Changed=false,Item=false;
  int Count=0,Slots=0,Total=0;
 };
 inline Hint Select(const State& S)
 {
  if(!S.HasRequest)return Hint::Choose;
  if(!S.Count)return S.HasItem?Hint::Compare:Hint::Gather;
  if(S.Total>24)return Hint::Overflow;
  if(S.Confirming)return S.Total==0?Hint::Empty:Hint::Confirm;
  if(!S.Selected)return Hint::Inspect;
  if(S.Ignored)return Hint::Ignored;
  if(S.Merged)return Hint::Merge;
  if(S.Side)return Hint::Side;
  if(S.Next)return Hint::Next;
  if(S.Seal)return Hint::Seal;
  if(S.StarWithoutWind)return Hint::NoWind;
  if(!S.Changed)return Hint::Unchanged;
  if(!S.Item)return Hint::Fortune;
  if(S.Count>=S.Slots)return Hint::Full;
  return S.Count==1?Hint::First:Hint::Combined;
 }
 inline const TCHAR* Copy(Hint H,bool En)
 {
  switch(H)
  {
   case Hint::Choose:return En?TEXT("Each person needs a separate bottle. Choose a name to read what she told you."):TEXT("每个人要的药都不同。先点一位委托人的名字，看看她白天提过哪些要求。");
   case Hint::Gather:return En?TEXT("There are no ingredients in the bag. Leave the table and gather mushrooms or shells in the forest."):TEXT("背包里还没有小物。先离开工作台，到林子里采些蘑菇或贝壳。");
   case Hint::Compare:return En?TEXT("What should the potion do? Press J to find a matching effect, then choose a keepsake from your bag. You can still take it back."):TEXT("她想让这瓶药起什么作用？按 J 找到效果相近的那一页，再从背包里点一件合适的小物入锅。放进去还能取回。");
   case Hint::Empty:return En?TEXT("The brew has no strength left. Confirming delivers an empty bottle. Take an item back or change the order to keep brewing."):TEXT("锅里的药性全是零。再确认就会交出空瓶。想继续调药，可以取回材料或换个顺序。");
   case Hint::Overflow:return En?TEXT("Over 24 points. Sealing now will spoil the brew. Return an item or change the order."):TEXT("药性总量超过了 24 点，再封瓶就会毁掉这锅药。取回一件，或换个顺序看看。");
   case Hint::Confirm:return En?TEXT("Confirm Sealing delivers this bottle and spends everything in it. To try another mix, use Return or the arrows."):TEXT("再点「确认封瓶」，这瓶药就交出去了，锅里的材料也会用掉。想再改改，点「取回」或用箭头换序。");
   case Hint::Ignored:return En?TEXT("This went in after the seal and had no effect. Use ← to move it before the seal."):TEXT("放到这里时，锅口已经封住了，这一件没起作用。用 ← 把它移到封口之前。");
   case Hint::Merge:return En?TEXT("The side brew has joined the main pot. Check the bright dot for the combined result."):TEXT("单独调的那一份已经并回主锅。看亮点的位置，就知道合在一起有多强了。");
   case Hint::Side:return En?TEXT("This step uses a separate pot. Follow the pale blue line until the two brews join."):TEXT("这一步在副锅里单独调。顺着青色虚线看，等两锅合到一起，主锅才会跟着变。");
   case Hint::Next:return En?TEXT("This changes what comes next. Check the item to its right, or move the modifier before the item it should affect."):TEXT("它改变的是后面的操作。看看右边接的是什么，用箭头把它移到想改变的那一步之前。");
   case Hint::Seal:return En?TEXT("This seals the pot. Move any ingredients that still need to take effect to its left."):TEXT("这一步会封住锅口。还想让哪件材料起作用，就把它移到这一步左边。");
   case Hint::NoWind:return En?TEXT("The Star acts on wind already in the pot. There was none at this step. Put a Wind item before the card."):TEXT("「星」只能改变锅里已有的风。轮到它时，锅里还没有风。把带风的小物放在「星」的左边试试。");
   case Hint::Unchanged:return En?TEXT("The strength stayed the same. Read this step below and try moving it with the arrows."):TEXT("这一步前后，药性没有变。看看下方的作用说明，再用箭头换个位置试试。");
   case Hint::Fortune:return En?TEXT("The card acts when its turn comes. Move it with the arrows and compare the final strengths."):TEXT("轮到这张牌时，它才会施法。用箭头挪动它，再看看整锅药性有什么不同。");
   case Hint::First:return En?TEXT("The bright dot shows the brew now. Press J to see what this strength can do. Another item of the same element adds to it."):TEXT("亮点是这锅药现在的位置。按 J 看看这个分量能做什么。若还嫌弱，放入同种元素的小物，分量就会相加。");
   case Hint::Combined:return En?TEXT("Compare the final strengths with her clues. Slots can stay empty and fortunes are optional. You can leave without sealing."):TEXT("对照她的要求，看看整锅药性够不够。槽位可以留空，日运也可以不用。不封瓶就退出，材料还在。");
   case Hint::Full:return En?TEXT("All slots are occupied. Return one to make room, or move items with the arrows."):TEXT("槽位都用上了。点「取回」就能换一件，也可以用箭头调整顺序。");
   default:return En?TEXT("Select a slot to see how that step changed the brew."):TEXT("点锅里的一件小物或日运，看看轮到它时，药性发生了什么变化。");
  }
 }
}

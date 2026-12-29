#pragma once

// Visible, active commissions only. The caller has already removed disconnected
// lines. This view has no access to recipes, scores, or the dawn text.
namespace ForestDelivery
{
 enum class State { Ask, Ready, Sealed, Latest };
 struct Progress
 {
  int Total=0, Delivered=0, Ready=0;
  State Add(int Id,int Latest,bool Accepted,bool Resolved)
  {
   ++Total;
   if(Resolved){++Delivered;return Id==Latest?State::Latest:State::Sealed;}
   if(!Accepted)return State::Ask;
   ++Ready;
   return State::Ready;
  }
  int Left() const{return Total-Delivered;}
  int Missing() const{return Left()-Ready;}
  bool Filled(int Slot) const{return Slot>=0 && Slot<Delivered;}
  bool Fresh(int Slot) const{return Filled(Slot) && Slot==Delivered-1;}
 };
}

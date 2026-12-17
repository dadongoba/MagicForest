#pragma once

// Only the validated, persisted action can bridge the two conversations.
// Offer and Brew are free-text turns, never automatic player choices.
namespace ForestMessenger
{
 enum class EStep { Idle, Greeting, Cabin, Offer, Gather, Neighbours, Brew };
 inline EStep Next(EStep Step)
 {
  switch(Step)
  {
   case EStep::Greeting:return EStep::Cabin;
   case EStep::Cabin:return EStep::Offer;
   case EStep::Gather:return EStep::Neighbours;
   case EStep::Neighbours:return EStep::Brew;
   default:return EStep::Idle;
  }
 }
 inline bool StartsGuide(int Day,bool Messenger,bool NewlySaved)
 {
  return Day==1 && Messenger && NewlySaved;
 }
 enum class EVisit { Both, Smith, Writer, Done };
 inline EVisit StillNeeded(bool HasSmith,bool HasWriter)
 {
  return HasSmith?(HasWriter?EVisit::Done:EVisit::Writer):(HasWriter?EVisit::Smith:EVisit::Both);
 }
}

#pragma once

namespace ForestMessenger
{
 enum class EStep
 {
  Idle, Greeting, Topics,
  Boat, Offer,
  Materials, Elements, Voices, Guess, Questions, Extract,
  Recipe, Amounts, Compare, Listen,
  FreeTalk,
  Gather, Neighbours, Brew
 };
 constexpr int TopicCount=3;
 inline int TopicOf(EStep Step)
 {
  switch(Step)
  {
   case EStep::Boat:case EStep::Offer:return 0;
   case EStep::Materials:case EStep::Elements:case EStep::Voices:case EStep::Guess:case EStep::Questions:case EStep::Extract:return 1;
   case EStep::Recipe:case EStep::Amounts:case EStep::Compare:case EStep::Listen:return 2;
   default:return -1;
  }
 }
 inline EStep Next(EStep Step)
 {
  switch(Step)
  {
   case EStep::Greeting:return EStep::Topics;
   case EStep::Boat:return EStep::Offer;
   case EStep::Materials:return EStep::Elements;
   case EStep::Elements:return EStep::Voices;
   case EStep::Voices:return EStep::Guess;
   case EStep::Guess:return EStep::Questions;
   case EStep::Questions:return EStep::Extract;
   case EStep::Recipe:return EStep::Amounts;
   case EStep::Amounts:return EStep::Compare;
   case EStep::Compare:return EStep::Listen;
   case EStep::Offer:case EStep::Extract:case EStep::Listen:return EStep::Topics;
   case EStep::Gather:return EStep::Neighbours;
   case EStep::Neighbours:return EStep::Brew;
   default:return EStep::Idle;
  }
 }

 // Session-local reading progress is independent of familiarity and quest acceptance.
 struct FTopics
 {
  int ReadMask=0;
  bool HasRead(int Index) const {return Index>=0 && Index<TopicCount && (ReadMask&(1<<Index))!=0;}
  bool Complete() const {return ReadMask==(1<<TopicCount)-1;}
  bool Advance(EStep& Step,int Choice=-1)
  {
   if(Step==EStep::Topics)
   {
    constexpr EStep First[TopicCount]={EStep::Boat,EStep::Materials,EStep::Recipe};
    if(Choice>=0 && Choice<TopicCount)Step=First[Choice];
    else if(Choice==-1 && Complete())Step=EStep::FreeTalk;
    else return false;
    return true;
   }
   const EStep Destination=Next(Step);
   if(Choice!=-1 || Destination==EStep::Idle)return false;
   const int Index=TopicOf(Step);
   if(Destination==EStep::Topics && Index>=0)ReadMask|=1<<Index;
   Step=Destination;
   return true;
  }
 };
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

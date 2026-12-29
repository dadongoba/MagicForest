#pragma once
/** Read-only opening state machine. Closing a note never counts as a draw. */
namespace ForestOpening
{
 enum class ENote{None,Draw,Touch,MoreDraws,Remaining,Leave};
 struct FState
 {
  bool FirstDay=true,Awake=false,Inside=false,RevealOpen=false,GuideOpen=false,GuideViewed=false;
  bool DrawNote=false,RemainingNote=false,LeaveNote=false;
  int DrawCount=0,DrawGoal=3;
 };
 // Filter interactions before measuring range. Zero is an uncapped daily draw.
 inline bool CanDraw(int Count,int Limit){return Limit<=0 || Count<Limit;}
 inline bool CanUsePot(bool Night,bool PendingCommission){return Night && PendingCommission;}
 inline bool FortuneQuotaMet(int DrawCount,int DrawGoal)
 {
  return DrawCount >= (DrawGoal > 0 ? DrawGoal : 3);
 }
 inline bool ShouldCloseCabinDoor(const FState& S)
 {
  return S.FirstDay && (!FortuneQuotaMet(S.DrawCount,S.DrawGoal) || S.RevealOpen);
 }
 inline ENote Next(const FState& S)
 {
  if(!S.FirstDay || !S.Awake || !S.Inside || S.RevealOpen || S.GuideOpen)return ENote::None;
  if(S.DrawCount<=0)return S.DrawNote?ENote::None:ENote::Draw;
  if(FortuneQuotaMet(S.DrawCount,S.DrawGoal))return S.LeaveNote?ENote::None:ENote::Leave;
  if(S.GuideViewed && !S.RemainingNote)return ENote::Remaining;
  return ENote::None;
 }
 // One producer for the tutorial and the key hints. These values belong to
 // this run only. Covering the field never queues a replay of an old note.
 enum class EShortcuts { None, Draw, DrawAndRead, Leave };
 struct FPresentation
 {
  ENote Note=ENote::None;
  EShortcuts Keys=EShortcuts::None;
  int Draws=-1;
  bool Touched=false,Departed=false;

  void Dismiss(){Note=ENote::None;Keys=EShortcuts::None;}
  void Update(const FState& S,bool BottleInReach)
  {
   if(S.LeaveNote)Departed=true;
   if(!S.FirstDay || !S.Awake || !S.Inside || Departed || S.RevealOpen || S.GuideOpen)
   {
    Dismiss();
    return;
   }
   // A closed reveal is the boundary between draws. A transient stale
   // sample must never move the tutorial back to a previous bottle.
   if(S.DrawCount<Draws)return;
   const bool Full=FortuneQuotaMet(S.DrawCount,S.DrawGoal);
   Keys=Full?EShortcuts::Leave:S.DrawCount>0&&!S.GuideViewed?EShortcuts::DrawAndRead:EShortcuts::Draw;
   if(Draws!=S.DrawCount)
   {
    Draws=S.DrawCount;
    Note=Next(S);
    if(!Full && Draws>0 && Note==ENote::None)Note=ENote::MoreDraws;
   }
   if(!Full && Draws==0 && !S.DrawNote && BottleInReach && !Touched)
   {
    Touched=true;
    Note=ENote::Touch;
   }
  }
 };

 // Sampled at 5 Hz. A single floor miss must not dismiss the note, start
 // the day clock or send the messenger out to meet the player.
 struct FCabinPresence
 {
  int Confirmed=-1;
  int Candidate=-1;
  void Reset(int Value){Confirmed=Value;Candidate=-1;}
  int Observe(int Sample)
  {
   if(Sample<0 || Sample==Confirmed)Candidate=-1;
   else if(Confirmed<0 || Sample==Candidate)Reset(Sample);
   else Candidate=Sample;
   return Confirmed;
  }
 };
 inline bool MessengerCanApproach(int CabinPresence,bool Popup){return CabinPresence==0 && !Popup;}
}

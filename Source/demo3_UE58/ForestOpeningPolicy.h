#pragma once
/** Read-only opening state machine. Closing a note never counts as a draw. */
namespace ForestOpening
{
 enum class ENote{None,Draw,Remaining,Leave};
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
 inline bool MessengerCanApproach(int CabinPresence,bool Popup){return CabinPresence==0 && !Popup;}
}

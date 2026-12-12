#pragma once
/** Read-only opening state machine. Viewing or closing a note is not an action. */
namespace ForestOpening
{
 enum class ENote{None,Draw,Guide,Leave};
 struct FState{bool FirstDay=true,Awake=false,Inside=false,Drawn=false,RevealOpen=false,GuideOpen=false,GuideViewed=false,DrawNote=false,GuideNote=false,LeaveNote=false;};
 inline ENote Next(const FState& S)
 {
  if(!S.FirstDay || !S.Awake || !S.Inside || S.RevealOpen || S.GuideOpen)return ENote::None;
  if(!S.Drawn)return S.DrawNote?ENote::None:ENote::Draw;
  if(S.GuideViewed)return S.LeaveNote?ENote::None:ENote::Leave;
  return S.GuideNote?ENote::None:ENote::Guide;
 }
 inline bool MessengerCanApproach(int CabinPresence,bool Popup){return CabinPresence==0 && !Popup;}
}

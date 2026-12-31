#pragma once
#include <algorithm>

// Local Slate units (after viewport DPI). Keep type legible on a narrow window,
// collapse the illustration before sacrificing the reading column.
namespace ForestFieldLayout
{
 struct FMetrics
 {
  float Scale=1, Width=1600, Height=900;
  float Portrait=394, Margin=78, History=590, Response=260, FieldWidth=404;
  bool FullHistory=false;
 };

 inline FMetrics Measure(float Width,float Height)
 {
  FMetrics M;
  const float Fit=std::min(Width/1600.f,Height/900.f);
  M.Scale=std::max(.1f,std::min({std::clamp(Fit,.72f,1.6f),Width/620.f,Height/580.f}));
  M.Width=Width/M.Scale;
  M.Height=Height/M.Scale;
  M.History=std::min(590.f,M.Width*.38f);
  M.FullHistory=M.Width-M.History<550;
  if(M.FullHistory)M.History=M.Width;
  M.Margin=std::clamp(M.Width*.048f,24.f,94.f);
  M.Portrait=M.Width<900.f?0.f:std::min({M.Width*.25f,M.Height*.44f,420.f});
  M.Response=std::clamp(M.Height*.32f,170.f,356.f);
  M.FieldWidth=std::min(404.f,M.Width*.41f);
  return M;
 }
 // Wrapping must not depend on the previous line's measured text, especially
 // when a short greeting is replaced by a long answer or history is toggled.
 inline float HistoryInset(const FMetrics& M){return std::clamp(M.History*.084f,18.f,50.f);}
 inline float HistoryWrap(const FMetrics& M)
 {
  return std::max(1.f,M.History-2*HistoryInset(M)-12.f-24.f); // row padding, scrollbar
 }
 inline float TalkMargin(const FMetrics& M,bool History)
 {
  return History?std::min(M.Margin,M.Width*.035f):M.Margin;
 }
 inline float TalkLeft(const FMetrics& M,bool History,bool Portrait)
 {
  return !History && Portrait && M.Portrait>0?M.Portrait+42.f:TalkMargin(M,History);
 }
 inline float TalkWrap(const FMetrics& M,bool History,bool Portrait,bool Reply=false)
 {
  const float Side=History && !M.FullHistory?M.History:0;
  const float Width=M.Width-Side-TalkMargin(M,History)-TalkLeft(M,History,Portrait);
  // The reply button has an action label and Enter keycap instead of a scrollbar.
  return std::max(1.f,Width-(Reply?224.f:24.f));
 }
 // Use the measured viewport, keeping one overlapping line for the reader.
 inline bool MoreText(float Offset,float End){return End-Offset>1.f;}
 inline float ReadOn(float Offset,float End,float Visible)
 {
  if(Visible<=0.f || !MoreText(Offset,End))return Offset;
  return std::min(End,Offset+std::max(Visible*.5f,Visible-44.f));
 }
 // Pinned actions reserve their own space below the scrollable message.
 // On a completed tutorial menu, all three review choices and Continue coexist.
 inline float DialogueProse(const FMetrics& M,bool Topics,bool Reply)
 {
  const float Chrome=M.Height<745.f?214.f:260.f;
  const float Choices=Topics?198.f:0.f;
  const float Action=Reply?(Topics?64.f:124.f):(Topics?0.f:54.f);
  return std::clamp(M.Height-Chrome-Choices-Action,36.f,M.Response);
 }
}

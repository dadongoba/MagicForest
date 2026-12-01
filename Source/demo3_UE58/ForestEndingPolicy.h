#pragma once
// Journey-wide ending classification, independent of per-commission scoring.
namespace ForestEndingPolicy
{
enum class Result { Unknown, Ended, Fulfilled, Mixed, Unfinished };
struct Summary {
 int Recorded=0,Completed=0,Deviated=0,Unknown=0,TerminatedDay=0;
 void Add(int Day,int Grade,bool Terminated,bool HasOutcome) {
  ++Recorded;
  if(!HasOutcome){++Unknown;return;}
  if(Terminated && (!TerminatedDay || Day<TerminatedDay))TerminatedDay=Day;
  if(Grade<=1)++Completed;else ++Deviated;
 }
 Result Classify() const {
  if(TerminatedDay)return Result::Ended;
  if(!Recorded || Unknown)return Result::Unknown;
  if(Completed==Recorded)return Result::Fulfilled;
  return Completed?Result::Mixed:Result::Unfinished;
 }
};
}

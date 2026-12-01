#include "ForestEnding.h"
#include "ForestAlchemy.h"
FForestEndingReport ForestEnding::Calculate(const TArray<FForestBrewRecord>& Records,int32 LastDay)
{
 FForestEndingReport Out;Out.LastDay=FMath::Clamp(LastDay,1,3);Out.Early=Out.LastDay<3;
 const TCHAR* Ids[]={TEXT("blacksmith"),TEXT("operator"),TEXT("novelist")};
 const TCHAR* Names[]={TEXT("Natta"),TEXT("Fawnia"),TEXT("Morganna")};
 const TCHAR* Roles[]={TEXT("铁匠"),TEXT("传信人"),TEXT("小说家")};
 for(int32 Person=0;Person<3;++Person) {
  FForestEndingPerson P;P.Persona=Ids[Person];P.Name=Names[Person];P.Role=Roles[Person];
  for(int32 Day=1;Day<=Out.LastDay;++Day) {
   const auto* R=Records.FindByPredicate([&](const FForestBrewRecord& B){return B.Day==Day && B.CommissionId==Person*3+Day && B.Result.bValid;});
   if(R){P.Summary.Add(Day,R->WorldOutcome.Grade,R->WorldOutcome.bDisconnected,R->WorldOutcome.Revision>0);
    P.Days.Add(FString::Printf(TEXT("第 %d 天 · %s\n%s"),Day,*R->Result.Verdict,R->WorldOutcome.Revision?*R->WorldOutcome.TaskFact:TEXT("此记录没有保存完整的后果资料。")));}
   else {if(!P.Summary.TerminatedDay)++P.Summary.Unknown;P.Days.Add(FString::Printf(TEXT("第 %d 天 · %s"),Day,P.Summary.TerminatedDay?TEXT("对方没有再向你提出委托。"):TEXT("没有可核对的交付记录。")));}
  }
  using namespace ForestEndingPolicy;
  switch(P.Summary.Classify()) {
   case Result::Ended:P.Heading=TEXT("对方已不再托付你");break;
   case Result::Fulfilled:P.Heading=TEXT("每次托付都得到了帮助");break;
   case Result::Mixed:P.Heading=TEXT("帮上了忙，也留下了遗憾");break;
   case Result::Unfinished:P.Heading=TEXT("托付的事情仍有遗留问题");break;
   default:P.Heading=TEXT("这段经历的记录尚不完整");break;
  }
  Out.Completed+=P.Summary.Completed;Out.Deviated+=P.Summary.Deviated;Out.Terminated+=P.Summary.TerminatedDay?1:0;
  Out.People.Add(MoveTemp(P));
 }
 return Out;
}

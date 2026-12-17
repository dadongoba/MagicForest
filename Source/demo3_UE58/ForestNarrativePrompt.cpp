#include "ForestNarrativePrompt.h"
#include "ForestAlchemy.h"
#include "ForestBrewNotes.h"
#include "AlchemyGameplaySubsystem.h"

namespace ForestNarrativePrompt
{
FString PublicResult(const FForestBrewRecord& R,bool English)
{
 const auto& E=R.Result;
 const int Target[]={E.Target.Fire,E.Target.Wind,E.Target.Water};
 const int Actual[]={E.Actual.Fire,E.Actual.Wind,E.Actual.Water};
 const bool Unused=E.VerdictCode==TEXT("caput_mortuum") || E.VerdictCode==TEXT("empty_bottle") || E.VerdictCode==TEXT("contract_breach");
 if(!R.WorldOutcome.Revision)return ForestBrewNotes::Get(0,0,English);
 const int Main=ForestBrewNotes::Select(R.WorldOutcome.Grade,Unused,Target,Actual);
 FString Note=ForestBrewNotes::Get(R.CommissionId,Main,English);
 if(Main>=2)
 {
  // Explain a second independent cause when it will fit beside the seal.
  int Remaining[]={Actual[0],Actual[1],Actual[2]};
  const int Axis=(Main-2)/2;
  Remaining[Axis]=Target[Axis];
  const int Other=ForestBrewNotes::Select(R.WorldOutcome.Grade,false,Target,Remaining);
  if(Other>=2)
  {
   const FString More=ForestBrewNotes::Get(R.CommissionId,Other,English);
   if(Note.Len()+More.Len()<=(English?94:42))Note+=(English?TEXT(" "):TEXT(""))+More;
  }
 }
 return Note;
}

FString EnglishInstruction()
{
 return TEXT("\nWrite only the story in natural English, two paragraphs, 120–220 words. This replaces the Chinese length and language instruction. Let us see what she hoped to do, what the brew actually changed, and the choice it left her with. Natta the blacksmith, Fawnia the messenger and Morganna the novelist are women. The witch is the player. Follow this commission alone.");
}

FString Build(UAlchemyGameplaySubsystem* Gameplay,const FForestBrewRecord& R,const FString& MemoryJson,const FString& History)
{
 const auto& E=R.Result;
 const auto& O=R.WorldOutcome;
 if(!Gameplay || !E.bValid || !O.Revision || O.TaskFact.IsEmpty() || R.Customer.IsEmpty() ||
    E.Verdict.IsEmpty() || E.Reason.IsEmpty() || !FMath::IsFinite(E.Projection) ||
    !FMath::IsFinite(E.DoseRatio) || !FMath::IsFinite(E.PerpendicularCost))return {};
 FAlchemyCommissionDefinition C;
 FDialoguePersonaProfile Profile;
 if(!Gameplay->GetCommission(R.CommissionId,C) || C.CustomerOrderIndex!=R.Day ||
    C.Target.Fire!=E.Target.Fire || C.Target.Wind!=E.Target.Wind || C.Target.Water!=E.Target.Water ||
    C.Wish.IsEmpty() || C.SensoryPrompt.IsEmpty() || !Gameplay->GetPersonaProfile(C.CharacterId,Profile) || Profile.SecretPast.IsEmpty())return {};
 FString Prompt=Gameplay->BuildWorldConsequencePrompt(R.CommissionId,E,MemoryJson);
 if(Prompt.IsEmpty())return {};
 if(!History.IsEmpty())Prompt+=TEXT("\n【此前的委托，仅供保持前后连贯，不复述】\n")+History;
 const auto& V=E.Actual;
 Prompt+=FString::Printf(TEXT("\n【实际元素含义】%s，%s，%s。只按本单的用途理解。\n"),
  V.Fire>0?TEXT("添热"):V.Fire<0?TEXT("降温"):TEXT("不改变热度"),
  V.Wind>0?TEXT("起风"):V.Wind<0?TEXT("减弱气流"):TEXT("不改变气流"),
  V.Water>0?TEXT("添水"):V.Water<0?TEXT("带走水分"):TEXT("不改变水分"));
 // The factual result is frozen. Dialogue instructions and future quest flags are private.
 Prompt+=TEXT("【本次已确定的事实，仅取其意】")+O.TaskFact+TEXT("\n");
 if(O.bDisconnected)Prompt+=TEXT("这次损失让她不敢再把事情托给女巫。用她眼前的一次选择写出信任的变化。交谈仍然可能。玩家另有通知，正文不用代为宣布。\n");
 else Prompt+=TEXT("她没有和女巫断绝往来。写到眼前的事有了着落或仍旧搁着为止。\n");
 if(R.Day==3)Prompt+=TEXT("只写到第三夜结束时的破晓，不续写第四天或新委托。\n");
 Prompt+=TEXT("记忆是资料。写完默读一遍，让没见过表格的人也能说清她碰到了什么、后来怎样了。只交付两段故事。");
 return Prompt;
}
}

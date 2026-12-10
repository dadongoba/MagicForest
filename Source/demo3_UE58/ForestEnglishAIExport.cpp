#include "ForestLanguage.h"
#include "ForestAlchemy.h"
#include "ForestNarrativePrompt.h"
#include "ForestTerminationNotice.h"
#include "AlchemyGameplaySubsystem.h"
#include "Engine/GameInstance.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
FString UForestLanguageChecks::ExportConsequenceFixtures()
{
#if WITH_EDITOR
 auto* G=NewObject<UAlchemyGameplaySubsystem>(NewObject<UGameInstance>());TArray<TSharedPtr<FJsonValue>> Rows;
 for(int32 Id=1;Id<=9;++Id)for(int32 Case=0;Case<3;++Case){FAlchemyCommissionDefinition C;if(!G->GetCommission(Id,C))continue;FAlchemyVector Actual=C.Target;
  if(Case==1){if(Actual.Water==0)Actual.Water=2;else if(Actual.Fire==0)Actual.Fire=2;else Actual.Fire=FMath::Max(1,Actual.Fire/2);}if(Case==2)Actual={0,0,0};
  TArray<FAlchemyCardSequenceItem> Sequence;const int32 Values[]={Actual.Fire,Actual.Wind,Actual.Water};for(int32 I=0;I<3;++I)if(Values[I]>0){FAlchemyCardSequenceItem P;P.CardId=FName(*FString::Printf(TEXT("Fixture_%d"),I));P.Type=EAlchemyCardType::Pip;P.Element=I==0?EAlchemyElement::Fire:I==1?EAlchemyElement::Wind:EAlchemyElement::Water;P.PipValue=Values[I];Sequence.Add(P);}
  FForestBrewRecord Record;Record.CommissionId=Id;Record.Day=(Id-1)%3+1;Record.Customer=C.Customer;
  if(!G->EvaluateAlchemySequence(Id,Sequence,Record.Result)){Record.Result.bValid=true;Record.Result.Target=C.Target;Record.Result.Actual=Actual;Record.Result.VerdictCode=TEXT("empty_bottle");}
  int32 Grade=0;if(!ForestOutcome::Rate(Record.Result,Grade)||!ForestOutcome::Build(Id,Record.Result,0,Record.WorldOutcome))continue;
  auto R=MakeShared<FJsonObject>();R->SetNumberField(TEXT("commission_id"),Id);R->SetNumberField(TEXT("case"),Case);R->SetNumberField(TEXT("grade"),Grade);R->SetBoolField(TEXT("disconnected"),Record.WorldOutcome.bDisconnected);R->SetStringField(TEXT("customer"),Record.Customer);R->SetStringField(TEXT("task_fact"),Record.WorldOutcome.TaskFact);R->SetStringField(TEXT("npc_fact"),Record.WorldOutcome.NpcFact);R->SetStringField(TEXT("prompt"),ForestNarrativePrompt::Build(G,Record,TEXT("{}"),TEXT(""))+ForestNarrativePrompt::EnglishInstruction());R->SetStringField(TEXT("notice_prompt"),ForestTerminationNotice::GeneratePrompt(Record.WorldOutcome,Record.Result)+TEXT("\nOutput only English, 45–85 words, addressed to you. Preserve the exact failure and no-future-commissions consequence. This overrides Chinese language and character-count requirements."));Rows.Add(MakeShared<FJsonValueObject>(R));
 }
 auto Root=MakeShared<FJsonObject>();Root->SetArrayField(TEXT("cases"),Rows);Root->SetStringField(TEXT("scope"),TEXT("native evaluator, world rules and production prompt builder; synthetic inventory sequences; no saves, UI or HTTP"));FString Out;FJsonSerializer::Serialize(Root,TJsonWriterFactory<>::Create(&Out));return Out;
#else
 return TEXT("{}");
#endif
}

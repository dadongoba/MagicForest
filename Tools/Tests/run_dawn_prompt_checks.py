#!/usr/bin/env python3
"""Exercise the game's dawn and termination prompt assembly with synthetic, frozen inputs.
Adapters stand in for UE JSON, the earlier task prompt and the inventory. No model or map.
"""
import json
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT/'Source/demo3_UE58'
story = (SRC/'ForestNarrativePrompt.cpp').read_text()
notice = (SRC/'ForestTerminationNotice.cpp').read_text()
journal = (SRC/'ForestDawnJournal.cpp').read_text()
assert 'ForestTerminationNotice::Fallback(R,bEnglish)' in journal
tasks = json.loads((ROOT/'Config/ForestWorldRules.json').read_text())['Commissions']
knowledge = json.loads((ROOT/'Config/ForestCommissionKnowledge.json').read_text())['entries']
# Cover the live builder as well as the C++ test double. These format hints
# must not reappear during language selection, polishing or a review.
base = (ROOT/'Plugins/DialogueMemoryTable/Source/DialogueMemoryTable/Private/AlchemyGameplaySubsystem.cpp').read_text().split('FString UAlchemyGameplaySubsystem::BuildWorldConsequencePrompt(',1)[1]
runtime = (SRC/'ForestAlchemy.cpp').read_text().split('void UForestAlchemy::GenerateConsequence()',1)[1].split('void UForestAlchemy::FinishResult()',1)[0]
polish = (SRC/'ForestDawnProse.h').read_text()
forest = (SRC/'ForestEpilogue.cpp').read_text()
for token in ('第一段','第二段','每段留出','分两段','两段纯正文','独自处理','她独自','只拍她自己','the only person','two paragraphs','eighth sentence','four sentences','No new people',r'Story.Contains(TEXT("\n\n"))'):
    assert token not in base+story+runtime+polish, token
for token in ('选一个常有人经过的地方', '同一处细节', '最后停在一件', 'End on an image or action'):
    assert token not in forest, token
assert '与这份委托有自然联系的人可以出现' in base and 'Other people may appear' in story
assert '200至300个汉字' in runtime and '120–220 words' in story
assert 'no new people' not in (ROOT/'Tools/Tests/run_english_consequence_live.py').read_text().lower()
assert len(tasks) == len(knowledge) == 9
en_table=json.loads((ROOT/'Config/ForestUIText.en.json').read_text())
for idx,word in [(2,'敲直'),(4,'渡过河'),(5,'货舟'),(8,'新稿'),(9,'木封面')]:
    text=tasks[idx-1]['Terminal']
    assert word in text and en_table.get(text)
assert '传送' not in tasks[3]['Terminal'] and 'teleport' not in en_table[tasks[3]['Terminal']].lower()
cases = []
for task, brief in zip(tasks, knowledge):
    assert task['Id'] == brief['commission_id'] and task['Persona'] == brief['persona']
    args = [task['Id'], task['Persona'], task['Success'], task['Partial'], task['Terminal']]
    cases.append('check('+','.join(json.dumps(a,ensure_ascii=False) for a in args)+',{'+','.join(map(str,brief['target']))+'});')

native=r'''
#include <string>
#include <algorithm>
#include <cctype>
namespace ESearchCase{enum Type{CaseSensitive};}
#include <cstdio>
#include <cmath>
#include <cassert>
#include <memory>
#include <iostream>
#include <set>
using TCHAR=char;
#define TEXT(x) x
#include "ForestBrewNotes.h"
struct FString:std::string{
 using std::string::string;
 FString(const std::string& s):std::string(s){}
 bool IsEmpty()const{return empty();}
 int Len()const{return int(size());}
 bool Contains(const FString& s,ESearchCase::Type)const{return has(s);}
 FString Mid(int i)const{return substr(i);}
 FString TrimStart()const{auto i=find_first_not_of(" \t");return i==npos?FString():FString(substr(i));}
 bool StartsWith(const FString& s)const{return size()>=s.size() && std::equal(s.begin(),s.end(),begin(),[](unsigned char a,unsigned char b){return std::tolower(a)==std::tolower(b);});}
 bool RemoveFromStart(const FString& s){if(!StartsWith(s))return false;erase(0,s.size());return true;}
 bool has(const FString& s)const{return find(s)!=npos;}
 template<class... Args> static FString Printf(const char* f,Args... args){
   char b[512];std::snprintf(b,sizeof(b),f,args...);return b;
 }
};
using FName=FString;
struct FMath{static bool IsFinite(float x){return std::isfinite(x);}};
struct FAlchemyVector{int Fire=0,Wind=0,Water=0;};
struct FAlchemyEvaluationResult{
 FAlchemyVector Target,Actual;
 FString VerdictCode,Verdict="verdict",Reason="reason";
 float Projection=0,DoseRatio=0,PerpendicularCost=0;
 bool bValid=true;
};
struct FForestWorldOutcome{int Revision=1,Grade=0;bool bDisconnected=false;FString TaskFact,NpcFact,Persona;};
struct FForestBrewRecord{int Day=1,CommissionId=1;FString Customer="Customer";FAlchemyEvaluationResult Result;FForestWorldOutcome WorldOutcome;};
struct FAlchemyCommissionDefinition{FAlchemyVector Target;int CustomerOrderIndex;FString CharacterId,Wish="wish",SensoryPrompt="scene";};
struct FDialoguePersonaProfile{FString SecretPast="past";};
struct UAlchemyGameplaySubsystem{
 FAlchemyCommissionDefinition C;
 bool GetCommission(int,FAlchemyCommissionDefinition& Out){Out=C;return true;}
 bool GetPersonaProfile(FString,FDialoguePersonaProfile&){return true;}
 FString BuildWorldConsequencePrompt(int,const FAlchemyEvaluationResult&,FString){return "base";}
};
template<class T>struct TArray{};
struct FForestMagicItem{};
template<class T>auto MakeShared(){return std::make_shared<T>();}
struct FJsonObject{
 FString data;
 void SetStringField(FString k,FString v){data+=k+"="+v+";";}
 void SetBoolField(FString k,bool v){SetStringField(k,v?"true":"false");}
};
template<class T=void>struct TJsonWriterFactory{static FString* Create(FString* s){return s;}};
struct FJsonSerializer{static void Serialize(std::shared_ptr<FJsonObject> d,FString* out){*out=d->data;}};
''' + story[story.index('namespace ForestNarrativePrompt'):story.index('\nnamespace\n{')] + r'''
FString IngredientContext(UAlchemyGameplaySubsystem*,const FForestBrewRecord&,const TArray<FForestMagicItem>&){return "ITEM_SENTINEL";}
''' + story[story.rindex('FString Build('):] + notice[notice.index('namespace\n{'):notice.index('bool AcceptReview(')] + notice[notice.index('bool HasCommissioner('):] + r'''
std::set<FString> unavailable[2];
void check(int id,FString persona,FString success,FString partial,FString loss,FAlchemyVector target)
{
 FForestBrewRecord r;r.CommissionId=id;r.Day=(id-1)%3+1;
 auto& o=r.WorldOutcome;o.Persona=persona;
 auto& e=r.Result;e.Target=target;
 UAlchemyGameplaySubsystem g;g.C.Target=target;g.C.CustomerOrderIndex=r.Day;g.C.CharacterId=persona;
 for(FString code:{"magnum_opus","deliverable","under_dosed","side_effect","over_dosed","reversed_effect","empty_bottle","contract_breach","caput_mortuum"}){
  bool unused=code=="empty_bottle"||code=="contract_breach"||code=="caput_mortuum";
  bool ok=code=="magnum_opus"||code=="deliverable";
  o.bDisconnected=unused||code=="reversed_effect";o.Grade=o.bDisconnected?4:ok?0:3;
  e.VerdictCode=code;e.Actual=target;e.Actual.Fire+=ok?0:1;
  o.TaskFact=unused?FString("unused"):ok?success:partial;
  o.NpcFact=o.bDisconnected?loss:FString("INTERNAL_DIALOGUE");
  auto s=ForestNarrativePrompt::Build(&g,r,"{}","history",{});
  assert(s.has(o.TaskFact)&&s.has("history")==!unused&&!s.has("INTERNAL_DIALOGUE"));
  assert(s.has(loss)==o.bDisconnected);
  assert(s.has("第四天")== (r.Day==3));
  assert(s.has("ITEM_SENTINEL")==!unused&&s.has("实际元素含义")==!unused);
  assert(s.has("现场没有药效")==unused);
  assert(s.has("这件事已经办成")==ok);
  assert(s.has("本单实际没做成的部分仍未完成")==(!ok&&!unused));
  for(bool en:{false,true}){
   using namespace ForestTerminationNotice;
   auto gen=GeneratePrompt(r,en),fallback=Fallback(r,en);
   assert(gen.empty()==!o.bDisconnected && fallback.empty()==!o.bDisconnected);
   if(!o.bDisconnected)continue;
   FString name=id<=3?"Natta":id<=6?"Fawnia":"Morganna";
   assert(HasCommissioner(r,name+", the messenger, needed your help."));
   assert(HasCommissioner(r,"你交的药没能帮到 "+name+"。"));
   assert(!HasCommissioner(r,"你交的药没能帮到她。"));
   for(auto wrong:{"，你交来的药",", your brew failed.",", you delivered",", the brew you offered",", the potion you sent"})
      assert(!HasCommissioner(r,name+wrong));
   auto judge=ReviewPrompt(r,en,"CANDIDATE");
   assert(gen.has("commissioner_she=")&&gen.has("addressee_you="));
   assert(judge.has("把委托人当成交药人")&&judge.has("commissioner_she="));
   assert(gen.has(loss)&&judge.has(loss)&&judge.has("CANDIDATE"));
   assert(gen.has("45–85 words")==en&&gen.has("50至120个汉字")==!en);
   assert(gen.has("missed_work=")==unused&&gen.has("actual=")==!unused);
   assert(judge.has("missed_work=")==unused&&judge.has("actual=")==!unused);
   assert(fallback.has(en?"won't ask you":"不会再请你"));
   assert(fallback.has(id<=3?"Natta":id<=6?"Fawnia":"Morganna"));
   if(unused)unavailable[en].insert(fallback);
  }
 }
 o.NpcFact.clear();assert(ForestNarrativePrompt::Build(&g,r,"","",{}).empty());
 o.NpcFact=loss;o.Persona="mismatch";assert(ForestNarrativePrompt::Build(&g,r,"","",{}).empty());
}
int main(){
''' + '\n'.join(cases) + r'''
 assert(unavailable[0].size()==9&&unavailable[1].size()==9);
 std::cout<<"PASS 9 commissions x 9 synthetic verdict branches, 2 notice languages, 18 task-specific unavailable fallbacks, 18 invalid facts\n";
}
'''
with tempfile.TemporaryDirectory() as t:
    file=Path(t)/'check.cpp'
    file.write_text(native)
    subprocess.run(['clang++','-std=c++17','-I'+str(SRC),str(file),'-o',str(file.with_suffix(''))],check=True)
    subprocess.run([str(file.with_suffix(''))],check=True)

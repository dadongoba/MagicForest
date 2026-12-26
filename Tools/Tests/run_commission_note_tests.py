#!/usr/bin/env python3
"""Exercise the production note methods and bilingual projection, without UE or HTTP."""
from pathlib import Path
import json
import re
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / "Source/demo3_UE58"
DIALOGUE = (SRC / "ForestNPCDialogueSubsystem.cpp").read_text()
BOOK = (SRC / "ForestAlchemy.cpp").read_text()
WORK = (SRC / "ForestWorkbenchUI.cpp").read_text()
HEADER = (SRC / "ForestCommissionNotes.h").read_text()
ENTRIES = json.loads((ROOT / "Config/ForestCommissionKnowledge.json").read_text())["entries"]
ROWS = re.findall(r'\{(\d+), TEXT\("([^"]+)"\), TEXT\("([^"]+)"\), TEXT\("([^"]+)"\)\}', HEADER)
keys = set()
for order, key, zh, en in ROWS:
    pair = int(order), key
    assert pair not in keys and zh and en, pair
    keys.add(pair)
    assert not re.search(r'[你您我0-9]|火[一二三四五六七八九十]档', zh), pair
    assert not re.search(r'\b(you|your|we|our|my|i)\b|[0-9\u4e00-\u9fff]', en, re.I), pair
    assert 'task.' not in zh + en and 'target' not in en.lower(), pair
for entry in ENTRIES:
    order = entry["commission_id"]
    actual = {k for i, k in keys if i == order}
    catalog = {f["id"] for f in entry["facts"] if f["kind"] != "constraint"}
    scripts = {"task.lesson.boat", "task.lesson.amounts"} if order == 4 else set()
    assert actual <= catalog | scripts and scripts <= actual, (order, actual-catalog)
    required = {k for k in catalog if k.startswith(("task.fire.", "task.wind.", "task.water.", "task.bounds."))}
    assert required | {"task.purpose"} <= actual, (order, required-actual)
    assert not any("motive" in k for k in actual)
journal = BOOK.split("UForestAlchemy::TaskJournal() const", 1)[1].split("UForestAlchemy::Commissions()", 1)[0]
assert "CommissionNote(C.OrderIndex)" in journal and ".Wish" not in journal and "船帆" not in journal
assert "A->CommissionNote(Comm.OrderIndex)" in WORK and "Preview?ForestLanguage::Display(Comm.Wish)" in WORK
assert "Owner->OpenMajorGuide(false)" in (SRC / "ForestAlchemyUI.cpp").read_text()
assert "Book->ShowDailyMajors(false)" in BOOK and "Book->OpenTodayMajors()" in BOOK
calls = DIALOGUE.split("if(Context->bVerifiedReply)\n  {", 1)[1].split("R.bLastReplyFallback", 1)[0]
assert all(t in calls for t in ("VerifiedReply.DeliveredFacts", "!(Guide && Context->VerifiedReply.bFallback)",
    "ValidateDelivered(Context->AllowedFacts,Task)", "RememberCommissionFacts(Context->NpcId"))
assert "RememberCommissionFacts(R.NpcId,1" in DIALOGUE
for lesson in ("Boat", "Amounts", "Offer"):
    assert "Lesson==EStep::" + lesson in DIALOGUE

native = r'''
#include <algorithm>
#include <cassert>
#include <map>
#include <set>
#include <string>
#include <vector>
using TCHAR=char;
using int32=int;
using FName=std::string;
#define TEXT(x) x
#include "ForestCommissionNotes.h"
template<class T> struct TArray: std::vector<T>{
 using std::vector<T>::vector;
 void Reset(){this->clear();}
 bool IsEmpty() const{return this->empty();}
 bool Contains(const T& x) const{return std::find(this->begin(),this->end(),x)!=this->end();}
 void Add(const T& x){this->push_back(x);}
 void AddUnique(const T& x){if(!Contains(x))this->push_back(x);}
};
struct FString:std::string{
 using std::string::string;
 bool IsEmpty() const{return empty();}
 static FString Join(const TArray<FString>& Lines,const char* Separator){
  FString s;for(const auto& line:Lines){if(!s.empty())s+=Separator;s+=line;}return s;}
};
struct NoteRow{FString KnowledgeFingerprint;TArray<FName> Heard;};
struct Notes:std::map<int,NoteRow>{
 NoteRow& FindOrAdd(int n){return (*this)[n];}
 const NoteRow* Find(int n) const{auto it=find(n);return it==end()?nullptr:&it->second;}
};
struct Saved{Notes CommissionClues;};
namespace ForestLanguage{bool En=false;bool IsEnglish(){return En;}}
namespace AlchemyDialogueKnowledge{FString Rev="v1";FString Fingerprint(){return Rev;}}
struct UForestAlchemy{
 int Day=1;bool Broken=false,Complete=false;std::set<int> Accepted,Resolved;
 int GetDay()const{return Day;}
 int CommissionForNpc(FName name)const{return Day+(name=="natta"?0:name=="fawnia"?3:6);}
 bool IsNpcDisconnected(FName)const{return Broken;}
 bool IsCampaignCompleted()const{return Complete;}
 bool IsCommissionResolved(int n)const{return Resolved.count(n);}
 bool IsCommissionAccepted(int n)const{return Accepted.count(n)||Resolved.count(n);}
};
struct World{
 UForestAlchemy A;
 template<class T>T* GetSubsystem(){return &A;}
};
struct UForestNPCDialogueSubsystem{
 World W;Saved Data;Saved* Save=&Data;
 World* GetWorld()const{return const_cast<World*>(&W);}
 void RememberCommissionFacts(FName,int,int,const FString&,const TArray<FName>&);
 FString GetCommissionNote(int)const;
 bool CanShowFieldTitle(int)const;
};
'''
start = DIALOGUE.index("void UForestNPCDialogueSubsystem::RememberCommissionFacts")
native += DIALOGUE[start:DIALOGUE.index("FString UForestNPCDialogueSubsystem::GetEpilogueDisclosures", start)]
# Also exercise the actual final fallback selection. Stub only the two text classifiers.
gate = (ROOT / 'Plugins/DialogueMemoryTable/Source/DialogueMemoryTable/Private/AlchemyDialogueReplyGate.cpp').read_text()
fallback = gate[gate.index(" const bool Valid=!PurposeFallback.TrimStartAndEnd()"):gate.index("void UAlchemyDialogueReplyGate::Send()")]
native += r'''
namespace DialogueOutputLanguage {
 bool IsEnglishProse(const FString& t){return t=="English";}
 FString Fallback(int){return "retry";}
}
namespace AlchemyDialogueKnowledge {
 bool IsSafeReplyForPlayer(const FString& t, int){return t!="unsafe";}
}
namespace AlchemyPersonaPolicy {FString CleanReply(int,const FString&){return "retry";}}
struct TestGate {
 struct Key: FName{using FName::FName;bool IsNone() const{return empty();}};
 struct Line: FString{using FString::FString;const FString& TrimStartAndEnd()const{return *this;}};
 TArray<FName> AllowedFacts={"task.wind.a"}, Heard;
 int PlayerText=0,PersonaId=0;
 void Finish(bool ok,const FString& text,bool fallback,const TArray<FName>& facts){
  assert(ok && fallback && !text.empty());Heard=facts;
 }
 void Resolve(bool bEnglish,Line PurposeFallback,Key FallbackFact){
'''
native += fallback
native += r'''
};
int main(){
 TestGate G;
 G.Resolve(true,"English","task.wind.a");assert(G.Heard.size()==1);
 G.Resolve(true,"中文","task.wind.a");assert(G.Heard.empty());
 G.Resolve(false,"中文","task.wind.a");assert(G.Heard.size()==1);
 G.Resolve(false,"unsafe","task.wind.a");assert(G.Heard.empty());
 G.Resolve(false,"中文","task.wind.b");assert(G.Heard.empty());
 G.Resolve(false,"中文","");assert(G.Heard.empty());
 for(int id=1;id<=9;++id){
  UForestNPCDialogueSubsystem S;auto& Game=S.W.A;
  Game.Day=(id-1)%3+1;Game.Accepted.insert(id);
  auto& Note=S.Data.CommissionClues.FindOrAdd(id);
  Note.KnowledgeFingerprint=AlchemyDialogueKnowledge::Rev;
  assert(!S.CanShowFieldTitle(id));
  Note.Heard.Add("task.purpose");
  assert(S.CanShowFieldTitle(id)==(id!=4&&id!=8&&id!=9));
  if(id==4)Note.Heard.Add("task.wind.b");
  if(id==8)Note.Heard.Add("task.water.a");
  if(id==9)Note.Heard.Add("task.process.b");
  assert(S.CanShowFieldTitle(id));
  Note.KnowledgeFingerprint="obsolete";assert(!S.CanShowFieldTitle(id));
  Note.KnowledgeFingerprint=AlchemyDialogueKnowledge::Rev;
  ++Game.Day;assert(!S.CanShowFieldTitle(id));
 }
 UForestNPCDialogueSubsystem D;auto& A=D.W.A;
 auto say=[&](int day,int id,const TArray<FName>& facts){
  D.RememberCommissionFacts("fawnia",day,id,AlchemyDialogueKnowledge::Rev,facts);};
 say(1,4,{"task.purpose"});assert(D.GetCommissionNote(4).empty()&&!D.CanShowFieldTitle(4));
 A.Accepted.insert(4);assert(!D.CanShowFieldTitle(4));
 say(1,4,{"task.lesson.boat"});assert(D.CanShowFieldTitle(4));
 const auto initial=D.GetCommissionNote(4);
 assert(initial.find("过河")!=FString::npos&&initial.find("帆垂着")!=FString::npos);
 say(1,4,{"task.wind.a","task.wind.a","task.motive.a","person.history","task.invalid"});
 const auto load=D.GetCommissionNote(4);
 assert(load.find("行李")!=FString::npos&&load.find("鼓满")==FString::npos);
 assert(D.Data.CommissionClues.at(4).Heard.size()==3);
 say(1,4,{"task.wind.b","task.outcome.a"});auto full=D.GetCommissionNote(4);
 assert(full.find("鼓满")!=FString::npos&&full.find("鼓满")==full.rfind("鼓满"));
 assert(full.find("加热")==FString::npos&&full.find("干燥")==FString::npos);
 ForestLanguage::En=true;assert(D.GetCommissionNote(4).find("sail full")!=FString::npos);
 ForestLanguage::En=false;
 A.Accepted.insert(1);say(1,1,{"task.fire.a"});assert(D.GetCommissionNote(1).empty());
 A.Resolved.insert(4);assert(!D.CanShowFieldTitle(4));say(1,4,{"task.fire.a"});assert(D.GetCommissionNote(4)==full);
 A.Day=2;A.Accepted.insert(5);say(1,4,{"task.water.a"});say(1,5,{"task.fire.a"});
 assert(D.GetCommissionNote(5).empty()&&D.GetCommissionNote(4)==full);
 A.Broken=true;say(2,5,{"task.purpose"});assert(D.GetCommissionNote(5).empty());
 A.Broken=false;say(2,5,{"task.purpose"});assert(D.GetCommissionNote(5).find("药粉")!=FString::npos);
 AlchemyDialogueKnowledge::Rev="v2";assert(D.GetCommissionNote(5).empty());
 say(2,5,{"task.fire.a"});assert(D.GetCommissionNote(5).find("药粉")==FString::npos);
 A.Complete=true;say(2,5,{"task.purpose"});assert(D.Data.CommissionClues.at(5).Heard.size()==1);
 for(const auto& row:ForestCommissionNotes::Phrases){
  UForestNPCDialogueSubsystem E;auto& B=E.W.A;
  B.Day=1+(row.Order-1)%3;B.Accepted.insert(row.Order);
  E.RememberCommissionFacts(row.Order<4?"natta":row.Order<7?"fawnia":"forest_witch",
   B.Day,row.Order,"v2",{row.Key});
  ForestLanguage::En=false;assert(E.GetCommissionNote(row.Order)==row.Zh);
  ForestLanguage::En=true;assert(E.GetCommissionNote(row.Order)==row.En);
 }
}
'''
with tempfile.TemporaryDirectory(prefix="forest-notes-") as tmp:
    path = Path(tmp)
    (path / "notes.cpp").write_text(native)
    subprocess.run(["c++", "-std=c++17", "-fsanitize=address,undefined", "-I"+str(SRC),
                    str(path / "notes.cpp"), "-o", str(path / "notes")], check=True)
    subprocess.run([str(path / "notes")], check=True)
print(f"PASS: {len(ROWS)} bilingual mappings across nine commissions, visibility, incremental clues, day isolation and lifecycle")

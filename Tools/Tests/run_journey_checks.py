"""Run settlement through the native day, world, ending and gallery methods offline.

Receipts and reviewed epilogue text are fixtures. Engine objects, RAM and disk I/O are
test doubles. No gameplay UI, HTTP, player slots or UE installation are required.
"""
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / "Source/demo3_UE58"
PLUGIN = ROOT / "Plugins/DialogueMemoryTable/Source/DialogueMemoryTable"


def extract(source, signature):
    """Extract a production method, including its original return type."""
    pos = source.index(signature + "(")
    start = source.rfind("\n", 0, pos) + 1
    i = source.index("{", pos) + 1
    depth = 1
    while depth:
        depth += (source[i] == "{") - (source[i] == "}")
        i += 1
    return source[start:i] + "\n"


def production():
    alchemy = (SRC / "ForestAlchemy.cpp").read_text()
    daily = (PLUGIN / "Private/DailyMushroomSubsystem.cpp").read_text()
    outcome = (SRC / "ForestWorldOutcome.cpp").read_text()
    gallery = (SRC / "ForestEndingArchive.cpp").read_text()
    epilogue = (SRC / "ForestEpilogue.cpp").read_text()
    ending = (SRC / "ForestEnding.cpp").read_text()
    gate = alchemy.split("DayCompletionGate.BindWeakLambda(this,", 1)[1].splitlines()[0].removesuffix(");")
    # Run the real request setup, callback guards and watchdog. Stand in only
    # for the source generator, network and story review that follow the guards.
    start = extract(epilogue, "UForestAlchemy::StartEpilogue")
    handle = extract(epilogue, "UForestAlchemy::HandleEpilogue")
    tick = extract(alchemy, "UForestAlchemy::Tick")
    return "".join([
        "void UForestAlchemy::BindGate(){World.Daily.DayCompletionGate.fn=" + gate + ";}\n",
        extract(daily, "UDailyMushroomSubsystem::ConfirmSynthesisForDay"),
        "namespace ForestOutcome {\n", extract(outcome, "FName Canonical"),
        extract(outcome, "FName PersonaForCommission"), "}\n",
        *(extract(alchemy, "UForestAlchemy::" + name) for name in (
            "GetDay", "IsCampaignCompleted", "IsCommissionResolved", "IsDayResolved",
            "PendingResult", "FinishResult", "RequiredCommissions", "IsNpcDisconnected",
            "AllLinesDisconnectedAfter", "PrepareWorldForDay", "CompleteDay", "CompletedEpilogues"
        )),
        extract(ending, "ForestEnding::Calculate"),
        extract(epilogue, "UForestAlchemy::EpilogueText"),
        start[:start.index("auto* AI=")],
        start[start.index("auto* C=NewObject<"):start.index("C->ReceiptId=")], "}\n",
        handle[:handle.index("if(C->EpilogueEditBegin")], "++AcceptedCallbacks; }\n",
        "void UForestAlchemy::Poll(){\n",
        tick[tick.index("if(EpilogueRequest"):tick.index("if(IsCampaignCompleted() && !bEpilogueAttempted")],
        "}\n",
        gallery[gallery.index("namespace{"):gallery.index("void UForestEndingArchive::Initialize")],
        extract(gallery, "UForestEndingArchive::Capture"),
    ])


HOST = r'''
#include "AlchemyCampaignPolicy.h"
#include "ForestArchivePolicy.h"
#include "ForestOutcomePolicy.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <functional>
#include <deque>
#include <map>
#include <string>
#include <vector>
#define TEXT(s) s
using int32=int;
using TCHAR=char;
#define MoveTemp std::move
namespace FMath {int Clamp(int x,int lo,int hi){return std::clamp(x,lo,hi);}}
struct FString : std::string {
    using std::string::string;
    FString(const std::string& s):std::string(s){}
    bool IsEmpty()const{return empty();}
    const char* operator*()const{return c_str();}
    const FString& ToString()const{return *this;}
    void Reset(){clear();}
    FString TrimStartAndEnd()const{return find_first_not_of(" \n\r\t")==npos ? FString{} : *this;}
    template<class... T> static FString Printf(const char* fmt,T... args){
        char buf[512]; std::snprintf(buf,sizeof(buf),fmt,args...);return buf;
    }
};
FString operator+(const FString& a,const char* b){return std::string(a)+b;}
using FName=FString;
const FName NAME_None{};
template<class T> struct TArray : std::vector<T> {
    using std::vector<T>::vector;
    void Reset(){this->clear();}
    void Add(const T& x){this->push_back(x);}
    int Num()const{return int(this->size());}
    bool IsEmpty()const{return this->empty();}
    bool IsValidIndex(int i)const{return i>=0 && i<Num();}
    T& Last(){return this->back();}
    template<class F> T* FindByPredicate(F f){for(auto& item:*this)if(f(item))return &item;return nullptr;}
    template<class F> const T* FindByPredicate(F f)const{for(auto& item:*this)if(f(item))return &item;return nullptr;}
    template<class F> bool ContainsByPredicate(F f)const{return FindByPredicate(f)!=nullptr;}
};
#include "ForestEnding.h"
namespace ForestLanguage {
    bool English=false;
    bool IsEnglish(){return English;}
    FString Pick(const char* zh,const char* en){return English?en:zh;}
}
struct FForestBrewRecord {
    int Day,CommissionId;
    FString ReceiptId;
    struct {bool bValid=true;FString Verdict="fixture";} Result;
    struct {
        int Revision=1,Grade=0,NextState=0;
        bool bDisconnected=false;
        FString Persona,Region,Visual="disturbed",TaskFact="fixture";
        float AvailabilityA=1,AvailabilityB=1;
    } WorldOutcome;
};
struct FForestZoneState {
    float ResourceAvailabilityScale;
    bool bHideUnavailableResources,bHarvestEnabled;
    FName StateId,MapStateId,NpcStateId;
    FString SourceReceiptId;
};
struct UForestWorldZones {
    bool Fail=false;
    std::map<std::pair<int,FName>,FForestZoneState> Writes;
    bool SetZoneState(FName id,const FForestZoneState& s,int d){
        assert(d>=2 && d<=3);
        if(Fail)return false;
        Writes[{d,id}]=s;return true;
    }
};
struct UDailyMushroomSubsystem {
    struct {int CurrentDay=1,LastConfirmedSynthesisDay=0;bool bCampaignCompleted=false;} Data,*Save=&Data;
    struct {
        std::function<bool(int)> fn;
        bool IsBound()const{return bool(fn);}
        bool Execute(int day){return fn(day);}
    } DayCompletionGate;
    int CurrentDay=1,Writes=0;
    bool Fail=false;
    bool Persist(){++Writes;Save->CurrentDay=CurrentDay;return !Fail;}
    int GetCurrentDay()const{return CurrentDay;}
    bool IsCampaignCompleted()const{return Save->bCampaignCompleted;}
    bool ConfirmSynthesisForDay(int,bool);
};
struct UDialogueSessionStorage {FString RunId(){return "run";}};
struct Environment {
    UDailyMushroomSubsystem Daily;
    UDialogueSessionStorage Session;
    UForestWorldZones Zones;
    Environment* GetGameInstance(){return this;}
    template<class T>T* GetSubsystem();
};
template<> auto Environment::GetSubsystem<UDailyMushroomSubsystem>()->UDailyMushroomSubsystem*{return &Daily;}
template<> auto Environment::GetSubsystem<UDialogueSessionStorage>()->UDialogueSessionStorage*{return &Session;}
template<> auto Environment::GetSubsystem<UForestWorldZones>()->UForestWorldZones*{return &Zones;}
namespace FPlatformTime {double Now=0; double Seconds(){return Now;}}
struct UForestAlchemy;
struct UForestConsequenceRequest {
    struct {
        UForestAlchemy* Value=nullptr;
        void operator=(UForestAlchemy* p){Value=p;}
        void Reset(){Value=nullptr;}
    } Owner;
    bool bEpilogue=false,bEnglishEpilogue=false;
    int EpilogueIndex=-1;
};
struct UForestAlchemy {
    std::deque<UForestConsequenceRequest> Requests;
    template<class T>T* NewObject(UForestAlchemy*){return &Requests.emplace_back();}
    UForestConsequenceRequest* EpilogueRequest=nullptr;
    bool bEpilogueAttempted=false;
    double EpilogueStarted=0;
    int AcceptedCallbacks=0,Refreshes=0;
    void StartEpilogue();
    void HandleEpilogue(UForestConsequenceRequest*,bool,const FString&);
    void Poll();
    mutable Environment World;
    Environment* GetWorld()const{return &World;}
    struct {
        int PendingAdvanceFromDay=0;
        FString PendingResultId;
        TArray<FForestBrewRecord> Brews;
        TArray<FString> Chinese,English;
        TArray<FString>& EpiloguesFor(bool en){return en?English:Chinese;}
    } Data,*Save=&Data;
    FString Status;
    TArray<int> Sequence;
    bool bNarrativePending=false;
    int CommissionId=0,FailWrite=0,Synced=1;
    bool Persist(){return !FailWrite || --FailWrite!=0;}
    bool CanStartBrewing()const{return false;}
    bool IsWorkbenchOpen()const{return true;}
    void RefreshUI(){++Refreshes;}
    void Tell(FString){}
    void CloseWorkbench(){}
    void SyncDay(){Synced=GetDay();}
    void BindGate();
    int GetDay()const;
    bool IsCampaignCompleted()const;
    bool IsCommissionResolved(int)const;
    bool IsDayResolved(int)const;
    const FForestBrewRecord* PendingResult()const;
    void FinishResult();
    TArray<int> RequiredCommissions(int)const;
    bool IsNpcDisconnected(FName,int)const;
    bool AllLinesDisconnectedAfter(int)const;
    bool PrepareWorldForDay(int);
    bool CompleteDay(int);
    TArray<FString> CompletedEpilogues(bool)const;
    FString EpilogueText(int)const;
};
struct FDateTime {static int UtcNow(){return 1;}};
struct FForestEndingSnapshot {
    FString RunId;int CompletedUtc=0,FinalDay=0;
    TArray<FString> Chinese,English;
};
struct GallerySave {TArray<FForestEndingSnapshot> Endings;};
namespace UGameplayStatics {
    bool Fail=false;int Writes=0;
    bool SaveGameToSlot(GallerySave*,const TCHAR*,int){++Writes;return !Fail;}
}
struct UForestEndingArchive {
    Environment* Instance;
    Environment* GetGameInstance(){return Instance;}
    GallerySave Data,*Gallery=&Data;
    FString LastAttempt,Status;
    bool Readable=true;
    bool Capture(UForestAlchemy*,bool=false);
};
'''

TESTS = r'''
void checkGallery(UForestAlchemy& A){
    using namespace UGameplayStatics;
    UForestEndingArchive G{&A.World};
    Writes=0;
    auto& S=A.Data;
    S.Chinese={"natta","fawnia","morganna"};
    assert(!G.Capture(&A) && !Writes);
    S.Chinese.Add(" \t ");
    assert(!G.Capture(&A) && !Writes);
    S.Chinese.Last()="forest";
    S.PendingResultId=S.Brews.Last().ReceiptId;
    assert(!G.Capture(&A) && !Writes);
    S.PendingResultId.Reset();
    Fail=true;
    assert(!G.Capture(&A) && G.Data.Endings.IsEmpty() && Writes==1);
    Fail=false;
    assert(!G.Capture(&A) && Writes==1);
    assert(G.Capture(&A,true) && Writes==2);
    const TArray<FString> Pages={"forest","natta","fawnia","morganna"};
    assert(G.Data.Endings.Last().FinalDay==A.GetDay() && G.Data.Endings.Last().Chinese==Pages);
    for(int p=0;p<4;++p)assert(A.EpilogueText(p)==Pages[p]);
    S.Chinese[0]="changed";
    S.English={"N","F","M"};
    assert(G.Capture(&A) && Writes==2);
    S.English.Add("W");
    assert(G.Capture(&A) && Writes==3 && G.Data.Endings.Num()==1);
    assert(G.Data.Endings.Last().Chinese==Pages && G.Data.Endings.Last().English[0]=="W");
    assert(G.Capture(&A,true) && Writes==3);
}

void journey(int pattern,const int* order,bool faults){
    UForestAlchemy A;
    A.BindGate();
    auto& S=A.Data;
    auto& Daily=A.World.Daily;
    auto& Zones=A.World.Zones;
    int end[3]={pattern%4,(pattern/4)%4,(pattern/16)%4}; // 0 = still active after day 3
    int last=3;
    if(end[0] && end[1] && end[2])last=std::max({end[0],end[1],end[2]});
    int deliveries=0;
    for(int d=1;d<=last;++d){
        assert(A.GetDay()==d && !A.IsCampaignCompleted() && A.Synced==d);
        assert(!Daily.ConfirmSynthesisForDay(d,true) && !A.IsDayResolved(d));
        const auto required=A.RequiredCommissions(d);
        int remaining=0;
        for(int who=0;who<3;++who)if(!end[who] || d<=end[who])++remaining;
        assert(remaining && required.Num()==remaining);
        for(int k=0;k<3;++k){
            const int who=order[k],id=3*who+d;
            if(end[who] && end[who]<d)continue;
            FForestBrewRecord R{d,id,std::to_string(id)};
            auto& O=R.WorldOutcome;
            O.Persona=ForestOutcome::PersonaForCommission(id);
            O.Region=O.Persona;
            O.bDisconnected=end[who]==d;
            O.Grade=O.bDisconnected?4:0;
            O.NextState=O.bDisconnected?3:0;
            S.Brews.Add(R);
            S.PendingResultId=R.ReceiptId;
            ++deliveries;
            --remaining;
            assert(A.IsDayResolved(d)==!remaining && A.RequiredCommissions(d)==required);
            A.bNarrativePending=true;
            A.FinishResult();
            assert(A.PendingResult() && A.GetDay()==d && !A.IsCampaignCompleted());
            A.bNarrativePending=false;
            if(faults){
                A.FailWrite=1;
                A.FinishResult();
                assert(A.PendingResult() && A.GetDay()==d && !A.IsCampaignCompleted());
                if(!remaining){
                    if(d<last){
                        Zones.Fail=true;
                        A.FinishResult();
                        assert(A.PendingResult() && A.GetDay()==d);
                        Zones.Fail=false;
                    }
                    Daily.Fail=true;
                    A.FinishResult();
                    assert(A.PendingResult() && A.GetDay()==d && !A.IsCampaignCompleted());
                    assert(Daily.Data.CurrentDay==d && Daily.Data.LastConfirmedSynthesisDay==d-1);
                    Daily.Fail=false;
                    A.FailWrite=2;
                    A.FinishResult();
                    assert(A.PendingResult() && Daily.Data.LastConfirmedSynthesisDay==d);
                }
            }
            A.FinishResult();
            assert(!A.PendingResult() && !S.PendingAdvanceFromDay && S.Brews.Num()==deliveries);
            if(remaining)assert(A.GetDay()==d && !A.IsCampaignCompleted());
        }
        assert(A.GetDay()==std::min(d+1,last) && A.IsCampaignCompleted()==(d==last));
        const auto writes=Daily.Writes;
        for(int old=1;old<=d;++old)for(bool terminal:{false,true}){
            assert(Daily.ConfirmSynthesisForDay(old,terminal));
            assert(A.GetDay()==std::min(d+1,last) && A.IsCampaignCompleted()==(d==last));
            assert(Daily.Writes==writes);
        }
        assert(Zones.Writes.size()==6u*std::min(d,last-1));
        if(d<last)for(int who=0;who<3;++who){
            const int latest=3*who+((end[who] && end[who]<d)?end[who]:d);
            for(auto suffix:{"_gather_a","_gather_b"}){
                const auto& zone=Zones.Writes.at({d+1,ForestOutcome::PersonaForCommission(latest)+suffix});
                assert(zone.SourceReceiptId==std::to_string(latest));
                assert((zone.NpcStateId=="disconnected")==bool(end[who] && end[who]<=d));
            }
        }
    }
    assert(A.RequiredCommissions(4).IsEmpty() && !Daily.ConfirmSynthesisForDay(4,true));
    const auto report=ForestEnding::Calculate(S.Brews,A.GetDay());
    assert(report.Early==(last<3) && report.Completed+report.Deviated==deliveries);
    for(int i=0;i<3;++i){
        const auto& summary=report.People[i].Summary;
        assert(summary.Unknown==0 && summary.TerminatedDay==end[i]);
        assert(summary.Recorded==(end[i]?end[i]:3));
    }
    checkGallery(A);
}
void checkSwitch(bool fromEnglish,int done,int other,int trigger){
    UForestAlchemy A;
    A.World.Daily.Data.bCampaignCompleted=true;
    ForestLanguage::English=fromEnglish;
    auto& original=A.Data.EpiloguesFor(fromEnglish);
    auto& second=A.Data.EpiloguesFor(!fromEnglish);
    original.assign(done,"saved");
    second.assign(other,"other");
    FPlatformTime::Now=100;
    A.StartEpilogue();
    auto* first=A.EpilogueRequest;
    assert(first && first->EpilogueIndex==done && first->bEnglishEpilogue==fromEnglish);
    ForestLanguage::English=!fromEnglish;
    if(trigger==0)A.HandleEpilogue(first,true,"late response");
    else if(trigger==1)A.HandleEpilogue(first,false,"failed");
    else A.Poll(); // No response yet. Returning from the menu must expose retry.
    assert(!A.EpilogueRequest && !first->Owner.Value && A.Refreshes==1 && !A.AcceptedCallbacks);
    A.StartEpilogue();
    auto* next=A.EpilogueRequest;
    assert((other==4 && !next) || (next && next->EpilogueIndex==other && next!=first));
    A.HandleEpilogue(first,false,"stale failure");
    assert(A.EpilogueRequest==next && A.Refreshes==1);
    ForestLanguage::English=fromEnglish;
    A.Poll();
    assert(!A.EpilogueRequest);
    A.StartEpilogue();
    auto* retry=A.EpilogueRequest;
    assert(retry && retry->EpilogueIndex==done && retry->bEnglishEpilogue==fromEnglish);
    A.HandleEpilogue(first,true,"late response to the same chapter");
    assert(A.EpilogueRequest==retry && !A.AcceptedCallbacks);
    FPlatformTime::Now=139;
    A.Poll();
    assert(A.EpilogueRequest==retry);
    FPlatformTime::Now=141;
    A.Poll();
    assert(!A.EpilogueRequest && !retry->Owner.Value);
    A.StartEpilogue();
    auto* fresh=A.EpilogueRequest;
    A.HandleEpilogue(retry,true,"after timeout");
    assert(fresh && A.EpilogueRequest==fresh && !A.AcceptedCallbacks);
    A.HandleEpilogue(fresh,true,"new response");
    assert(A.AcceptedCallbacks==1 && original==TArray<FString>(done,"saved") && second==TArray<FString>(other,"other"));
    original.Add("advance");
    A.HandleEpilogue(fresh,true,"wrong chapter");
    assert(!A.EpilogueRequest && A.AcceptedCallbacks==1);
}
int main(){
    int order[]={0,1,2},cases=0;
    do{
        for(int pattern=0;pattern<64;++pattern)for(bool faults:{false,true}){
            journey(pattern,order,faults);++cases;
        }
    }while(std::next_permutation(order,order+3));
    std::printf("PASS %d journeys: 64 disconnect patterns x 6 delivery orders x normal/retry, ending and bilingual gallery\n",cases);
    int switches=0;
    for(bool english:{false,true})for(int done=0;done<4;++done)
        for(int other=0;other<=4;++other)for(int trigger=0;trigger<3;++trigger){
            checkSwitch(english,done,other,trigger);++switches;
        }
    std::printf("PASS %d epilogue switches: both directions, resume, stale callbacks, timeout and retry\n",switches);
}
'''


def main():
    with tempfile.TemporaryDirectory(prefix="forest-journey-") as tmp:
        folder = Path(tmp)
        (folder / "CoreMinimal.h").write_text("#pragma once\n")
        source = folder / "journey.cpp"
        source.write_text(HOST + production() + TESTS)
        binary = folder / "journey"
        subprocess.run([
            "c++", "-std=c++17", "-fsanitize=address,undefined", "-I" + str(folder),
            "-I" + str(SRC), "-I" + str(PLUGIN / "Public"), str(source), "-o", str(binary)
        ], check=True)
        subprocess.run([str(binary)], check=True)


if __name__ == "__main__":
    main()

"""Exercise the production brewing transaction and day change in an offline C++ host.

Run beside run_journey_checks.py, or supply the project root as the first argument.
The editor's viewport, reflected Backpack property, item ledger, scoring/config,
randomness, prompt generation and persistence are fixtures. No UE, AI or save files.
"""
import importlib.util
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else Path(__file__).resolve().parents[2]
spec = importlib.util.spec_from_file_location("journey", ROOT / "Tools/Tests/run_journey_checks.py")
journey = importlib.util.module_from_spec(spec)
sys.dont_write_bytecode = True
spec.loader.exec_module(journey)

# Reuse the journey runner's standalone engine types and real settlement methods.
# Extend the type declarations only. Do not edit extracted production functions.
TYPES = r'''
#include "ForestDayClock.h"
#include "ForestOpeningPolicy.h"
constexpr int INDEX_NONE = -1;
using uint32 = unsigned;
struct FGuid {
    static FString NewGuid(){static int id;return std::to_string(++id);}
};
namespace FCrc {uint32 StrCrc32(const char*){return 100;}}
uint32 HashCombine(uint32 a,uint32 b){return a+b;}
struct FRandomStream {
    FRandomStream(int){}
    int RandRange(int lo,int hi)const{assert(lo<=hi);return lo;} // force the pool to skip spent cards
};
struct UForestAlchemyRules {
    int MaxDailyDraws=3;
    TArray<FString> RequiredBottleTags,AllowedMajorIds;
};
template<class T> const T* GetDefault(){static T v;return &v;}
struct AActor {bool ActorHasTag(FName){return true;}};
struct FBottle {
    struct {AActor* Value;AActor* Get()const{return Value;}} Actor;
    FString Key;
    bool Claimed=false;
};
struct Bag {
    struct Entry {FString Key;int Value;};
    TArray<Entry> rows;
    auto begin()const{return rows.begin();}
    auto end()const{return rows.end();}
    int& FindOrAdd(const FString& key){
        for(auto& p:rows)if(p.Key==key)return p.Value;
        rows.Add({key,0});return rows.Last().Value;
    }
    int FindRef(const FString& key)const{for(auto& p:rows)if(p.Key==key)return p.Value;return 0;}
};
enum class EAlchemyCardType {Pip,Transform};
struct FAlchemyCardSequenceItem {
    FString CardId;
    EAlchemyCardType Type=EAlchemyCardType::Pip;
    int Cost=0,BracketLength=0,Element=0,PipValue=0;
};
struct FAlchemyCardDefinition {
    FString Id,Name,Description;
    EAlchemyCardType Type=EAlchemyCardType::Transform;
    int Cost=0,BracketLength=0,Element=0,PipValue=0;
};
struct FForestMagicItem {FString Id,Name,Description;int Element=0,PipValue=0;};
struct FForestBrewChoice {FString Key,Name,Description;FAlchemyCardSequenceItem Card;};
struct FForestDailyMajor {FString InstanceId,CardId,SourceBottle;int Day=0;};
struct FAlchemyCommissionDefinition {
    int OrderIndex,CustomerOrderIndex,SlotCount;
    FString CharacterId="blacksmith",Customer="client",Wish="wish",SensoryPrompt="prompt";
};
struct FDialoguePersonaProfile {FString SecretPast="past";};
struct FAlchemyEvaluationResult {bool bValid=true;FString Verdict="fixture";};
struct UForestDayCycle {
    ForestDay::FClock Clock;
    bool IsBrewingTime(int d)const{return Clock.IsBrewingTime(d);}
};
struct UForestHarvestMagic {
    FForestMagicItem Ingredient={"id-A","red","sample",1,3};
    bool FindItem(FString key,FForestMagicItem& item)const{
        if(key!="red")return false;
        item=Ingredient;return true;
    }
};
struct UForestNPCDialogueSubsystem {FString GetCompactMemoryJson(FName){return "{}";}};
struct UAlchemyGameplaySubsystem {
    bool ProfileOK=true;
    bool GetPersonaProfile(FName,FDialoguePersonaProfile&)const{return ProfileOK;}
    TArray<FAlchemyCardDefinition> GetMajorCards()const{return {{"0"},{"II"},{"III"},{"IV"}};}
    TArray<FAlchemyCardDefinition> GetCourtCards()const{return {};}
    TArray<FAlchemyCommissionDefinition> GetCommissions()const{
        TArray<FAlchemyCommissionDefinition> all;
        for(int i=1;i<=9;++i){int d=1+(i-1)%3;all.Add({i,d,d+3});}
        return all;
    }
    bool GetCommission(int id,FAlchemyCommissionDefinition& out)const{
        if(id<1 || id>9)return false;out=GetCommissions()[id-1];return true;
    }
    bool EvaluateAlchemySequence(int,const TArray<FAlchemyCardSequenceItem>& cards,FAlchemyEvaluationResult& out)const{
        out.bValid=!cards.IsEmpty();return true;
    }
};
struct FForestMajorGuide {FString HowToUse;};
namespace ForestAlchemyGuide {
    FString Name(FName id,FString){return id;}
    bool Major(UAlchemyGameplaySubsystem*,FName,FForestMajorGuide&){return false;}
}
namespace ForestOutcome {
    FName PersonaForCommission(int);
    bool RulesOK=true,OutcomeOK=true;
    bool Ready(FString&){return RulesOK;}
    bool Rate(FAlchemyEvaluationResult&,int&){return true;}
    template<class T> bool Build(int id,FAlchemyEvaluationResult&,int,T& out){
        out.Region=out.Persona=PersonaForCommission(id);return OutcomeOK;
    }
}
namespace ForestNarrativePrompt {
    template<class T> FString Build(UAlchemyGameplaySubsystem*,T&,FString,FString,const TArray<FForestMagicItem>& items){
        return FString::Printf("ingredients=%d",items.Num());
    }
}
'''

WORLD = r'''
template<> auto Environment::GetSubsystem<UForestDayCycle>()->UForestDayCycle*{return &Clock;}
template<> auto Environment::GetSubsystem<UForestHarvestMagic>()->UForestHarvestMagic*{return &Harvest;}
template<> auto Environment::GetSubsystem<UAlchemyGameplaySubsystem>()->UAlchemyGameplaySubsystem*{return &Gameplay;}
template<> auto Environment::GetSubsystem<UForestNPCDialogueSubsystem>()->UForestNPCDialogueSubsystem*{return nullptr;}
'''

METHODS = r'''
    int SelectedSlot=INDEX_NONE,ToastUntil=0,Published=0;
    bool Open=true,bConfirming=false,bNeedsCabinSpawn=false,bCabinSpawnReady=false,Writable=true;
    struct {void Reset(int){}} CabinPresence;
    struct {void Reset(){}} Focus;
    TArray<FBottle> Bottles;
    AActor* Focused=nullptr;
    AActor* FindFocus(){return Focused;}
    void ApplyBottleState(FBottle& b,bool v){b.Claimed=v;}
    bool HasOpeningProgress(FString){return false;}
    void SaveOpeningProgress(FString){}
    void OpenMajorDrawReveal(const FAlchemyCardDefinition&){}
    void CloseMajorDrawReveal(){}
    bool IsWorkbenchOpen()const{return Open;}
    void CloseWorkbench(){Open=false;}
    Bag Backpack;
    Bag ReadBag()const{return Backpack;}
    bool WriteBag(const Bag& bag){
        if(!Writable)return false;
        Backpack.rows.Reset();
        for(auto& row:bag)if(row.Value>0)Backpack.rows.Add(row);
        return true;
    }
    void GenerateConsequence(){++Published;}
    FString OutcomeMemory(FName){return "{}";}
    int PreviousRegionState(FName,int)const;
    bool CanStartBrewing()const;
    bool SyncDay();
    bool IsCommissionAccepted(int)const;
    bool CurrentCommission(FAlchemyCommissionDefinition&)const;
    TArray<FAlchemyCommissionDefinition> Commissions()const;
    void ChooseCommission(int);
    bool TakeBottle(AActor*);
    TArray<FForestDailyMajor> GetTodayMajors()const;
    int GetTodayDrawCount()const;
    int GetMaxDailyDraws()const;
    bool HasDiscoveredMajor(FName)const;
    bool GetMajorDefinition(FName,FAlchemyCardDefinition&)const;
    TArray<FForestBrewChoice> Choices()const;
    void AddChoice(const FForestBrewChoice&);
    void ClearSequence();
    void RemoveSlot();
    bool Evaluate(FAlchemyEvaluationResult&)const;
    void ConfirmBrew();
'''


def host():
    # Explicit anchors make a change to the shared fixture fail visibly.
    text = journey.HOST
    def change(old, new):
        nonlocal text
        assert text.count(old) == 1, old
        text = text.replace(old, new)
    change('namespace FMath {', 'namespace FMath {int Max(int a,int b){return std::max(a,b);}')
    change('using std::string::string;', '''using std::string::string;
    bool StartsWith(const FString& s)const{return rfind(s,0)==0;}
    FString Mid(int offset)const{return substr(offset);}''')
    change('using std::vector<T>::vector;', '''using std::vector<T>::vector;
    bool Contains(const T& x)const{return std::find(this->begin(),this->end(),x)!=this->end();}
    void Pop(){this->pop_back();}
    void RemoveAt(int i){this->erase(this->begin()+i);}
    void Remove(const T& x){RemoveAll([&](const auto& e){return x==e;});}
    template<class F> void RemoveAll(F f){this->erase(std::remove_if(this->begin(),this->end(),f),this->end());}
    template<class F> void Sort(F f){std::sort(this->begin(),this->end(),f);}''')
    change('struct FForestBrewRecord {', TYPES + '''struct FForestBrewRecord {
    FString Customer,ConsequencePrompt;
    TArray<FAlchemyCardSequenceItem> Sequence;''')
    change('struct {bool bValid=true;FString Verdict="fixture";} Result;', 'FAlchemyEvaluationResult Result;')
    change('struct Environment {', '''struct Environment {
    UForestDayCycle Clock;
    UForestHarvestMagic Harvest;
    UAlchemyGameplaySubsystem Gameplay;''')
    change('struct UForestAlchemy;', WORLD + 'struct UForestAlchemy;')
    change('int PendingAdvanceFromDay=0;', '''int PendingAdvanceFromDay=0,Day=0,Seed=0;
        TArray<int> AcceptedCommissions;
        TArray<FString> ClaimedBottles,DiscoveredMajorIds;
        TArray<FForestDailyMajor> Majors;''')
    change('TArray<int> Sequence;', 'TArray<FForestBrewChoice> Sequence;')
    change('bool CanStartBrewing()const{return false;}', METHODS)
    change('bool IsWorkbenchOpen()const{return true;}', '')
    change('void CloseWorkbench(){}', '')
    change('void SyncDay(){Synced=GetDay();}', '')
    return text


def production():
    alchemy = (journey.SRC / 'ForestAlchemy.cpp').read_text()
    methods = ('PreviousRegionState CanStartBrewing SyncDay IsCommissionAccepted CurrentCommission '
               'Commissions ChooseCommission TakeBottle GetTodayMajors GetTodayDrawCount GetMaxDailyDraws '
               'HasDiscoveredMajor GetMajorDefinition Choices AddChoice ClearSequence RemoveSlot '
               'Evaluate ConfirmBrew').split()
    return journey.production() + '\nnamespace ForestAlchemy {\n' + journey.extract(
        alchemy, 'FAlchemyCardSequenceItem AsSequence') + '}\n' + ''.join(
            journey.extract(alchemy, 'UForestAlchemy::' + method) for method in methods)

TESTS = r'''
FForestBrewChoice findChoice(const UForestAlchemy& A,bool major){
    auto choices=A.Choices();
    auto* found=choices.FindByPredicate([&](const auto& c){
        return c.Key.StartsWith(major?"major:":"pip:");
    });
    assert(found);return *found;
}

void run(int fault){
    UForestAlchemy A;
    A.BindGate();
    auto& S=A.Data;
    auto& Clock=A.World.Clock.Clock;
    AActor bottles[4];
    for(int i=0;i<4;i++)A.Bottles.Add({{bottles+i},std::to_string(i)});
    auto draw=[&](int i){A.Focused=bottles+i;return A.TakeBottle(A.Focused);};
    assert(A.SyncDay() && S.Day==1);
    A.Backpack.FindOrAdd("unrelated")=7;
    int delivered=0;
    for(int day=1;day<=3;day++){
        assert(A.GetDay()==day && S.Day==day && !A.IsCampaignCompleted());
        assert(A.GetTodayDrawCount()==0 && A.GetTodayMajors().IsEmpty());
        for(auto& b:A.Bottles)assert(!b.Claimed);
        const auto required=A.RequiredCommissions(day);
        assert(required.Num()==3);
        for(auto id:required)S.AcceptedCommissions.Add(id);
        Clock.Update(day,1,0);
        Clock.Update(day,0,1);
        if(fault==1){
            A.FailWrite=1;
            assert(!draw(0) && !A.Bottles[0].Claimed && S.Majors.IsEmpty() && S.ClaimedBottles.IsEmpty());
        }
        assert(draw(0) && !draw(0) && A.GetTodayDrawCount()==1);
        const FString first=S.Majors[0].CardId;
        assert(A.HasDiscoveredMajor(first));
        A.Backpack.FindOrAdd("red")=4;
        int left=4;
        for(int k=0;k<3;k++){
            const auto id=required[k];
            A.Open=true;
            A.ChooseCommission(id);
            auto pip=findChoice(A,false);
            A.AddChoice(pip);
            if(k==0){
                auto major=findChoice(A,true);
                A.AddChoice(major);
                A.AddChoice(major);
                assert(A.Sequence.Num()==2); // a daily card cannot be queued twice
                A.RemoveSlot();
                assert(A.Sequence.Num()==1 && S.Majors.Num()==1);
                A.AddChoice(major);
                assert(!A.CanStartBrewing());
                A.ConfirmBrew();
                assert(!A.bConfirming && !A.PendingResult());
                Clock.Update(day,0,1+ForestDay::Moonlight);
                assert(A.CanStartBrewing());
                A.Open=false;
                A.ConfirmBrew();
                assert(!A.bConfirming && !A.PendingResult());
                A.Open=true;
            }else if(k==1)A.AddChoice(pip);
            else {
                A.AddChoice(pip);
                assert(A.Sequence.Num()==1); // one unit left
            }
            const auto queued=A.Sequence.Num();
            const auto before=S.Majors.Num();
            const auto claims=S.ClaimedBottles.Num();
            const auto clean=[&](){
                assert(A.Backpack.FindRef("red")==left && A.Backpack.FindRef("unrelated")==7);
                assert(S.Majors.Num()==before && S.ClaimedBottles.Num()==claims);
                assert(!A.PendingResult() && A.Sequence.Num()==queued);
                assert(S.Brews.Num()==delivered && A.Published==delivered);
            };
            clean();
            A.ConfirmBrew();
            assert(A.bConfirming);clean();
            if(fault && k==0){
                const auto keep=S.Majors;
                switch(fault){
                    case 1:A.FailWrite=1;break;
                    case 2:A.Writable=false;break;
                    case 3:A.World.Harvest.Ingredient.Id="changed";break;
                    case 4:A.World.Harvest.Ingredient.PipValue++;break;
                    case 5:A.World.Harvest.Ingredient.Element++;break;
                    case 6:A.Backpack.FindOrAdd("red")=0;break;
                    case 7:S.Majors.Reset();break;
                    case 8:A.World.Gameplay.ProfileOK=false;break;
                    case 9:ForestOutcome::RulesOK=false;break;
                    case 10:ForestOutcome::OutcomeOK=false;break;
                }
                A.ConfirmBrew();
                if(fault==6){assert(A.Backpack.FindRef("red")==0);A.Backpack.FindOrAdd("red")=left;}
                if(fault==7){assert(S.Majors.IsEmpty());S.Majors=keep;}
                A.World.Harvest.Ingredient={"id-A","red","sample",1,3};
                A.Writable=true;A.World.Gameplay.ProfileOK=true;
                ForestOutcome::RulesOK=ForestOutcome::OutcomeOK=true;
                clean();
                assert(S.Majors[0].InstanceId==keep[0].InstanceId);
                // Clear the draft and retry the same cards after fixing the cause.
                auto draft=A.Sequence;
                A.ClearSequence();
                for(auto& choice:draft)A.AddChoice(choice);
                A.ConfirmBrew();assert(A.bConfirming);clean();
            }
            A.ConfirmBrew();
            const int units=k==1?2:1;
            left-=units;delivered++;
            auto* receipt=A.PendingResult();
            assert(receipt && receipt->CommissionId==id && receipt->Day==day);
            assert(receipt->Sequence.Num()==queued && receipt->ConsequencePrompt==
                FString::Printf("ingredients=%d",units));
            assert(A.Sequence.IsEmpty() && !A.bConfirming && A.Published==delivered);
            assert(A.Backpack.FindRef("red")==left && A.Backpack.FindRef("unrelated")==7);
            assert(A.Backpack.rows.Num()==(left?2:1));
            assert(S.Majors.Num()==before-(k==0) && S.ClaimedBottles.Num()==claims);
            const auto key=receipt->ReceiptId;
            A.ConfirmBrew();
            assert(S.Brews.Num()==delivered && A.PendingResult()->ReceiptId==key);
            if(fault==1){
                A.FailWrite=1;A.FinishResult();
                assert(A.PendingResult() && A.GetDay()==day && S.Brews.Num()==delivered);
                assert(A.Backpack.FindRef("red")==left && S.Majors.Num()==before-(k==0));
            }
            A.FinishResult();
            assert(!A.PendingResult() && S.Brews.Num()==delivered);
            assert(A.Backpack.FindRef("red")==left && A.Backpack.FindRef("unrelated")==7);
            if(k==0){
                assert(!draw(0) && draw(1) && draw(2) && !draw(3));
                assert(S.Majors.Num()==2 && A.GetTodayDrawCount()==3 && A.HasDiscoveredMajor(first));
                assert(S.Majors[0].CardId!=first && S.Majors[1].CardId!=first &&
                       S.Majors[0].CardId!=S.Majors[1].CardId);
            }
        }
        assert(A.GetDay()==std::min(3,day+1) && A.IsCampaignCompleted()==(day==3));
        assert(A.GetTodayMajors().IsEmpty() && !A.GetTodayDrawCount() && !A.CanStartBrewing());
        if(day<3)assert(S.Majors.IsEmpty() && S.ClaimedBottles.IsEmpty());
    }
    assert(delivered==9 && A.GetDay()==3 && !draw(3));
}
int main(){
    for(int fault=0;fault<=10;fault++)run(fault);
    std::puts("PASS ConfirmBrew: 11 three-day journeys, 99 deliveries, 30 rejected sealing attempts and retries");
    std::puts("PASS daily draws, spent-card exclusion, pending receipts, inventory rollback and day rollover");
}
'''


def main():
    with tempfile.TemporaryDirectory(prefix='forest-confirm-brew-') as tmp:
        folder = Path(tmp)
        (folder / 'CoreMinimal.h').write_text('#pragma once\n')
        source = folder / 'confirm.cpp'
        source.write_text(host() + production() + TESTS)
        binary = folder / 'confirm'
        subprocess.run(['c++', '-std=c++17', '-fsanitize=address,undefined',
                        '-I' + str(folder), '-I' + str(journey.SRC), '-I' + str(journey.PLUGIN / 'Public'),
                        str(source), '-o', str(binary)], check=True)
        subprocess.run([str(binary)], check=True)


if __name__ == '__main__':
    main()

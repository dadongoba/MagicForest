#!/usr/bin/env python3
"""Offline contract test. Compile the production snapshot projection against a trace fixture."""
from pathlib import Path
import subprocess, tempfile, struct
root = Path(__file__).resolve().parents[2]
src = root / 'Source/demo3_UE58'
alchemy = (src / 'ForestAlchemy.cpp').read_text()
confirm = alchemy.split('void UForestAlchemy::ConfirmBrew()',1)[1].split('TStatId',1)[0]
steps = ['Harvest->FindItem(K,I)', 'Ingredients.Add(', 'WriteBag(AfterBag)', 'R.Sequence.Add(C.Card)',
         'ForestNarrativePrompt::Build(', 'Save->Brews.Add(R)', 'Sequence.Reset()', 'GenerateConsequence()']
assert [confirm.index(s) for s in steps] == sorted(confirm.index(s) for s in steps)
assert 'FName(*I.Id)!=C.Card.CardId' in confirm and 'I.PipValue!=C.Card.PipValue' in confirm
assert 'Message.Content=R->ConsequencePrompt' in alchemy
prompt = (src / 'ForestNarrativePrompt.cpp').read_text()
assert 'Prompt+=IngredientContext(Gameplay,R,Items)' in prompt
projection = prompt[prompt.index(' FString IngredientContext('):prompt.index('\n}\n\nFString Build(')]
assert 'GetWorld(' not in projection and 'GetGameInstance(' not in projection
assert '最终药效以本单结算为准' in projection
native = r'''
#include <memory>
#include <algorithm>
#include <vector>
#include <string>
#include <map>
#include <cassert>
using int32=int;
using TCHAR=char;
#define TEXT(x) x
struct FString:std::string{
 using std::string::string;
 FString(const std::string& x):std::string(x){}
 FString Left(int n)const{return substr(0,n);}
 const char* operator*()const{return c_str();}
};
using FName=std::string;
template<class T>using TSharedPtr=std::shared_ptr<T>;
template<class T,class... A> auto MakeShared(A... args){return std::make_shared<T>(args...);}
template<class T>struct TArray:std::vector<T>{
 using std::vector<T>::vector;
 bool IsValidIndex(int n)const{return n>=0 && n<Num();}
 int Num()const{return int(this->size());}
 bool IsEmpty()const{return this->empty();}
 void Add(const T& t){this->push_back(t);}
};
struct FJsonObject{
 std::map<std::string,std::string> Fields;
 void SetNumberField(std::string k,int v){Fields[k]=std::to_string(v);}
 void SetStringField(std::string k,std::string v){Fields[k]=v;}
};
struct FJsonValue{TSharedPtr<FJsonObject> Obj;explicit FJsonValue(TSharedPtr<FJsonObject> O):Obj(O){}};
using FJsonValueObject=FJsonValue;
template<class T>struct TCondensedJsonPrintPolicy{};
template<class T,class P>struct TJsonWriterFactory{static FString* Create(FString* s){return s;}};
struct FJsonSerializer{
 static inline TArray<TSharedPtr<FJsonValue>> Captured;
 static bool Serialize(const TArray<TSharedPtr<FJsonValue>>& Rows,FString* s){
  Captured=Rows;for(auto& r:Rows)for(auto& pair:r->Obj->Fields)*s+=pair.second;return true;
 }
};
enum class EAlchemyCardType{Pip,Other};
enum class EAlchemyElement{Fire,Wind,Water};
struct FAlchemyVector{int Fire=0,Wind=0,Water=0;};
struct FAlchemyBrewStep{FAlchemyVector ActiveBefore,ActiveAfter,SubResult;bool bMerged=false,bFinalMerge=false,bIgnored=false;};
struct FForestMagicItem{FString Id,Name,Description;EAlchemyElement Element;int PipValue;};
struct Card{EAlchemyCardType Type;FName CardId;int PipValue;EAlchemyElement Element;};
struct FForestBrewRecord{TArray<Card> Sequence;struct{FAlchemyVector Actual;}Result;};
struct UAlchemyGameplaySubsystem{
 TArray<FAlchemyBrewStep> Steps;
 FAlchemyVector Final;
 bool TraceAlchemySequence(const TArray<Card>&,FAlchemyVector& V,int&,TArray<FAlchemyBrewStep>& Out){
  V=Final;Out=Steps;return true;
 }
};
''' + projection + r'''
int main(){
 using E=EAlchemyElement;using C=EAlchemyCardType;
 UAlchemyGameplaySubsystem G;FForestBrewRecord R;
 R.Sequence={{C::Pip,"id-1",3,E::Fire},{C::Other,"seal",0,E::Fire},{C::Pip,"id-2",10,E::Wind},{C::Pip,"id-3",4,E::Water}};
 G.Steps.resize(4);G.Steps[0].ActiveAfter={3,0,0};G.Steps[2].bIgnored=true;
 G.Final=R.Result.Actual={3,0,0};
 TArray<FForestMagicItem> Items={{"id-1","Ember Bookmark","A curl of orange light",E::Fire,3},
  {"id-2","Folded Leaf","Shivers",E::Wind,10},{"id-3","Blue bead","A wisp",E::Water,4}};
 auto snapshot=IngredientContext(&G,R,Items);auto rows=FJsonSerializer::Captured;
 assert(rows.size()==3 && rows[0]->Obj->Fields.at("slot")=="1" && rows[1]->Obj->Fields.at("slot")=="3");
 assert(rows[0]->Obj->Fields.at("name")=="Ember Bookmark" && rows[0]->Obj->Fields.at("description")=="A curl of orange light");
 assert(rows[1]->Obj->Fields.at("element")=="wind" && rows[1]->Obj->Fields.at("points")=="10");
 assert(rows[0]->Obj->Fields.at("step")=="mixed" && rows[1]->Obj->Fields.at("step")=="ignored" && rows[2]->Obj->Fields.at("step")=="unchanged");
 assert(snapshot.find("id-1")==std::string::npos);
 Items[0].Name="later";assert(snapshot.find("Ember Bookmark")!=std::string::npos && snapshot.find("later")==std::string::npos);
 G.Steps[3].bFinalMerge=true;G.Steps[3].SubResult={0,0,4};G.Final.Water=R.Result.Actual.Water=4;
 assert(!IngredientContext(&G,R,Items).empty() && FJsonSerializer::Captured.back()->Obj->Fields.at("step")=="mixed");
 assert(IngredientContext(&G,R,{}).empty());
 std::swap(Items[0],Items[2]);assert(IngredientContext(&G,R,Items).empty());std::swap(Items[0],Items[2]);
 G.Final.Fire=9;assert(IngredientContext(&G,R,Items).empty());G.Final.Fire=3;
 G.Steps.pop_back();assert(IngredientContext(&G,R,Items).empty());
}
'''
with tempfile.TemporaryDirectory(prefix='forest-ingredients-') as d:
    f=Path(d)/'test.cpp'
    f.write_text(native)
    subprocess.run(['c++','-std=c++17','-fsanitize=address,undefined',str(f),'-o',str(f.with_suffix(''))],check=True)
    subprocess.run([str(f.with_suffix(''))],check=True)
asset=root/'Content/UI/Textures/ElementTiers.png'
assert struct.unpack('>II',asset.read_bytes()[16:24])==(1145,1374)
assert 'ElementTiers.png' in (src/'demo3_UE58.Build.cs').read_text()
# The harvest subsystem routes results to the live widget in ForestInventoryUI.
harvest=(src/'ForestHarvestMagic.cpp').read_text()
assert 'CreateWidget<UForestHarvestNoticeWidget>' in harvest and 'Widget->ShowItem(' in harvest
receipt=(src/'ForestInventoryUI.cpp').read_text().split('void UForestHarvestNoticeWidget::ShowItem(',1)[1].split('void UForestHarvestNoticeWidget::NativeTick',1)[0]
assert 'ForestTheme::ItemIcon(E,Item.PipValue,' in receipt
for f in ['ForestInventoryUI','ForestElementCodex','ForestNPCInteraction','ForestWorkbenchUI']:
    assert 'ForestTheme::ItemIcon(' in (src/(f+'.cpp')).read_text()
finder=(src/'ForestNPCInteraction.cpp').read_text()
assert 'Result.RequestId!=ActiveTravelNarrativeRequestId' in finder
assert 'TravelTiming.CanTalk' in finder and 'TravelTiming.Expired' in finder
assert 'Manager && Manager->IsFinderActive()' in (src/'ForestIsometricPlayer.cpp').read_text()
print('PASS frozen ingredient projection, ignored/locked/merged steps, missing/stale inputs and item UI connections')

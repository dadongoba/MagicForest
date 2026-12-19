#include "ForestAlchemyGuide.h"
#include "DailyResourceValuePolicy.h"
#include "ForestLanguage.h"
#include "AlchemyGameplaySubsystem.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"

namespace ForestAlchemyGuide
{
 namespace
 {
  TSharedPtr<FJsonObject> Read()
  {
   FString Text;TSharedPtr<FJsonObject> Root;
   if(!FFileHelper::LoadFileToString(Text,*(FPaths::ProjectConfigDir()/(ForestLanguage::IsEnglish()?TEXT("ForestMajorGuide.en.json"):TEXT("ForestMajorGuide.json")))) ||
    !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Root))return nullptr;
   return Root;
  }
  FString Field(const TCHAR* Name)
  {const auto Root=Read();FString Text;return Root.IsValid() && Root->TryGetStringField(Name,Text)?Text:TEXT("大牌手札暂时无法读取，请检查书页配置。");}
 }
 FString Name(FName Id,const FString& Chinese)
 {if(!ForestLanguage::IsEnglish())return Chinese;const auto Root=Read();const TArray<TSharedPtr<FJsonValue>>* Rows=nullptr;if(Root.IsValid() && Root->TryGetArrayField(TEXT("entries"),Rows))for(const auto& V:*Rows){const auto O=V->AsObject();FString Key,Name;if(O.IsValid() && O->TryGetStringField(TEXT("id"),Key) && FName(*Key)==Id && O->TryGetStringField(TEXT("name"),Name))return Name;}return Chinese;}
 FString Glance(FName Id)
 {
  const auto Root=Read();
  const TArray<TSharedPtr<FJsonValue>>* Rows=nullptr;
  if(!Root.IsValid() || !Root->TryGetArrayField(TEXT("entries"),Rows))return {};
  for(const auto& Value:*Rows)
  {
   const TSharedPtr<FJsonObject>* Row=nullptr;
   FString Key,Text;
   if(Value.IsValid() && Value->TryGetObject(Row) && Row && Row->IsValid() &&
      (*Row)->TryGetStringField(TEXT("id"),Key) && FName(*Key)==Id &&
      (*Row)->TryGetStringField(TEXT("glance"),Text))return Text;
  }
  return {};
 }
 FString Introduction(){return Field(TEXT("introduction"));}
 FString Notes(){return Field(TEXT("notes"));}
 FString VectorText(int32 Fire,int32 Wind,int32 Water)
 {return ForestLanguage::IsEnglish()?FString::Printf(TEXT("Fire %d · Wind %d · Water %d"),Fire,Wind,Water):FString::Printf(TEXT("火 %d · 风 %d · 水 %d"),Fire,Wind,Water);}
 bool Major(const UAlchemyGameplaySubsystem* Gameplay,FName Id,FForestMajorGuide& Out)
 {
  Out={};const auto Root=Read();const TArray<TSharedPtr<FJsonValue>>* Rows=nullptr;
  if(!Gameplay || !Root.IsValid() || !Root->TryGetArrayField(TEXT("entries"),Rows))return false;
  const auto Definitions=Gameplay->GetMajorCards();
  for(const auto& Value:*Rows)
  {
   const TSharedPtr<FJsonObject>* Row=nullptr;FString CardId;
   if(!Value.IsValid() || !Value->TryGetObject(Row) || !Row || !Row->IsValid() || !(*Row)->TryGetStringField(TEXT("id"),CardId) || FName(*CardId)!=Id)continue;
   const TArray<TSharedPtr<FJsonValue>>* Example=nullptr;
   if(!(*Row)->TryGetStringField(TEXT("howToUse"),Out.HowToUse) || !(*Row)->TryGetStringField(TEXT("reverse"),Out.Reverse) ||
    !(*Row)->TryGetStringField(TEXT("caution"),Out.Caution) || !(*Row)->TryGetArrayField(TEXT("example"),Example) || Example->IsEmpty())return false;
   TArray<FAlchemyCardSequenceItem> Sequence;TArray<FString> Labels;
   for(const auto& TokenValue:*Example)
   {
    FString Token;if(!TokenValue.IsValid() || !TokenValue->TryGetString(Token))return false;
    FAlchemyCardSequenceItem Item;FString Element,Number;
    if(Token.Split(TEXT(":"),&Element,&Number))
    {
     if((Element!=TEXT("fire") && Element!=TEXT("wind") && Element!=TEXT("water")) || !Number.IsNumeric())return false;
     Item.Type=EAlchemyCardType::Pip;Item.PipValue=FCString::Atoi(*Number);if(Item.PipValue<1 || Item.PipValue>DailyResourceValuePolicy::MaxPip)return false;
     Item.Element=Element==TEXT("fire")?EAlchemyElement::Fire:Element==TEXT("wind")?EAlchemyElement::Wind:EAlchemyElement::Water;
     const FString Name=Element==TEXT("fire")?ForestLanguage::Pick(TEXT("火"),TEXT("Fire ")):Element==TEXT("wind")?ForestLanguage::Pick(TEXT("风"),TEXT("Wind ")):ForestLanguage::Pick(TEXT("水"),TEXT("Water "));
     Item.CardId=FName(*FString::Printf(TEXT("Guide_%d"),Sequence.Num()));Labels.Add(Name+Number);
    }
    else
    {
     const auto* D=Definitions.FindByPredicate([&Token](const auto& C){return C.Id==FName(*Token);});if(!D)return false;
     Item.CardId=D->Id;Item.Type=D->Type;Item.Cost=D->Cost;Item.BracketLength=D->BracketLength;Item.Element=D->Element;Item.PipValue=D->PipValue;Labels.Add(Name(D->Id,D->Name));
    }
    Sequence.Add(Item);
   }
   FAlchemyVector Result;int32 Cost=0;
   if(!Gameplay->PreviewAlchemySequence(Sequence,Result,Cost))return false;
   Out.Example=FString::Join(Labels,TEXT(" → "))+ForestLanguage::Pick(TEXT("\n得到："),TEXT("\nResult: "))+VectorText(Result.Fire,Result.Wind,Result.Water)+FString::Format(*ForestLanguage::Pick(TEXT("\n示例使用 {0} 个槽位、{1} 点额度。"),TEXT("\nThis example uses {0} slots and {1} cost points.")),{Sequence.Num(),Cost});
   return true;
  }
  return false;
 }
}

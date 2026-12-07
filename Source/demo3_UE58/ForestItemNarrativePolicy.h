#pragma once
#include "CoreMinimal.h"

namespace ForestItemNarrativePolicy
{
 inline bool Valid(const FString& Name,const FString& Description)
 {
  if(Name.Len()<4 || Name.Len()>12 || Description.Len()<25 || Description.Len()>65)return false;
  const FString Text=Name+Description;
  for(const TCHAR* Marker:{TEXT("\n"),TEXT("\r"),TEXT("\t"),TEXT("```"),TEXT("{"),TEXT("}"),TEXT("<"),TEXT(">")})
   if(Text.Contains(Marker))return false;
  if(Name.Contains(TEXT("·")))return false;
  int32 Han=0;
  for(const TCHAR C:Name)if(C>=0x4e00 && C<=0x9fff)++Han;
  if(Han<4)return false;
  for(const TCHAR C:Text)if((C>=TEXT('0') && C<=TEXT('9')) || (C>=0xff10 && C<=0xff19))return false;
  for(const TCHAR* Stat:{TEXT("生命值"),TEXT("攻击力"),TEXT("冷却时间"),TEXT("伤害值"),TEXT("任务奖励"),TEXT("恢复体力"),TEXT("增加好感"),TEXT("提升好感"),TEXT("解锁任务")})
   if(Text.Contains(Stat))return false;
  return true;
 }

 inline bool ValidEnglish(const FString& Name,const FString& Description)
 {
  if(Name.Len()<3 || Name.Len()>80 || Description.Len()<35 || Description.Len()>420)return false;
  int32 NameLetters=0,DescriptionLetters=0;for(TCHAR C:Name)if((C>=TEXT('A')&&C<=TEXT('Z'))||(C>=TEXT('a')&&C<=TEXT('z')))++NameLetters;for(TCHAR C:Description)if((C>=TEXT('A')&&C<=TEXT('Z'))||(C>=TEXT('a')&&C<=TEXT('z')))++DescriptionLetters;
  if(NameLetters<2 || DescriptionLetters<15)return false;
  const FString Text=Name+TEXT(" ")+Description;
  for(TCHAR C:Text)if((C>=0x3400&&C<=0x9fff)||(C>=TEXT('0')&&C<=TEXT('9'))||(C>=0xff10&&C<=0xff19))return false;
  for(const TCHAR* Marker:{TEXT("\n"),TEXT("\r"),TEXT("\t"),TEXT("```"),TEXT("{"),TEXT("}"),TEXT("<"),TEXT(">"),TEXT("hit points"),TEXT("cooldown"),TEXT("quest reward"),TEXT("damage bonus")})if(Text.Contains(Marker,ESearchCase::IgnoreCase))return false;
  return true;
 }
 template<class Item> void LocalizeDisplay(Item& Row,bool English)
 {if(English && !Row.EnglishName.IsEmpty() && !Row.EnglishDescription.IsEmpty()){Row.Name=Row.EnglishName;Row.Description=Row.EnglishDescription;}}

 // Metadata only. Inventory identity, quantity and authoritative attributes are
 // never rewritten by model output, including late or failed-save completions.
 template<class Item,class Save>
 bool Apply(Item& Row,const FString& Name,const FString& Description,bool ValidOutput,bool StillOwned,Save Persist)
 {
  const Item Before=Row;Row.bNamingPending=false;
  if(ValidOutput && StillOwned){Row.Name=Name;Row.Description=Description;Row.bGeneratedByAI=true;}
  if(Persist())return true;
  Row=Before;Row.bNamingPending=false;
  return false;
 }
}

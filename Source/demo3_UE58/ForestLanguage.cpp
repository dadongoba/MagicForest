#include "ForestLanguage.h"
#include "ForestAlchemyGuide.h"
#include "ForestElementCodex.h"
#include "Engine/World.h"
#include "AlchemyGameplaySubsystem.h"
#include "Engine/GameInstance.h"
#include "ForestItemNarrativePolicy.h"
#include "ForestHarvestMagic.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
namespace
{
 FString PreviewLocale;
 FString ChecksPath; // Non-empty only inside the isolated editor verification.
 const TCHAR* Section=TEXT("Forest.InterfaceLanguage");
 bool Valid(const FString& L){return L==TEXT("zh-Hans") || L==TEXT("en");}
 FString Read(const FString& Path)
 {
  FConfigFile C;C.Read(Path);FString L;
  return C.GetString(Section,TEXT("Locale"),L) && Valid(L)?L:TEXT("zh-Hans");
 }
 bool Write(const FString& Path,const FString& L)
 {
  if(Path.IsEmpty() || !Valid(L))return false;
  FConfigFile C;C.Read(Path);C.SetString(Section,TEXT("Locale"),*L);
  if(!C.Write(Path))return false;
  return Read(Path)==L;
 }
}
namespace ForestLanguage
{
 FString Current()
 {
  if(!PreviewLocale.IsEmpty())return PreviewLocale;
  if(!ChecksPath.IsEmpty())return Read(ChecksPath);
  FString L;if(GConfig && GConfig->GetString(Section,TEXT("Locale"),L,GGameUserSettingsIni) && Valid(L))return L;
  return TEXT("zh-Hans");
 }
#if WITH_EDITOR
 void WithPreviewLanguage(const FString& Locale,TFunctionRef<void()> Work){check(Valid(Locale));TGuardValue<FString> Preview(PreviewLocale,Locale);Work();}
#endif
 bool IsEnglish(){return Current()==TEXT("en");}
 FString Pick(const TCHAR* Z,const TCHAR* E){return IsEnglish()?E:Z;}
 bool Confirm(const FString& L)
 {
  if(!ChecksPath.IsEmpty())return Write(ChecksPath,L);
  if(!GConfig || !Valid(L))return false;
  GConfig->Flush(false,GGameUserSettingsIni); // Preserve other pending user settings.
  if(!Write(GGameUserSettingsIni,L))return false;
  GConfig->SetString(Section,TEXT("Locale"),*L,GGameUserSettingsIni);return true;
 }
}
FString UForestLanguageChecks::RunChecks()
{
#if WITH_EDITOR
 const FString Path=FPaths::ProjectSavedDir()/(TEXT("LanguageChecks_")+FGuid::NewGuid().ToString()+TEXT(".ini"));
 TArray<TSharedPtr<FJsonValue>> Rows;bool Passed=true;
 auto Check=[&](const TCHAR* Name,bool OK){Passed&=OK;auto R=MakeShared<FJsonObject>();R->SetStringField(TEXT("check"),Name);R->SetBoolField(TEXT("passed"),OK);Rows.Add(MakeShared<FJsonValueObject>(R));};
 const FString PlayerBefore=ForestLanguage::Current();
 {TGuardValue<FString> Isolated(ChecksPath,Path);
 Check(TEXT("missing preference defaults to Chinese"),Read(Path)==TEXT("zh-Hans"));
 FForestLanguageSelection Choice;Choice.Select(TEXT("en"));
 Check(TEXT("selecting English does not persist"),Choice.Pending==TEXT("en") && ForestLanguage::Current()==TEXT("zh-Hans"));
 Choice.Cancel();Check(TEXT("cancel clears pending only"),Choice.Pending.IsEmpty() && Read(Path)==TEXT("zh-Hans"));
 Choice.Select(TEXT("en"));Check(TEXT("confirm English persists and survives reread"),ForestLanguage::Confirm(Choice.Pending) && ForestLanguage::IsEnglish() && ForestLanguage::Pick(TEXT("背包"),TEXT("Inventory"))==TEXT("Inventory"));Choice.Cancel();
 Choice.Select(TEXT("zh-Hans"));Check(TEXT("selecting Chinese does not replace English"),Read(Path)==TEXT("en"));
 Check(TEXT("confirm restores Chinese"),ForestLanguage::Confirm(Choice.Pending) && !ForestLanguage::IsEnglish() && ForestLanguage::Pick(TEXT("背包"),TEXT("Inventory"))==TEXT("背包"));
 Check(TEXT("unknown locale cannot overwrite preference"),!ForestLanguage::Confirm(TEXT("xx")) && Read(Path)==TEXT("zh-Hans"));
 Check(TEXT("write failure reports failure"),!Write(TEXT(""),TEXT("en")));
 Check(TEXT("invalid saved locale falls back to Chinese"),[&](){FConfigFile C;C.SetString(Section,TEXT("Locale"),TEXT("xx"));return C.Write(Path)&&Read(Path)==TEXT("zh-Hans");}());
 }
 FForestMagicItem Item;Item.Id=TEXT("stable-id");Item.InventoryKey=TEXT("stable-key");Item.Name=TEXT("炉火纽扣");Item.Description=TEXT("中文原文保留");Item.EnglishName=TEXT("Hearthfire Button");Item.EnglishDescription=TEXT("A brass button shelters a tiny flame that leans out through its worn rim.");Item.PipValue=5;
 Check(TEXT("English item passes validation"),ForestItemNarrativePolicy::ValidEnglish(Item.EnglishName,Item.EnglishDescription));
 Check(TEXT("English item rejects numerical promises"),!ForestItemNarrativePolicy::ValidEnglish(Item.EnglishName,TEXT("This button grants a damage bonus and restores hit points.")));
 Check(TEXT("English item rejects Chinese leakage"),!ForestItemNarrativePolicy::ValidEnglish(TEXT("炉火 Button"),Item.EnglishDescription));
 auto Display=Item;ForestItemNarrativePolicy::LocalizeDisplay(Display,true);
 Check(TEXT("English display preserves identity and values"),Display.Name==Item.EnglishName && Display.InventoryKey==Item.InventoryKey && Display.Id==Item.Id && Display.PipValue==5 && Item.Name==TEXT("炉火纽扣"));
 auto Chinese=Item;ForestItemNarrativePolicy::LocalizeDisplay(Chinese,false);Check(TEXT("Chinese source survives language switch"),Chinese.Name==TEXT("炉火纽扣"));
 auto Legacy=Item;Legacy.EnglishName.Reset();Legacy.EnglishDescription.Reset();ForestItemNarrativePolicy::LocalizeDisplay(Legacy,true);Check(TEXT("legacy item text is not erased"),Legacy.Name==Item.Name && Legacy.Description==Item.Description);
 auto Consumed=Item;ForestItemNarrativePolicy::Apply(Consumed,TEXT("新名字"),TEXT("新描述"),true,false,[](){return true;});Check(TEXT("late completion does not recreate consumed item metadata"),Consumed.Name==Item.Name && Consumed.InventoryKey==Item.InventoryKey && Consumed.PipValue==5);
 auto FailedSave=Item;ForestItemNarrativePolicy::Apply(FailedSave,TEXT("新名字"),TEXT("新描述"),true,true,[](){return false;});Check(TEXT("save failure restores canonical metadata"),FailedSave.Name==Item.Name && FailedSave.Description==Item.Description && FailedSave.Id==Item.Id);

 ForestLanguage::WithPreviewLanguage(TEXT("en"),[&](){
 auto* Gameplay=NewObject<UAlchemyGameplaySubsystem>(NewObject<UGameInstance>());bool All=true;
 for(const auto& D:Gameplay->GetMajorCards()){FForestMajorGuide G;All &= ForestAlchemyGuide::Major(Gameplay,D.Id,G) && !G.HowToUse.IsEmpty() && !G.Reverse.IsEmpty() && !G.Caution.IsEmpty() && G.Example.Contains(TEXT("Result:")) && ForestAlchemyGuide::Name(D.Id,D.Name)!=D.Name;}
 Check(TEXT("all 22 English fortune guides load and compute examples"),All && Gameplay->GetMajorCards().Num()==22);
 Check(TEXT("English vector labels"),ForestAlchemyGuide::VectorText(6,0,0)==TEXT("Fire 6 · Wind 0 · Water 0"));
 });
 ForestLanguage::WithPreviewLanguage(TEXT("zh-Hans"),[&](){Check(TEXT("Chinese fortune name remains unchanged"),ForestAlchemyGuide::Name(TEXT("I"),TEXT("魔术师"))==TEXT("魔术师"));});

 {
 UWorld* TestWorld=UWorld::CreateWorld(EWorldType::None,false);auto* Codex=NewObject<UForestElementCodex>(TestWorld);
 ForestLanguage::WithPreviewLanguage(TEXT("en"),[&](){Codex->EnsureLanguage();bool All=Codex->Entries.Num()==30;for(const auto& E:Codex->Entries)All &= E.Reference.Contains(TEXT("Common uses")) && !E.Description.IsEmpty();Check(TEXT("all 30 English effect pages load"),All);Check(TEXT("English fire 6 matches deep heat"),Codex->ReferenceFor(0,6).Contains(TEXT("new furnace walls")));});
 ForestLanguage::WithPreviewLanguage(TEXT("zh-Hans"),[&](){Codex->EnsureLanguage();Check(TEXT("same codex reloads Chinese after language switch"),Codex->Entries.Num()==30 && Codex->CurrentEntry() && Codex->CurrentEntry()->Title==TEXT("微温") && Codex->ReferenceFor(0,6).Contains(TEXT("新炉壁")));});
 TestWorld->DestroyWorld(false);
 }
 Check(TEXT("player preference untouched by verification"),ForestLanguage::Current()==PlayerBefore);
 Check(TEXT("temporary check file removed"),IFileManager::Get().Delete(*Path));
 auto R=MakeShared<FJsonObject>();R->SetBoolField(TEXT("passed"),Passed);R->SetArrayField(TEXT("checks"),Rows);FString Out;auto Writer=TJsonWriterFactory<>::Create(&Out);FJsonSerializer::Serialize(R,Writer);return Out;
#else
 return TEXT("{\"passed\":false,\"error\":\"editor checks only\"}");
#endif
}

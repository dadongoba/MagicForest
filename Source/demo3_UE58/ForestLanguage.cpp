#include "ForestLanguage.h"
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
 Check(TEXT("player preference untouched by verification"),ForestLanguage::Current()==PlayerBefore);
 Check(TEXT("temporary check file removed"),IFileManager::Get().Delete(*Path));
 auto R=MakeShared<FJsonObject>();R->SetBoolField(TEXT("passed"),Passed);R->SetArrayField(TEXT("checks"),Rows);FString Out;auto Writer=TJsonWriterFactory<>::Create(&Out);FJsonSerializer::Serialize(R,Writer);return Out;
#else
 return TEXT("{\"passed\":false,\"error\":\"editor checks only\"}");
#endif
}

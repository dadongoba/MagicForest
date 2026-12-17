#include "ForestLanguage.h"
#include "ForestNPCDialogueSubsystem.h"
#include "ForestAlchemy.h"
#include "DialogueOutputLanguage.h"
#include "ForestAlchemyGuide.h"
#include "ForestElementCodex.h"
#include "Engine/World.h"
#include "AlchemyGameplaySubsystem.h"
#include "Engine/GameInstance.h"
#include "ForestItemNarrativePolicy.h"
#include "ForestHarvestMagic.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "Internationalization/Regex.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
namespace
{
 bool InitialChoiceDismissed=false,ChoosingLanguage=false;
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
 bool NeedsInitialChoice(){if(InitialChoiceDismissed)return false;FString L;if(!ChecksPath.IsEmpty()){FConfigFile C;C.Read(ChecksPath);return !(C.GetString(Section,TEXT("Locale"),L) && Valid(L));}return !(GConfig && GConfig->GetString(Section,TEXT("Locale"),L,GGameUserSettingsIni) && Valid(L));}
 bool IsChoosing(){return ChoosingLanguage;}
 void SetChoosing(bool Choosing){ChoosingLanguage=Choosing;}
 void DismissInitialChoice(){InitialChoiceDismissed=true;}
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
 namespace
 {
 const TMap<FString,FString>& UICatalog()
 {
  static const TMap<FString,FString> Catalog=[](){TMap<FString,FString> Out;FString Text;TSharedPtr<FJsonObject> Root;if(FFileHelper::LoadFileToString(Text,*(FPaths::ProjectConfigDir()/TEXT("ForestUIText.en.json"))) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Root) && Root)for(const auto& Pair:Root->Values){FString Value;if(Pair.Value->TryGetString(Value) && !Value.IsEmpty())Out.Add(FString(Pair.Key),Value);}return Out;}();return Catalog;
 }
 FString EscapeUI(const FString& S){FString Out;for(TCHAR C:S){if(FString(TEXT("\\.^$|()[]{}*+?")).Contains(FString::Chr(C)))Out+=TEXT("\\");Out+=C;}return Out;}
 const FRegexPattern& UIToken(){static const FRegexPattern P(TEXT("%[-+ #0]*[0-9]*(?:\\.[0-9]+)?[sdifuxX%]|\\{([0-9]+)\\}"));return P;}
 struct FUIFormat
 {
  FRegexPattern Pattern;FString English;TMap<int32,int32> Groups;
  FUIFormat(const FString& P,const FString& E,const TMap<int32,int32>& G):Pattern(P),English(E),Groups(G){}
 };
 const TArray<FUIFormat>& UIFormats()
 {
  static const TArray<FUIFormat> Formats=[](){TArray<FUIFormat> Out;for(const auto& Pair:UICatalog()){
   FRegexMatcher M(UIToken(),Pair.Key);FString P=TEXT("\\A");int32 At=0,Group=0;bool Has=false;TMap<int32,int32> Groups;
   while(M.FindNext()){P+=EscapeUI(Pair.Key.Mid(At,M.GetMatchBeginning()-At));FString Token=M.GetCaptureGroup(0);At=M.GetMatchEnding();if(Token==TEXT("%%")){P+=TEXT("%");continue;}Has=true;++Group;
    if(Token.StartsWith(TEXT("{"))){const int32 Id=FCString::Atoi(*M.GetCaptureGroup(1));if(!Groups.Contains(Id))Groups.Add(Id,Group);}
    P+=Token.EndsWith(TEXT("s")) || Token.StartsWith(TEXT("{"))?TEXT("([\\s\\S]*?)"):TEXT("(-?[0-9]+(?:\\.[0-9]+)?)");
   }
   if(Has){P+=EscapeUI(Pair.Key.Mid(At))+TEXT("\\z");Out.Emplace(P,Pair.Value,Groups);}
  }return Out;}();return Formats;
 }
 FString DisplayInner(const FString& Text,int32 Depth)
 {
  if(const auto* Exact=UICatalog().Find(Text))return *Exact;
  if(Text.Len()>1 && Text.Mid(1).IsNumeric()){const TCHAR E=Text[0];if(E==TCHAR(0x706b) || E==TCHAR(0x98ce) || E==TCHAR(0x6c34))return FString(E==TCHAR(0x706b)?TEXT("Fire "):E==TCHAR(0x98ce)?TEXT("Wind "):TEXT("Water "))+Text.Mid(1);}
  if(Depth>3)return Text;
  for(const auto& Format:UIFormats()){
   FRegexMatcher Match(Format.Pattern,Text);if(!Match.FindNext())continue;
   FString Out;int32 At=0,Index=0;FRegexMatcher Token(UIToken(),Format.English);
   while(Token.FindNext()){
    Out+=Format.English.Mid(At,Token.GetMatchBeginning()-At);At=Token.GetMatchEnding();const FString T=Token.GetCaptureGroup(0);
    if(T==TEXT("%%")){Out+=TEXT("%");continue;}
    int32 Group=++Index;if(T.StartsWith(TEXT("{"))){const int32 Id=FCString::Atoi(*Token.GetCaptureGroup(1));const int32* Found=Format.Groups.Find(Id);Group=Found?*Found:Id+1;}
    Out+=DisplayInner(Match.GetCaptureGroup(Group),Depth+1);
   }
   return Out+Format.English.Mid(At);
  }
  if(Text.Contains(TEXT("\n"))){TArray<FString> Lines;Text.ParseIntoArray(Lines,TEXT("\n"),false);for(auto& Line:Lines)Line=DisplayInner(Line,Depth+1);return FString::Join(Lines,TEXT("\n"));}
  static const TArray<FString> Fragments=[](){TArray<FString> Keys;UICatalog().GetKeys(Keys);Keys.RemoveAll([](const FString& Key){return Key.Len()<2 || Key.Contains(TEXT("%")) || Key.Contains(TEXT("{"));});Keys.Sort([](const FString& A,const FString& B){return A.Len()>B.Len();});return Keys;}();
  FString Out=Text;for(const auto& Key:Fragments)if(Out.Contains(Key))Out.ReplaceInline(*Key,*UICatalog().FindChecked(Key),ESearchCase::CaseSensitive);return Out;
 }
 }
 const TCHAR* Translate(const TCHAR* Chinese)
 {if(!IsEnglish())return Chinese;const auto* Found=UICatalog().Find(Chinese);return Found?**Found:Chinese;}
 FString Display(const FString& Text)
 {if(!IsEnglish())return Text;static TMap<FString,FString> Cache;if(const auto* Found=Cache.Find(Text))return *Found;FString Out=DisplayInner(Text,0);if(Cache.Num()>=4096)Cache.Reset();Cache.Add(Text,Out);return Out;}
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
 {TGuardValue<FString> Isolated(ChecksPath,Path);TGuardValue<bool> InitialGuard(InitialChoiceDismissed,false);
 Check(TEXT("first launch requires language choice before tutorial"),ForestLanguage::NeedsInitialChoice());
 Check(TEXT("missing preference defaults to Chinese"),Read(Path)==TEXT("zh-Hans"));
 FForestLanguageSelection Choice;Choice.Select(TEXT("en"));
 Check(TEXT("selecting English does not persist"),Choice.Pending==TEXT("en") && ForestLanguage::Current()==TEXT("zh-Hans"));
 Choice.Cancel();Check(TEXT("cancel does not silently confirm a first-launch language"),ForestLanguage::NeedsInitialChoice());Check(TEXT("cancel clears pending only"),Choice.Pending.IsEmpty() && Read(Path)==TEXT("zh-Hans"));
 Choice.Select(TEXT("en"));Check(TEXT("confirm English persists and survives reread"),ForestLanguage::Confirm(Choice.Pending) && ForestLanguage::IsEnglish() && ForestLanguage::Pick(TEXT("背包"),TEXT("Inventory"))==TEXT("Inventory"));Choice.Cancel();Check(TEXT("confirmed English no longer blocks the first tutorial"),!ForestLanguage::NeedsInitialChoice());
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
 for(const bool English:{false,true})ForestLanguage::WithPreviewLanguage(English?TEXT("en"):TEXT("zh-Hans"),[&](){
  FDialogueMessage Player,Reply;
  Player.Role=TEXT("user");Player.Content=TEXT("你 / 对方");
  Reply.Role=TEXT("assistant");Reply.Content=TEXT("Hello. Come in.");
  auto CheckName=[&](FName Id,const TCHAR* Name){
   const FString Expected=FString(English?TEXT("You: 你 / 对方\n\n"):TEXT("你：你 / 对方\n\n"))+Name+(English?TEXT(": Hello. Come in."):TEXT("：Hello. Come in."));
   return ForestDialogue::FormatTranscript(Id,{Player,Reply})==Expected;
  };
  Check(English?TEXT("English speakers and untouched dialogue"):TEXT("Chinese speakers and untouched dialogue"),
   CheckName(TEXT("forest_witch"),TEXT("Morganna")) && CheckName(TEXT("natta"),TEXT("Natta")) && CheckName(TEXT("fawnia"),TEXT("Fawnia")));
 });
 Check(TEXT("English dialogue prose excludes Chinese"),DialogueOutputLanguage::IsEnglishProse(TEXT("The furnace walls need drying.")) && !DialogueOutputLanguage::IsEnglishProse(TEXT("炉壁 need drying.")));
 Check(TEXT("English travel counts contractions and hyphenated words"),DialogueOutputLanguage::Words(TEXT("A traveller’s well-worn book."))==4);
 Check(TEXT("English NPC fallbacks contain no recipe digits"),DialogueOutputLanguage::IsEnglishProse(DialogueOutputLanguage::Fallback(TEXT("natta"))) && DialogueOutputLanguage::IsEnglishProse(DialogueOutputLanguage::Fallback(TEXT("fawnia"))) && DialogueOutputLanguage::IsEnglishProse(DialogueOutputLanguage::Fallback(TEXT("forest_witch"))));
 FForestBrewRecord Brew;Brew.Narrative=TEXT("中文结算");Brew.EnglishNarrative=TEXT("English result");Brew.PlayerNotice=TEXT("中文通知");Brew.EnglishPlayerNotice=TEXT("English notice");Brew.Result.Actual.Fire=6;
 Check(TEXT("settlement stories retain separate Chinese and English copies"),Brew.NarrativeFor(false)==TEXT("中文结算") && Brew.NarrativeFor(true)==TEXT("English result"));
 Brew.NarrativeFor(true)=TEXT("Revised English result");Check(TEXT("English story update does not change Chinese or brew values"),Brew.Narrative==TEXT("中文结算") && Brew.Result.Actual.Fire==6);
 Check(TEXT("termination notices retain both languages"),Brew.NoticeFor(false)==TEXT("中文通知") && Brew.NoticeFor(true)==TEXT("English notice"));
 ForestLanguage::WithPreviewLanguage(TEXT("en"),[&](){
 Check(TEXT("English UI catalog translates exact labels"),FString(ForestLanguage::Translate(TEXT("想去见谁？")))!=TEXT("想去见谁？"));
 const FString Dynamic=ForestLanguage::Display(TEXT("想去见 Natta · 还未消耗物品"));Check(TEXT("UI template translation preserves NPC identity"),Dynamic.Contains(TEXT("Natta")) && !Dynamic.Contains(TEXT("消耗")));
 const FString Detail=ForestLanguage::Display(TEXT("需要 6｜做出 4｜少 2 点"));Check(TEXT("numeric result template preserves required actual and difference"),Detail.Contains(TEXT("6")) && Detail.Contains(TEXT("4")) && Detail.Contains(TEXT("2")) && !Detail.Contains(TEXT("需要")));
 Check(TEXT("all public elemental item labels are English"),ForestLanguage::Display(TEXT("火5"))==TEXT("Fire 5") && ForestLanguage::Display(TEXT("风3"))==TEXT("Wind 3") && ForestLanguage::Display(TEXT("水9"))==TEXT("Water 9"));
 Check(TEXT("English player text survives display"),ForestLanguage::Display(TEXT("A quiet evening by the furnace."))==TEXT("A quiet evening by the furnace."));
 });
 ForestLanguage::WithPreviewLanguage(TEXT("zh-Hans"),[&](){Check(TEXT("Chinese display survives English cache"),ForestLanguage::Display(TEXT("想去见 Natta · 还未消耗物品"))==TEXT("想去见 Natta · 还未消耗物品"));});
 {
 auto* Gameplay=NewObject<UAlchemyGameplaySubsystem>(NewObject<UGameInstance>());bool AllWomen=true;
 for(const FName Id:{FName(TEXT("blacksmith")),FName(TEXT("operator")),FName(TEXT("novelist"))}){FDialoguePersonaProfile P;AllWomen &= Gameplay->GetPersonaProfile(Id,P) && P.VoiceTone.Contains(TEXT("女性"));}
 Check(TEXT("all three live persona profiles explicitly identify women"),AllWomen);
 FAlchemyEvaluationResult E;const FString Prompt=Gameplay->BuildWorldConsequencePrompt(4,E,TEXT(""));Check(TEXT("Fawnia world consequence uses female present and past identity"),Prompt.Contains(TEXT("她现在是森林里的接线员")) && Prompt.Contains(TEXT("她以前在总局")) && !Prompt.Contains(TEXT("他现在是森林里的接线员")));
 }
 Check(TEXT("player preference untouched by verification"),ForestLanguage::Current()==PlayerBefore);
 Check(TEXT("temporary check file removed"),IFileManager::Get().Delete(*Path));
 auto R=MakeShared<FJsonObject>();R->SetBoolField(TEXT("passed"),Passed);R->SetArrayField(TEXT("checks"),Rows);FString Out;auto Writer=TJsonWriterFactory<>::Create(&Out);FJsonSerializer::Serialize(R,Writer);return Out;
#else
 return TEXT("{\"passed\":false,\"error\":\"editor checks only\"}");
#endif
}

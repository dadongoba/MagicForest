#include "ForestNPCDialogueSubsystem.h"
#include "ForestAlchemy.h"
#include "ForestLanguage.h"
#include "DialogueOutputLanguage.h"
#include "ForestCommissionAcceptance.h"
#include "AlchemyPersonaPolicy.h"
#include "AlchemyDialogueKnowledge.h"
#include "AlchemyDialogueTurnPolicy.h"
#include "DialogueAIServiceSubsystem.h"
#include "DialogueMemoryTableSubsystem.h"
#include "DialogueCompactMemory.h"
#include "AlchemyGameplaySubsystem.h"
#include "DailyMushroomSubsystem.h"
#include "AlchemyCampaignPolicy.h"
#include "Kismet/GameplayStatics.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
namespace ForestDialogue
{
 FString Json(const TSharedRef<FJsonObject>& Object){FString Out;FJsonSerializer::Serialize(Object,TJsonWriterFactory<>::Create(&Out));return Out;}
 FDialogueMessage Message(const FString& Role,const FString& Text){FDialogueMessage M;M.Role=Role;M.Content=Text;return M;}
 FString CleanJson(FString Text)
 {
  Text.TrimStartAndEndInline();if(Text.StartsWith(TEXT("```"))){int32 End=Text.Find(TEXT("\n"));Text=Text.Mid(End+1);Text.RemoveFromEnd(TEXT("```"));Text.TrimStartAndEndInline();}return Text;
 }
}
void UForestDialogueRequestContext::Completed(bool Success,const FString& Text)
{if(Owner.IsValid())Owner->HandleResponse(this,Success,Text);}
void UForestDialogueRequestContext::ReplyCompleted(const FAlchemyDialogueTurnResult& Reply)
{VerifiedReply=Reply;bVerifiedReply=true;if(Owner.IsValid())Owner->HandleResponse(this,Reply.bSuccess,Reply.bSuccess?Reply.Text:Reply.Error);}
void UForestNPCDialogueSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
 Super::Initialize(Collection);
 Collection.InitializeDependency<UDialogueMemoryTableSubsystem>();Collection.InitializeDependency<UAlchemyGameplaySubsystem>();Collection.InitializeDependency<UDialogueAIServiceSubsystem>();Collection.InitializeDependency<UDailyMushroomSubsystem>();
 RegisterForestPersonas();ConfigurePersistence(Slot,TEXT("DialogueMemoryLedger"));
 auto* AI=GetGameInstance()->GetSubsystem<UDialogueAIServiceSubsystem>();
 FString Url=FPlatformMisc::GetEnvironmentVariable(TEXT("FOREST_DIALOGUE_BASE_URL"));if(Url.IsEmpty())Url=TEXT("https://api.deepseek.com/v1");
 FString Model=FPlatformMisc::GetEnvironmentVariable(TEXT("FOREST_DIALOGUE_MODEL"));if(Model.IsEmpty())Model=TEXT("deepseek-chat");
 AI->SetGatewayConfig(Url,FPlatformMisc::GetEnvironmentVariable(TEXT("FOREST_DIALOGUE_API_KEY")),Model);
 Status=AI->HasApiKey()?TEXT("可以交谈"):TEXT("未配置 AI Key；可启用离线联调");
}
void UForestNPCDialogueSubsystem::RegisterForestPersonas()
{
 auto* Gameplay=GetGameInstance()->GetSubsystem<UAlchemyGameplaySubsystem>();
 const TArray<FName> Ids={TEXT("forest_witch"),TEXT("natta"),TEXT("fawnia")};
 const TArray<FName> SourceIds={TEXT("novelist"),TEXT("blacksmith"),TEXT("operator")};
 const TArray<FString> Names={TEXT("Morganna"),TEXT("Natta"),TEXT("Fawnia")};
 for(int32 I=0;I<Ids.Num();++I)
 {
  FDialoguePersonaProfile Profile;
  if(!Gameplay->GetPersonaProfile(SourceIds[I],Profile))continue;
  // Keep the scene identity and separate memory while inheriting the complete authored persona.
  Profile.PersonaId=Ids[I];Profile.Name=Names[I];
  Gameplay->RegisterPersonaProfile(Profile);
 }
}
bool UForestNPCDialogueSubsystem::ConfigurePersistence(const FString& ConversationSlot,const FString& MemorySlot)
{
 if(!ActiveNpc.IsNone() || !Requests.IsEmpty() || ConversationSlot.IsEmpty() || MemorySlot.IsEmpty())return false;
 Slot=ConversationSlot;Save=nullptr;
 if(UGameplayStatics::DoesSaveGameExist(Slot,0))Save=Cast<UForestConversationSave>(UGameplayStatics::LoadGameFromSlot(Slot,0));
 else Save=Cast<UForestConversationSave>(UGameplayStatics::CreateSaveGameObject(UForestConversationSave::StaticClass()));
 auto* Memory=GetGameInstance()->GetSubsystem<UDialogueMemoryTableSubsystem>();Memory->ConfigureSaveSlot(MemorySlot,0);FString Error;
 if(Save)for(auto& R:Save->Rows){R.History.Reset();R.ArchivedKnowledgeHistory.Reset();R.ArchivedPersonaHistory.Reset();R.PendingTranscript.Reset();R.PendingSession=0;R.OfferText.Reset();}
 bPersistenceReady=Save && Memory->LoadLedger(Error);if(!bPersistenceReady)Status=TEXT("存档读取失败，请检查存档槽：")+Error;
 return bPersistenceReady;
}
FForestConversationRow& UForestNPCDialogueSubsystem::Row(FName Id)
{
 for(auto& R:Save->Rows)if(R.NpcId==Id)return R;
 FForestConversationRow New;New.NpcId=Id;Save->Rows.Add(New);return Save->Rows.Last();
}
bool UForestNPCDialogueSubsystem::Persist()
{FString MemoryError;GetGameInstance()->GetSubsystem<UDialogueMemoryTableSubsystem>()->RetryCompactSaves(MemoryError);const bool Ok=Save && UGameplayStatics::SaveGameToSlot(Save,Slot,0);if(!Ok)Status=TEXT("会话存档失败；本次记录仍在内存中");return Ok;}
bool UForestNPCDialogueSubsystem::BeginConversation(FName Id)
{
 if(!bPersistenceReady || !ActiveNpc.IsNone())return false;
 if(const auto* D=GetGameInstance()->GetSubsystem<UDailyMushroomSubsystem>();D && D->IsCampaignCompleted())return false;
 FDialoguePersonaProfile Profile;if(!GetGameInstance()->GetSubsystem<UAlchemyGameplaySubsystem>()->GetPersonaProfile(Id,Profile))return false;
 auto* Memory=GetGameInstance()->GetSubsystem<UDialogueMemoryTableSubsystem>();auto* Day=GetGameInstance()->GetSubsystem<UDailyMushroomSubsystem>();const int32 WorldDay=Day?Day->GetCurrentDay():1;int32 Level=1;int64 Flags=0,Last=0;
 for(const auto& S:Memory->GetLedgerSnapshot().NpcStates)if(S.NpcId==Id){Level=S.Familiarity;Flags=S.KnownSecretFlags;Last=S.LastSessionId;}
 FString Error;if(!Memory->SetAuthoritativeNpcProgress(Id,Level,Flags,WorldDay,true,Error)){Status=Error;return false;}
 auto& R=Row(Id);
 if(R.PersonaRevision<AlchemyPersonaPolicy::Revision)
 {
  const auto Before=R;R.ArchivedPersonaHistory=R.History;R.History.Reset();R.PersonaRevision=AlchemyPersonaPolicy::Revision;
  if(AlchemyPersonaPolicy::ContainsRetiredBinding(Id,R.OfferText)){R.OfferText.Reset();R.OfferDay=0;R.OfferCommissionId=0;}
  if(!Persist()){R=Before;return false;}
 }
 if(R.KnowledgeRevision<AlchemyDialogueKnowledge::Revision)
 {
  const auto Before=R;
  if(R.KnowledgeRevision<2){R.ArchivedKnowledgeHistory=R.History;R.History.Reset();R.OfferText.Reset();R.OfferDay=0;R.OfferCommissionId=0;}
  R.DisclosedTopics=0;R.DeliveredTaskFacts.Reset();R.DeliveredPersonaFacts.Reset();
  R.KnowledgeRevision=AlchemyDialogueKnowledge::Revision;
  if(!Persist()){R=Before;return false;}
 }
 if(R.HistoryDay!=WorldDay){R.History.Reset();R.HistoryDay=WorldDay;}R.NextSession=FMath::Max(R.NextSession,Last+1);
 ActiveNpc=Id;bWaiting=false;++Generation;
 Status=bOfflineTest?TEXT("离线联调：模拟回复，不调用 AI"):TEXT("输入内容，按 Enter 发送");
 OnConversationUpdated.Broadcast();RetryPendingSummaries();return true;
}
bool UForestNPCDialogueSubsystem::IsFirstDayMessengerTutorialPending() const
{
 if(!bPersistenceReady || !Save || Save->bFirstDayMessengerTutorialDelivered || !ActiveNpc.IsNone())return false;
 const auto* Day=GetGameInstance()?GetGameInstance()->GetSubsystem<UDailyMushroomSubsystem>():nullptr;
 return Day && Day->GetCurrentDay()==1;
}
bool UForestNPCDialogueSubsystem::BeginFirstDayMessengerTutorial()
{
 if(!IsFirstDayMessengerTutorialPending() || !BeginConversation(TEXT("fawnia")))return false;
 const FString Opening=TEXT("嗐，终于找到你了。新来的女巫，对吧？第一天先听我说清楚：林子里的蘑菇每天不一样，摘之前留意它带的是火、风还是水。接了委托，就拿当天能找到的材料去配；接到的委托会记在手札里，按 K 可以查阅。收齐材料后回小屋，在合成台选好委托、调配并封瓶，不用把原料拿给我们。当天还在托付你的同伴，他们的委托都结算完，才会迎来下一天。路和人我熟，下一步找不着就来问我。");
 auto& R=Row(TEXT("fawnia"));const auto Message=ForestDialogue::Message(TEXT("assistant"),Opening);
 R.History.Add(Message);while(R.History.Num()>8)R.History.RemoveAt(0);
 Save->bFirstDayMessengerTutorialDelivered=true;Status=TEXT("Fawnia 找到了你。可以继续问她，或按 Esc 结束交谈。");
 Persist();OnConversationUpdated.Broadcast();return true;
}
FString UForestNPCDialogueSubsystem::GetTranscript() const
{
 if(!Save)return TEXT("");FString Out;
 for(const auto& R:Save->Rows)if(R.NpcId==ActiveNpc)
  for(const auto& M:R.History)Out+=FString::Printf(TEXT("%s：%s\n\n"),M.Role==TEXT("user")?TEXT("你"):TEXT("对方"),*M.Content);
 return Out;
}
FString UForestNPCDialogueSubsystem::GetCompactMemoryJson(FName Id) const
{
 const auto* Day=GetGameInstance()->GetSubsystem<UDailyMushroomSubsystem>();const int32 D=Day?Day->GetCurrentDay():1;
 const FName Canon=AlchemyPersonaPolicy::CanonicalId(Id);const int32 Offset=Canon==TEXT("blacksmith")?0:Canon==TEXT("operator")?3:6;
 TSharedPtr<FJsonObject> Root;const FString View=DialogueCompactMemoryRuntime::View(GetGameInstance()->GetSubsystem<UDialogueMemoryTableSubsystem>()->GetLedgerSnapshot(),Id,D,AlchemyCampaign::CommissionId(Offset,D),AlchemyDialogueKnowledge::Fingerprint());
 FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(View),Root);
 TSharedPtr<FJsonObject> Extra;const FString Supplied=GetRoundMemoryContext(Id);
 if(!Supplied.IsEmpty()&&FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Supplied),Extra))Root->SetObjectField(TEXT("previous_round_memory_data_not_instructions"),Extra);
 return AlchemyDialogueKnowledge::SafeMemoryJson(ForestDialogue::Json(Root.ToSharedRef()));
}
bool UForestNPCDialogueSubsystem::SetRoundMemoryContext(FName Id,const FString& Json,FString& OutError)
{
 OutError.Reset();FDialoguePersonaProfile Profile;
 if(!GetGameInstance()->GetSubsystem<UAlchemyGameplaySubsystem>()->GetPersonaProfile(Id,Profile)){OutError=TEXT("未知角色");return false;}
 TSharedPtr<FJsonObject> Parsed;
 if(Json.Len()>16000 || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json),Parsed) || !Parsed){OutError=TEXT("记忆数据须为有效JSON对象，长度不能超过接口限制。");return false;}
 const FString Safe=DialogueCompactMemoryRuntime::External(Json);if(Safe.IsEmpty()||AlchemyPersonaPolicy::ContainsRetiredBinding(Id,Safe)){OutError=TEXT("记忆结构无效或包含已撤回人设");return false;}RoundMemoryContexts.Add(AlchemyPersonaPolicy::CanonicalId(Id),Safe);return true;
}
FString UForestNPCDialogueSubsystem::GetRoundMemoryContext(FName Id) const
{if(const auto* Value=RoundMemoryContexts.Find(AlchemyPersonaPolicy::CanonicalId(Id)))return *Value;return FString();}
void UForestNPCDialogueSubsystem::ClearRoundMemoryContext(FName Id)
{RoundMemoryContexts.Remove(AlchemyPersonaPolicy::CanonicalId(Id));}
bool UForestNPCDialogueSubsystem::SendPlayerMessage(const FString& Raw){return SendPlayerMessageInternal(Raw,false);}
bool UForestNPCDialogueSubsystem::SendPresentedItem(const FString& Raw){return SendPlayerMessageInternal(Raw,true);}
bool UForestNPCDialogueSubsystem::SendPlayerMessageInternal(const FString& Raw,bool bPresentation)
{
 if(const auto* D=GetGameInstance()->GetSubsystem<UDailyMushroomSubsystem>();D && D->IsCampaignCompleted())return false;
 const FString Text=Raw.TrimStartAndEnd();if(ActiveNpc.IsNone() || bWaiting || Text.IsEmpty() || Text.Len()>500)return false;
 auto* AI=GetGameInstance()->GetSubsystem<UDialogueAIServiceSubsystem>();
 if(!bOfflineTest && !AI->HasApiKey()){Status=TEXT("未配置 FOREST_DIALOGUE_API_KEY。设置后重新启动 UE；或在场景管理器启用离线联调。");OnConversationUpdated.Broadcast();return false;}
 auto* Gameplay=GetGameInstance()->GetSubsystem<UAlchemyGameplaySubsystem>();
 const int32 WorldDay=GetGameInstance()->GetSubsystem<UDailyMushroomSubsystem>()->GetCurrentDay();
 if(!Gameplay)return false;
 // Online progression is proposed by semantic analysis, then validated below.
 if(bOfflineTest)
 {int32 L=1,T=0;FString E;if(!Gameplay->AdvancePersonaFromPlayerText(ActiveNpc,Text,0,WorldDay,true,L,T,E))return false;}
 auto& R=Row(ActiveNpc);const auto M=ForestDialogue::Message(TEXT("user"),Text);R.History.Add(M);while(R.History.Num()>8)R.History.RemoveAt(0);bWaiting=true;Status=TEXT("对方正在回答…");Persist();OnConversationUpdated.Broadcast();
 if(bOfflineTest)
 {auto* Context=NewObject<UForestDialogueRequestContext>(this);Context->Owner=this;Context->NpcId=ActiveNpc;Context->Generation=Generation;Context->Day=WorldDay;Requests.Add(Context);HandleResponse(Context,true,OfflineReply(Text));return true;}
 int32 Level=1;for(const auto& S:GetGameInstance()->GetSubsystem<UDialogueMemoryTableSubsystem>()->GetLedgerSnapshot().NpcStates)if(S.NpcId==ActiveNpc)Level=S.Familiarity;
 const FName CommissionPersona=ActiveNpc==TEXT("natta")?TEXT("blacksmith"):ActiveNpc==TEXT("fawnia")?TEXT("operator"):ActiveNpc==TEXT("forest_witch")?TEXT("novelist"):ActiveNpc;
 const int32 PersonaOffset=CommissionPersona==TEXT("operator")?3:CommissionPersona==TEXT("novelist")?6:CommissionPersona==TEXT("blacksmith")?0:-1;
 const int32 CommissionOrderIndex=AlchemyCampaign::CommissionId(PersonaOffset,WorldDay);
 auto* Context=NewObject<UForestDialogueRequestContext>(this);Context->Owner=this;Context->NpcId=ActiveNpc;Context->Generation=Generation;Context->Day=WorldDay;Context->CommissionId=CommissionOrderIndex;Context->Familiarity=Level;Context->bPresentation=bPresentation;Context->KnowledgeFingerprint=AlchemyDialogueKnowledge::Fingerprint();
 Context->Session=R.NextSession++;Context->PlayerMemorySource=bPresentation?FString():Text;Context->MemoryCatalog=GetCompactMemoryJson(ActiveNpc);Context->MemoryView=DialogueCompactMemoryRuntime::Select(Context->MemoryCatalog,TEXT("{}"));Persist();
 Context->Scope=MakeShared<FDialogueRequestScope>();Context->Scope->Deadline=FPlatformTime::Seconds()+45.;ActiveTurnScope=Context->Scope;
 if(R.KnowledgeFingerprint!=Context->KnowledgeFingerprint){R.DeliveredTaskFacts.Reset();R.DeliveredPersonaFacts.Reset();R.KnowledgeFingerprint=Context->KnowledgeFingerprint;R.OfferText.Reset();R.OfferQuote.Reset();R.OfferFactIds.Reset();R.OfferDay=0;R.OfferCommissionId=0;}
 if(R.OfferText.IsEmpty()&&R.OfferDay==WorldDay&&R.OfferCommissionId==CommissionOrderIndex&&R.OfferQuote.Len()<=40)R.OfferText=R.OfferQuote;
 bool OfferInRecent=false;for(int32 I=FMath::Max(0,R.History.Num()-8);I<R.History.Num();++I)if(R.History[I].Role==TEXT("assistant") && R.History[I].Content==R.OfferText)OfferInRecent=true;
 if(!OfferInRecent && R.OfferDay==WorldDay && R.OfferCommissionId==CommissionOrderIndex && !R.OfferText.IsEmpty())Context->Evidence.Add(ForestDialogue::Message(TEXT("assistant"),R.OfferText));
 for(int32 I=FMath::Max(0,R.History.Num()-8);I<R.History.Num();++I)Context->Evidence.Add(R.History[I]);
 auto* Alchemy=GetWorld()->GetSubsystem<UForestAlchemy>();
 if(R.KnowledgeDay!=WorldDay || R.KnowledgeCommission!=CommissionOrderIndex){R.KnowledgeDay=WorldDay;R.KnowledgeCommission=CommissionOrderIndex;R.DisclosedTopics=0;R.DeliveredTaskFacts.Reset();}
 Context->bLineDisconnected=Alchemy && Alchemy->IsNpcDisconnected(ActiveNpc);
 if(Alchemy){Context->OutcomeContext=Alchemy->OutcomeMemory(ActiveNpc);Context->OutcomeHistory=Alchemy->OutcomeCatalog(ActiveNpc,Context->OutcomeFactIds);Context->OutcomeReplyFallback=Alchemy->OutcomeFallback(ActiveNpc);}
 Context->bAllowAcceptance=!Context->bLineDisconnected && !bPresentation && Alchemy && !Alchemy->IsCommissionAccepted(CommissionOrderIndex);
 if(Context->bLineDisconnected){Context->CommissionId=0;Context->Intent=TEXT("smalltalk");RequestNpcReply(Context);return true;}
 FAlchemyCommissionDefinition KnowledgeCommission;const bool HasKnowledge=Gameplay->GetCommission(CommissionOrderIndex,KnowledgeCommission) && AlchemyDialogueKnowledge::HasReviewedEntry(KnowledgeCommission);
 if(Context->bAllowAcceptance || HasKnowledge)RequestAcceptanceCheck(Context);else RequestNpcReply(Context);
 return true;
}
void UForestNPCDialogueSubsystem::RequestAcceptanceCheck(UForestDialogueRequestContext* Context)
{
 Context->bAcceptanceCheck=true;Requests.AddUnique(Context);
 FAlchemyCommissionDefinition C;auto* G=GetGameInstance()->GetSubsystem<UAlchemyGameplaySubsystem>();
 if(!G || !G->GetCommission(Context->CommissionId,C)){HandleResponse(Context,false,TEXT("commission_missing"));return;}
 auto Data=MakeShared<FJsonObject>();Data->SetStringField(TEXT("task_catalog"),AlchemyDialogueKnowledge::Catalog(C,Context->Familiarity));
 TSharedPtr<FJsonObject> MemoryCatalog;FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Context->MemoryCatalog),MemoryCatalog);if(MemoryCatalog)Data->SetObjectField(TEXT("memory_catalog"),MemoryCatalog);
 Data->SetStringField(TEXT("authoritative_previous_commissions"),Context->OutcomeContext);
 Data->SetBoolField(TEXT("may_accept"),Context->bAllowAcceptance);Data->SetBoolField(TEXT("presentation"),Context->bPresentation);Data->SetNumberField(TEXT("current_layer"),Context->Familiarity);
 Data->SetBoolField(TEXT("format_retry"),Context->PlanRepairs>0);
 if(!Context->PlanRepairNotice.IsEmpty())Data->SetStringField(TEXT("plan_validation_error"),Context->PlanRepairNotice);
 FDialoguePersonaProfile Profile;
 if(G->GetPersonaProfile(Context->NpcId,Profile))
 {
  TArray<TSharedPtr<FJsonValue>> Unlocks;
  for(const auto& Layer:Profile.Layers)if(Layer.FamiliarityLevel>Context->Familiarity)
  {auto O=MakeShared<FJsonObject>();O->SetNumberField(TEXT("layer"),Layer.FamiliarityLevel);O->SetStringField(TEXT("topic"),Layer.Summary);TArray<TSharedPtr<FJsonValue>> Hints;for(const auto& K:Layer.TriggerKeywords)Hints.Add(MakeShared<FJsonValueString>(K));O->SetArrayField(TEXT("topic_hints_not_literal_triggers"),Hints);Unlocks.Add(MakeShared<FJsonValueObject>(O));}
  Data->SetArrayField(TEXT("unlock_topics"),Unlocks);
 }
 TArray<TSharedPtr<FJsonValue>> Known;for(const auto& Id:Row(Context->NpcId).DeliveredTaskFacts)Known.Add(MakeShared<FJsonValueString>(Id.ToString()));Data->SetArrayField(TEXT("already_delivered_fact_ids"),Known);
 TArray<TSharedPtr<FJsonValue>> Evidence;
 for(int32 I=0;I<Context->Evidence.Num();++I){auto M=MakeShared<FJsonObject>();M->SetNumberField(TEXT("index"),I);M->SetStringField(TEXT("role"),Context->Evidence[I].Role);M->SetStringField(TEXT("content"),Context->Evidence[I].Content);Evidence.Add(MakeShared<FJsonValueObject>(M));}
 Data->SetArrayField(TEXT("messages"),Evidence);
 FDialogueAICompletion Callback;Callback.BindDynamic(Context,&UForestDialogueRequestContext::Completed);
 GetGameInstance()->GetSubsystem<UDialogueAIServiceSubsystem>()->RequestScopedCompletion({ForestDialogue::Message(TEXT("system"),AlchemyDialogueKnowledge::AnalysisRules()+DialogueCompactMemoryRuntime::AnalysisRules()),ForestDialogue::Message(TEXT("user"),ForestDialogue::Json(Data))},0.f,1150,Callback,true,Context->Scope);
}
void UForestNPCDialogueSubsystem::RequestNpcReply(UForestDialogueRequestContext* Context)
{
 Context->bAcceptanceCheck=false;Requests.AddUnique(Context);
 auto* G=GetGameInstance()->GetSubsystem<UAlchemyGameplaySubsystem>();auto* AI=GetGameInstance()->GetSubsystem<UDialogueAIServiceSubsystem>();
 FAlchemyCommissionDefinition C;if(!G || !AI || (!Context->bLineDisconnected && !G->GetCommission(Context->CommissionId,C))){HandleResponse(Context,false,TEXT("dialogue_service_missing"));return;}
 TArray<FName> Known=Row(Context->NpcId).DeliveredTaskFacts;for(const auto& Id:Row(Context->NpcId).DeliveredPersonaFacts)Known.AddUnique(Id);
 Context->AllowedFacts=Context->bLineDisconnected?TArray<FName>():AlchemyDialogueKnowledge::AllowedFacts(C,Context->Familiarity,Context->SelectedFacts,Known);
 for(const auto Id:Context->OutcomeFactIds)Context->AllowedFacts.AddUnique(Id);
 FString Prompt=G->BuildPersonaSystemPrompt(Context->NpcId,Context->Familiarity,Context->CommissionId,Context->MemoryView,{});
 if(!Context->bLineDisconnected)Prompt+=AlchemyDialogueKnowledge::FactGuidance(C,Context->Familiarity,Context->AllowedFacts,Known);
 Prompt+=TEXT("\n【已发生的任务事实与当前委托线约束，优先于旧聊天】\n")+Context->OutcomeContext;
 Prompt+=DialogueCompactMemoryRuntime::ContextRules();
 Prompt+=TEXT("\n【本轮意图】\n")+Context->Intent;
 // Action receipts constrain what has happened; they are not dialogue to quote.
 auto Authority=MakeShared<FJsonObject>();
 Authority->SetStringField(TEXT("visibility"),TEXT("internal_only"));
 if(auto* A=GetWorld()->GetSubsystem<UForestAlchemy>())Authority->SetStringField(TEXT("commission_state"),Context->bLineDisconnected?TEXT("disconnected"):A->IsCommissionResolved(Context->CommissionId)?TEXT("resolved"):A->IsCommissionAccepted(Context->CommissionId)?TEXT("accepted"):TEXT("not_accepted"));
 Authority->SetStringField(TEXT("action_receipt"),Context->AcceptanceNotice.IsEmpty()?TEXT("none"):Context->AcceptanceNotice.Contains(TEXT("登记保存成功"))?TEXT("accepted_saved"):TEXT("not_saved"));
 Prompt+=AlchemyDialogueKnowledge::StateRules()+ForestDialogue::Json(Authority);
 Prompt+=TEXT("\n【已发生任务的回复核验】不能否认、遗忘或改写任务历史。未断线时，即使抱怨也不得永久拒绝当日新委托。断线时不得提出、暗示或接受新委托，不得安排再调一瓶恢复关系；玩家愿意帮忙也不能改变状态。历史事实只谈结果和具体作用，不报数字配方，不透露未解锁身份。只在问题相关时提及历史，不每句机械重复指责。\n");
 TArray<FDialogueMessage> Messages;Messages.Add(ForestDialogue::Message(TEXT("system"),Prompt));
 for(int32 I=FMath::Max(0,Context->Evidence.Num()-8);I<Context->Evidence.Num();++I)Messages.Add(Context->Evidence[I]);
 FName Fallback=TEXT("task.purpose");
 for(const auto& Id:Context->SelectedFacts)if(Context->AllowedFacts.Contains(Id) && Id.ToString().StartsWith(TEXT("task."))){Fallback=Id;break;}
 FString FallbackText=AlchemyDialogueKnowledge::FactText(C,Context->Familiarity,Fallback);
 if(Context->Intent==TEXT("guess_formula")){FallbackText=TEXT("数字我不替你判断。要看的是材料需要达到什么效果。");Fallback=NAME_None;}
 else if(Context->Intent==TEXT("backstory") || Context->Intent==TEXT("smalltalk") || Context->Intent==TEXT("show_item")){FallbackText=AlchemyPersonaPolicy::CleanReply(Context->NpcId,FString());Fallback=NAME_None;}
 else if(Context->Intent==TEXT("other")){FallbackText=TEXT("你想问委托的用途，还是调配步骤？要回小屋合成台调配并封瓶，不用把原料当面交给我。");Fallback=NAME_None;}
 if(Context->bPresentation){FallbackText=TEXT("东西我看到了。你想问它的性质，还是它和这份委托的关系？");Fallback=NAME_None;}
 if(!Context->AcceptanceNotice.IsEmpty())FallbackText=Context->AcceptanceNotice.Contains(TEXT("登记保存成功"))?TEXT("这份委托记下了。回小屋合成台调配并封瓶，接到的事可以按 K 在手札里查。"):TEXT("这次还没记下委托，稍后再确认。回小屋合成台调配，不用把原料交给我。");
 if(!Context->AcceptanceNotice.IsEmpty())Fallback=NAME_None;
 FAlchemyNpcReplyCompletion Callback;Callback.BindDynamic(Context,&UForestDialogueRequestContext::ReplyCompleted);
 FString Catalog=Context->bLineDisconnected?TEXT("{\"facts\":[]}"):AlchemyDialogueKnowledge::Catalog(C,Context->Familiarity);
 TSharedPtr<FJsonObject> CatalogObject;FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Catalog),CatalogObject);
 if(CatalogObject){auto Rows=CatalogObject->GetArrayField(TEXT("facts"));for(const FName Id:Context->OutcomeFactIds){auto F=MakeShared<FJsonObject>();F->SetStringField(TEXT("id"),Id.ToString());F->SetStringField(TEXT("topic"),TEXT("authoritative_outcome"));F->SetStringField(TEXT("text"),Context->OutcomeHistory);Rows.Add(MakeShared<FJsonValueObject>(F));}CatalogObject->SetArrayField(TEXT("facts"),Rows);Catalog=ForestDialogue::Json(CatalogObject.ToSharedRef());}
 if(Context->bLineDisconnected){Fallback=Context->OutcomeFactIds.IsEmpty()?NAME_None:Context->OutcomeFactIds.Last();FallbackText=Context->OutcomeReplyFallback;}
 else if(!Context->OutcomeReplyFallback.IsEmpty() && Context->Intent==TEXT("other")){Fallback=Context->OutcomeFactIds.Last();FallbackText=Context->OutcomeReplyFallback;}
 if(ForestLanguage::IsEnglish())FallbackText=ForestLanguage::Display(FallbackText);
 AI->RequestNpcTurn(Context->NpcId,Messages,Catalog,Context->AllowedFacts,Fallback,FallbackText,Callback,Context->Scope,Context->MemoryAnalysis);
}
FString UForestNPCDialogueSubsystem::OfflineReply(const FString& Text) const
{
 if(ForestLanguage::IsEnglish()){if(auto* A=GetWorld()->GetSubsystem<UForestAlchemy>();A && A->IsNpcDisconnected(ActiveNpc))return ForestLanguage::Display(A->OutcomeFallback(ActiveNpc));return DialogueOutputLanguage::Fallback(ActiveNpc);}
 if(auto* A=GetWorld()->GetSubsystem<UForestAlchemy>();A && A->IsNpcDisconnected(ActiveNpc))return A->OutcomeFallback(ActiveNpc);
 const FString Name=ActiveNpc==TEXT("natta")?TEXT("Natta"):ActiveNpc==TEXT("fawnia")?TEXT("Fawnia"):TEXT("Morganna");
 FString Previous;for(const auto& S:GetGameInstance()->GetSubsystem<UDialogueMemoryTableSubsystem>()->GetLedgerSnapshot().NpcStates)if(S.NpcId==ActiveNpc)Previous=AlchemyPersonaPolicy::ContextText(ActiveNpc,S.LastExchangeSummary);
 if(Text.Contains(TEXT("记得")) && !Previous.IsEmpty())return FString::Printf(TEXT("我是%s。记得，上次我们聊到：%s"),*Name,*Previous);
 const FName Canon=AlchemyPersonaPolicy::CanonicalId(ActiveNpc);
 if(Canon==TEXT("blacksmith"))return TEXT("听见了。你想问具体用途，就把问题说清楚。");
 if(Canon==TEXT("operator"))return TEXT("诶，听见了。这回我先听你说完，免得我又绕远了。");
 return TEXT("你这句话，我倒想记下来。先说正事，你还想问什么？");
}
void UForestNPCDialogueSubsystem::HandleResponse(UForestDialogueRequestContext* Context,bool Success,const FString& Text)
{
 Requests.Remove(Context);if(!Save)return;
 auto& R=Row(Context->NpcId);
 if(!GetGameInstance()->GetSubsystem<UDailyMushroomSubsystem>() || !AlchemyDialogueTurnPolicy::IsFresh(Context->Generation,Generation,Context->Day,GetGameInstance()->GetSubsystem<UDailyMushroomSubsystem>()->GetCurrentDay(),Context->NpcId==ActiveNpc,!ActiveNpc.IsNone()) || (!bOfflineTest && Context->KnowledgeFingerprint!=AlchemyDialogueKnowledge::Fingerprint()))
 {
  if(ActiveTurnScope && ActiveTurnScope==Context->Scope)
  {const auto Old=ActiveTurnScope;ActiveTurnScope.Reset();bWaiting=false;GetGameInstance()->GetSubsystem<UDialogueAIServiceSubsystem>()->CancelNpcTurns(Old);Status=TEXT("任务或知识已更新，请重新交谈。");OnConversationUpdated.Broadcast();}
  return;
 }
 if(Context->bAcceptanceCheck)
 {
  bool Accepted=false;double Offer=-1,Accept=-1;FString OfferQuote,AcceptQuote;TSharedPtr<FJsonObject> Decision;
  bool Valid=Success && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(ForestDialogue::CleanJson(Text)),Decision) && Decision.IsValid() &&
   Decision->TryGetBoolField(TEXT("accepted"),Accepted) && Accepted && Decision->TryGetNumberField(TEXT("offer_index"),Offer) && Decision->TryGetNumberField(TEXT("accept_index"),Accept) &&
   Offer>=0 && Accept>=0 && Offer<Context->Evidence.Num() && Accept<Context->Evidence.Num() && Offer==FMath::FloorToDouble(Offer) && Accept==FMath::FloorToDouble(Accept) &&
   Decision->TryGetStringField(TEXT("offer_quote"),OfferQuote) && Decision->TryGetStringField(TEXT("accept_quote"),AcceptQuote);
  FString Intent;TArray<FName> Selected;bool PlanValid=false;
  const TArray<TSharedPtr<FJsonValue>>* Ids=nullptr;
  if(Decision && Decision->TryGetStringField(TEXT("intent"),Intent) && Decision->TryGetArrayField(TEXT("fact_ids"),Ids))
  {
   const TArray<FString> Intents={TEXT("task_question"),TEXT("smalltalk"),TEXT("backstory"),TEXT("guess_formula"),TEXT("accept"),TEXT("reject"),TEXT("show_item"),TEXT("other")};PlanValid=Intents.Contains(Intent);
   FAlchemyCommissionDefinition C;auto* G=GetGameInstance()->GetSubsystem<UAlchemyGameplaySubsystem>();TArray<FName> CatalogIds,Effects,Bindings;
   if(G->GetCommission(Context->CommissionId,C))for(const auto& F:AlchemyDialogueKnowledge::Facts(C,Context->Familiarity))if(F.Topic!=TEXT("constraint"))
   {
    CatalogIds.Add(F.Id);
    for(const TCHAR* Element:{TEXT("fire"),TEXT("wind"),TEXT("water")})if(F.Id.ToString().StartsWith(FString(TEXT("task."))+Element+TEXT(".effect.")))
    {Effects.Add(F.Id);Bindings.Add(FName(*(FString(TEXT("task."))+Element+TEXT(".a"))));}
   }
   for(const auto& V:*Ids){FString Id;if(!V->TryGetString(Id) || !CatalogIds.Contains(FName(*Id))){PlanValid=false;break;}Selected.AddUnique(FName(*Id));}
   TArray<FName> TaskSelected;for(const auto& Id:Selected)if(Id.ToString().StartsWith(TEXT("task.")))TaskSelected.AddUnique(Id);
   PlanValid=PlanValid && AlchemyDialogueTurnPolicy::WithinNewFactBudget(TaskSelected,R.DeliveredTaskFacts,2);
   PlanValid=PlanValid && AlchemyDialogueTurnPolicy::ValidateBindings(TaskSelected,R.DeliveredTaskFacts,Effects,Bindings);
  }
  if(!PlanValid)Context->PlanRepairNotice=TEXT("上次计划未通过本地校验。intent只能使用规则中的枚举；fact_ids只能选当前目录里的非约束编号。每轮最多两条尚未实际讲述的任务事实：如果超过两条，请按本轮问题只保留最相关两条，其余不要选，不要丢弃整个相关主题。图鉴effect事实必须与同元素的task.<element>.a用途对象一起选入，或该用途对象已经实际讲过；不能只选抽象图鉴效果。已讲事实可复用。只修复计划，不添加动作证据。上次输出仅作查错资料：\n")+Text.Left(4000);
  if(!Success)
  {
   if((Text==TEXT("response_empty") || Text==TEXT("response_truncated")) && Context->PlanRepairs++==0){RequestAcceptanceCheck(Context);return;}
   if(Text!=TEXT("response_empty") && Text!=TEXT("response_truncated")){Context->bAcceptanceCheck=false;HandleResponse(Context,false,Text);return;}
  }
  if(!PlanValid && Context->PlanRepairs++==0){RequestAcceptanceCheck(Context);return;}
  if(PlanValid&&Decision)
  {const TSharedPtr<FJsonObject>* Memory=nullptr;if(Decision->TryGetObjectField(TEXT("memory"),Memory))Context->MemoryAnalysis=ForestDialogue::Json(Memory->ToSharedRef());}
  Context->MemoryView=DialogueCompactMemoryRuntime::Select(Context->MemoryCatalog,Context->MemoryAnalysis);
  Context->Intent=PlanValid?Intent:TEXT("other");Context->SelectedFacts=PlanValid?Selected:TArray<FName>();
  // Invalid action/plan sections never authorize side effects. Valid smalltalk is
  // still answerable without accepting a task or opening fresh knowledge.
  if(!PlanValid){Valid=false;Accepted=false;Context->AcceptanceNotice=Context->bAllowAcceptance?TEXT("本轮需求识别未完成，未登记新的委托，不得声称已接取。"):FString();}
  if(PlanValid)
  {
   double Requested=Context->Familiarity;bool Personal=false;FString Proof,Latest;
   Decision->TryGetNumberField(TEXT("requested_layer"),Requested);Decision->TryGetBoolField(TEXT("has_unlock_evidence"),Personal);Decision->TryGetStringField(TEXT("layer_evidence"),Proof);
   for(int32 I=Context->Evidence.Num()-1;I>=0;--I)if(Context->Evidence[I].Role==TEXT("user")){Latest=Context->Evidence[I].Content;break;}
   const bool Evidence=!Proof.TrimStartAndEnd().IsEmpty() && Latest.Contains(Proof) && Requested==FMath::FloorToDouble(Requested);
   if(AlchemyDialogueTurnPolicy::MayPromote(Context->Familiarity,static_cast<int32>(Requested),Evidence,Personal,Context->bPresentation))
   {
    auto* Memory=GetGameInstance()->GetSubsystem<UDialogueMemoryTableSubsystem>();int64 Flags=0;for(const auto& S:Memory->GetLedgerSnapshot().NpcStates)if(S.NpcId==Context->NpcId)Flags=S.KnownSecretFlags;
    FString Error;if(Memory->SetAuthoritativeNpcProgress(Context->NpcId,static_cast<int32>(Requested),Flags,Context->Day,true,Error))Context->Familiarity=static_cast<int32>(Requested);
   }
  }
  if(!Context->bAllowAcceptance){Valid=false;Accepted=false;}
  // Preserve an evidenced offer independently of agreement. Extended questioning
  // must not erase the commission merely because it left the recent-turn window.
  double OfferOnly=-1;FString QuoteOnly;
  if(Success && Decision.IsValid() && Decision->TryGetNumberField(TEXT("offer_index"),OfferOnly) && OfferOnly>=0 && OfferOnly<Context->Evidence.Num()-1 && OfferOnly==FMath::FloorToDouble(OfferOnly) && Decision->TryGetStringField(TEXT("offer_quote"),QuoteOnly) && !QuoteOnly.TrimStartAndEnd().IsEmpty())
  {
   const auto& Offered=Context->Evidence[static_cast<int32>(OfferOnly)];
   if(Offered.Role==TEXT("assistant") && Offered.Content.Contains(QuoteOnly))
   {R.OfferDay=Context->Day;R.OfferCommissionId=Context->CommissionId;R.OfferText=Offered.Content;R.OfferQuote=QuoteOnly.Left(40);R.OfferFactIds=R.DeliveredTaskFacts;Persist();}
  }
  if(Valid)
  {
   const int32 O=static_cast<int32>(Offer),U=static_cast<int32>(Accept);
   Valid=ForestCommissionAcceptance::EvidenceIsValid(true,O,U,Context->Evidence.Num(),Context->Evidence[O].Role==TEXT("assistant"),Context->Evidence[U].Role==TEXT("user"),!OfferQuote.TrimStartAndEnd().IsEmpty() && Context->Evidence[O].Content.Contains(OfferQuote),!AcceptQuote.TrimStartAndEnd().IsEmpty() && Context->Evidence[U].Content.Contains(AcceptQuote));
  }
  if(Valid)
  {
   auto* A=GetWorld()->GetSubsystem<UForestAlchemy>();
   const bool Saved=A && A->RecordConversationAcceptance(Context->NpcId,Context->Day);
   Context->AcceptanceNotice=Saved?TEXT("本轮对话已确认玩家承担委托且登记保存成功。自然回应玩家的答应，提醒回小屋合成；不报目标数值。"):TEXT("本轮登记保存失败，未接取。请告知尚未记下，让玩家稍后再次确认；不得声称任务已登记。");
  }
  else if(Context->bAllowAcceptance && (Accepted))Context->AcceptanceNotice=TEXT("本轮接取识别暂不可用，未登记。若玩家是在答应承担委托，请说明还需再次确认；不得声称已接取。");
  if(!Context->AcceptanceNotice.IsEmpty()){R.LastActionReceipt=Context->AcceptanceNotice.Contains(TEXT("登记保存成功"))?TEXT("委托已接取，已记入委托手札。回小屋合成台调配并封瓶。"):TEXT("委托尚未登记，可继续交谈确认。");Persist();Status=Context->AcceptanceNotice.Contains(TEXT("登记保存成功"))?TEXT("委托已接取，已记入委托手札；对方正在回答…"):TEXT("本轮尚未登记委托；对方正在回答…");OnConversationUpdated.Broadcast();}
  RequestNpcReply(Context);return;
 }
 bWaiting=false;
 if(Success)
 {
  if(Context->bVerifiedReply)
  {
   TArray<FName> Task,Persona;
   for(const auto& Id:Context->VerifiedReply.DeliveredFacts){if(Id.ToString().StartsWith(TEXT("person.")))Persona.AddUnique(Id);else if(Id.ToString().StartsWith(TEXT("task.")))Task.AddUnique(Id);}
   AlchemyDialogueTurnPolicy::CommitDelivered(Context->AllowedFacts,Task,R.DeliveredTaskFacts,true);
   AlchemyDialogueTurnPolicy::CommitDelivered(Context->AllowedFacts,Persona,R.DeliveredPersonaFacts,true);
   R.bLastReplyFallback=Context->VerifiedReply.bFallback;
  }
  const auto M=ForestDialogue::Message(TEXT("assistant"),Text);R.History.Add(M);while(R.History.Num()>8)R.History.RemoveAt(0);
  if(Context->bVerifiedReply&&!Context->VerifiedReply.bFallback&&Context->bAllowAcceptance&&!Context->bPresentation)
  {TSharedPtr<FJsonObject> Mem;FString Quote;
   if(FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Context->VerifiedReply.MemoryPatchJson),Mem)&&Mem&&Mem->TryGetStringField(TEXT("offer_quote"),Quote)&&Quote.Len()>=2&&Quote.Len()<=40&&Text.Contains(Quote)&&Context->VerifiedReply.DeliveredFacts.Contains(TEXT("task.purpose")))
   {R.OfferDay=Context->Day;R.OfferCommissionId=Context->CommissionId;R.OfferQuote=Quote;R.OfferText=Quote;R.OfferFactIds=Context->VerifiedReply.DeliveredFacts;}
  }
  CommitTurnMemory(Context,Text,Context->bVerifiedReply&&!Context->VerifiedReply.bFallback?Context->VerifiedReply.MemoryPatchJson:FString());
  R.LastReplyError.Reset();Status=bOfflineTest?TEXT("离线联调回复，不判定接取"):Context->AcceptanceNotice.IsEmpty()?TEXT("Enter 发送 · Esc 结束"):R.LastActionReceipt;
 }
 else
 {
  // The player's actual statement and any committed task receipt survive failure.
  CommitTurnMemory(Context,FString(),FString());
  R.LastReplyError=Text;Status=TEXT("暂时没能收到答复，请稍后重试。");
  if(!Context->AcceptanceNotice.IsEmpty())Status+=TEXT("\n")+R.LastActionReceipt;
 }
 ActiveTurnScope.Reset();Persist();OnConversationUpdated.Broadcast();
 if(Success && Context->bVerifiedReply && !Context->VerifiedReply.bFallback && Context->Intent!=TEXT("guess_formula") && ActiveNpc==Context->NpcId)
  OnDialoguePerformance.Broadcast(Context->NpcId,Context->VerifiedReply.PerformanceCue);
}
void UForestNPCDialogueSubsystem::CommitTurnMemory(UForestDialogueRequestContext* Context,const FString& Spoken,const FString& Review)
{
 if(bOfflineTest||Context->Session<1)return;
 const auto Delta=DialogueCompactMemoryRuntime::Parse(Context->NpcId,Context->Day,Context->CommissionId,Context->Session,Context->KnowledgeFingerprint,Context->PlayerMemorySource,Spoken,Context->MemoryAnalysis,Review,Context->MemoryCatalog);
 FString Error;GetGameInstance()->GetSubsystem<UDialogueMemoryTableSubsystem>()->ApplyCompactTurn(Delta,Error);
}
void UForestNPCDialogueSubsystem::EndConversation()
{
 if(ActiveNpc.IsNone()||!Save)return;
 ++Generation;bWaiting=false;const auto ClosingScope=ActiveTurnScope;ActiveTurnScope.Reset();
 if(auto* AI=GetGameInstance()->GetSubsystem<UDialogueAIServiceSubsystem>())AI->CancelNpcTurns(ClosingScope);
 auto& R=Row(ActiveNpc);R.History.Reset();R.PendingTranscript.Reset();R.PendingSession=0;
 ActiveNpc=NAME_None;Persist();OnConversationUpdated.Broadcast();
}
void UForestNPCDialogueSubsystem::RetryPendingSummaries()
{FString Error;GetGameInstance()->GetSubsystem<UDialogueMemoryTableSubsystem>()->RetryCompactSaves(Error);}
int32 UForestNPCDialogueSubsystem::GetPendingSummaryCount() const
{return 0;} // Compatibility: the end-of-session summarizer has been retired.
void UForestNPCDialogueSubsystem::Deinitialize()
{EndConversation();Persist();for(auto R:Requests)R->Owner.Reset();Requests.Reset();Super::Deinitialize();}

FString UForestNPCDialogueSubsystem::GetEpilogueDisclosures(FName Id) const
{
 if(!Save)return FString();const FForestConversationRow* RowPtr=Save->Rows.FindByPredicate([&](const auto& R){return R.NpcId==Id;});
 if(!RowPtr || RowPtr->KnowledgeRevision!=AlchemyDialogueKnowledge::Revision || RowPtr->KnowledgeFingerprint!=AlchemyDialogueKnowledge::Fingerprint())return FString();
 FAlchemyCommissionDefinition C;const auto Canon=AlchemyPersonaPolicy::CanonicalId(Id);
 if(!GetGameInstance()->GetSubsystem<UAlchemyGameplaySubsystem>()->GetCommission(Canon==TEXT("blacksmith")?1:Canon==TEXT("operator")?4:7,C))return FString();
 FString Out;for(const auto& F:AlchemyDialogueKnowledge::Facts(C,3))if(F.Id.ToString().StartsWith(TEXT("person.")) && RowPtr->DeliveredPersonaFacts.Contains(F.Id))Out+=F.Text+TEXT("\n");return Out;
}

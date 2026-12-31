#include "DialogueAIServiceSubsystem.h"
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#endif

#include "DialogueGatewayPolicy.h"
#include "AlchemyDialogueReplyGate.h"
#include "DialogueOutputLanguage.h"
#include "AlchemyDialogueKnowledge.h"

#include "AlchemyGameplaySubsystem.h"
#include "Dom/JsonObject.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Serialization/JsonSerializer.h"

void UDialogueAIServiceSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    FString Url=FPlatformMisc::GetEnvironmentVariable(TEXT("FOREST_DIALOGUE_BASE_URL")).TrimStartAndEnd();
    if(Url.IsEmpty())Url=DialogueGatewayPolicy::DefaultBase;
    FString Model=FPlatformMisc::GetEnvironmentVariable(TEXT("FOREST_DIALOGUE_MODEL"));
    SetGatewayConfig(Url,FPlatformMisc::GetEnvironmentVariable(TEXT("FOREST_DIALOGUE_API_KEY")),Model);
}

void UDialogueAIServiceSubsystem::SetGatewayConfig(
    const FString& InBaseUrl,
    const FString& InApiKey,
    const FString& InModel)
{
    GatewayBaseUrl = NormalizeBaseUrl(InBaseUrl);
    ApiKey = InApiKey.TrimStartAndEnd();
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
    if(FParse::Param(FCommandLine::Get(),TEXT("ForestLiveJourney")))ApiKey.Reset();
#endif
    GatewayModel = DialogueGatewayPolicy::ModelFor(GatewayBaseUrl,InModel);
}

bool FDialogueRequestScope::IsActive() const
{return !bCancelled && (Deadline<=0 || FPlatformTime::Seconds()<Deadline);}
void FDialogueRequestScope::Cancel()
{bCancelled=true;const auto Pending=Requests;Requests.Reset();for(const auto& Request:Pending)if(Request)Request->CancelRequest();}

void UDialogueAIServiceSubsystem::RequestChatCompletion(
    const TArray<FDialogueMessage>& Messages,
    const float Temperature,
    const int32 MaxTokens,
    FDialogueAICompletion Callback)
{
    RequestScopedCompletion(Messages,Temperature,MaxTokens,Callback,false,nullptr);
}

void UDialogueAIServiceSubsystem::RequestScopedCompletion(const TArray<FDialogueMessage>& Messages,float Temperature,int32 MaxTokens,FDialogueAICompletion Callback,bool bJson,const TSharedPtr<FDialogueRequestScope>& Scope)
{
    if(Scope && !Scope->IsActive()){Callback.ExecuteIfBound(false,TEXT("turn_cancelled_or_expired"));return;}
    if(Scope && Scope->Calls++>=Scope->MaxCalls){Callback.ExecuteIfBound(false,TEXT("turn_request_budget"));return;}
    if (ApiKey.IsEmpty())
    {
        Callback.ExecuteIfBound(false, TEXT("gateway_key_missing"));
        return;
    }

    if (Messages.Num() == 0)
    {
        Callback.ExecuteIfBound(false, TEXT("消息列表不能为空。"));
        return;
    }

    TSharedPtr<FJsonObject> Payload = MakeShared<FJsonObject>();
    Payload->SetStringField(TEXT("model"), GatewayModel);
    // Short, structured game replies need the token budget for visible text.
    // Do not send a provider-specific parameter to other compatible services.
    if(DialogueGatewayPolicy::DisableThinking(GatewayBaseUrl,GatewayModel))
    {
        auto Thinking=MakeShared<FJsonObject>();
        Thinking->SetStringField(TEXT("type"),TEXT("disabled"));
        Payload->SetObjectField(TEXT("thinking"),Thinking);
    }
    Payload->SetNumberField(TEXT("temperature"), FMath::Clamp(Temperature, 0.0f, 2.0f));
    Payload->SetNumberField(TEXT("max_tokens"), FMath::Clamp(MaxTokens, 1, 8192));

    TArray<TSharedPtr<FJsonValue>> JsonMessages;
    for (const FDialogueMessage& Message : Messages)
    {
        TSharedPtr<FJsonObject> JsonMessage = MakeShared<FJsonObject>();
        JsonMessage->SetStringField(TEXT("role"), Message.Role.IsEmpty() ? TEXT("user") : Message.Role);
        JsonMessage->SetStringField(TEXT("content"), Message.Content);
        JsonMessages.Add(MakeShared<FJsonValueObject>(JsonMessage));
    }
    Payload->SetArrayField(TEXT("messages"), JsonMessages);
    if(bJson){auto Format=MakeShared<FJsonObject>();Format->SetStringField(TEXT("type"),TEXT("json_object"));Payload->SetObjectField(TEXT("response_format"),Format);}

    FString Body;
    const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Body);
    if (!FJsonSerializer::Serialize(Payload.ToSharedRef(), Writer))
    {
        Callback.ExecuteIfBound(false, TEXT("无法序列化 DeepSeek 请求。"));
        return;
    }

    const int32 Epoch=GatewayEpoch;
    const TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
    ActiveHttp.Add(Request);
    Request->SetURL(DialogueGatewayPolicy::Endpoint(GatewayBaseUrl));
    Request->SetVerb(TEXT("POST"));
    Request->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
    Request->SetHeader(TEXT("Authorization"), FString::Printf(TEXT("Bearer %s"), *ApiKey));
    Request->SetContentAsString(Body);
    const bool Npc=Scope && Scope->Stage!=EDialogueRequestStage::Other;
    const float Cap=Npc?50.f:35.f;
    const float Timeout=Scope && Scope->Deadline>0?FMath::Clamp(static_cast<float>(Scope->Deadline-FPlatformTime::Seconds()),1.f,Cap):Cap;
    Request->SetTimeout(Timeout);
    // A non-streaming NPC response can take longer than the engine's 30 s
    // inactivity limit. Keep both timers inside the remaining turn budget.
    if(Npc)Request->SetActivityTimeout(Timeout);
    if(Scope)Scope->Requests.Add(Request);
    const TWeakPtr<FDialogueRequestScope> WeakScope=Scope;const bool HasScope=Scope.IsValid();
    const TWeakObjectPtr<UDialogueAIServiceSubsystem> WeakThis(this);
    Request->OnProcessRequestComplete().BindLambda(
        [Callback, WeakThis, WeakScope, HasScope, Epoch](
            FHttpRequestPtr Completed,
            FHttpResponsePtr Response,
            const bool bWasSuccessful)
        {
            if(!WeakThis.IsValid() || WeakThis->GatewayEpoch!=Epoch)return;
            if(!WeakThis->ActiveHttp.Remove(Completed))return;
            if(HasScope)
            {
                const auto Active=WeakScope.Pin();if(!Active)return;Active->Requests.Remove(Completed);
                if(!Active->IsActive()){Callback.ExecuteIfBound(false,TEXT("turn_cancelled_or_expired"));return;}
            }
            if(!bWasSuccessful && Completed && Completed->GetFailureReason()==EHttpFailureReason::TimedOut)
            {Callback.ExecuteIfBound(false,TEXT("gateway_timeout"));return;}
            WeakThis->CompleteRequest(Response, bWasSuccessful, Callback);
        });
    if(!Request->ProcessRequest() && ActiveHttp.Remove(Request))
    {
        if(Scope)Scope->Requests.Remove(Request);
        Callback.ExecuteIfBound(false,TEXT("gateway_network"));
    }
}

void UDialogueAIServiceSubsystem::RequestNpcDialogue(
    const FName PersonaId,
    const int32 Familiarity,
    const int32 CommissionOrderIndex,
    const FString& CompactMemoryJson,
    const TArray<FDialogueMessage>& DialogueHistory,
    FDialogueAICompletion Callback)
{
    UAlchemyGameplaySubsystem* Gameplay = GetGameInstance() ? GetGameInstance()->GetSubsystem<UAlchemyGameplaySubsystem>() : nullptr;
    if (!Gameplay)
    {
        Callback.ExecuteIfBound(false, TEXT("AlchemyGameplaySubsystem 不可用。"));
        return;
    }

    TArray<FDialogueMessage> Messages;
    FDialogueMessage SystemMessage;
    SystemMessage.Role = TEXT("system");
    SystemMessage.Content = Gameplay->BuildPersonaSystemPrompt(
        PersonaId,
        Familiarity,
        CommissionOrderIndex,
        CompactMemoryJson,
        {});
    Messages.Add(SystemMessage);

    for (int32 Index=FMath::Max(0,DialogueHistory.Num()-8);Index<DialogueHistory.Num();++Index)
    {
        if(DialogueHistory[Index].Role!=TEXT("assistant") || AlchemyDialogueKnowledge::IsSafeReply(DialogueHistory[Index].Content))Messages.Add(DialogueHistory[Index]);
    }

    FAlchemyCommissionDefinition Commission;FString Facts,Purpose;TArray<FName> Allowed;
    if(!Gameplay->GetCommission(CommissionOrderIndex,Commission))
    {
        Callback.ExecuteIfBound(false,TEXT("commission_missing"));
        return;
    }
    Facts=AlchemyDialogueKnowledge::Catalog(Commission,Familiarity);Purpose=AlchemyDialogueKnowledge::Intro(Commission);Allowed=AlchemyDialogueKnowledge::AllowedFacts(Commission,Familiarity,{},{});Messages[0].Content+=AlchemyDialogueKnowledge::FactGuidance(Commission,Familiarity,Allowed,{});
    RequestReviewedNpcMessages(PersonaId,Messages,Callback,Facts,Purpose,Allowed);
}

void UDialogueAIServiceSubsystem::RequestReviewedNpcMessages(FName PersonaId,const TArray<FDialogueMessage>& Messages,FDialogueAICompletion Callback,const FString& CommissionFacts,const FString& PurposeFallback,const TArray<FName>& Allowed)
{
    if(Messages.IsEmpty() || Messages[0].Role!=TEXT("system") || Messages[0].Content.IsEmpty()){Callback.ExecuteIfBound(false,TEXT("npc_prompt_missing"));return;}
    auto* Gate=NewObject<UAlchemyDialogueReplyGate>(this);Gate->Service=this;Gate->LegacyResult=Callback;Gate->Messages=Messages;Gate->PersonaId=PersonaId;
    Gate->CommissionFacts=CommissionFacts;
    Gate->PurposeFallback=PurposeFallback;Gate->FallbackFact=TEXT("task.purpose");Gate->AllowedFacts=Allowed;if(Gate->AllowedFacts.IsEmpty())Gate->AllowedFacts.Add(TEXT("task.purpose"));
    Gate->bStructured=true;Gate->bEnglish=DialogueOutputLanguage::English();Gate->Messages[0].Content+=AlchemyDialogueKnowledge::GenerationRules();
    Gate->Scope=MakeShared<FDialogueRequestScope>();Gate->Scope->Deadline=FPlatformTime::Seconds()+DialogueGatewayPolicy::NpcTurnSeconds;
    for(int32 I=Messages.Num()-1;I>=0;--I)if(Messages[I].Role==TEXT("user")){Gate->PlayerText=Messages[I].Content;break;}
    NpcReplyGates.Add(Gate);Gate->Send();
}

void UDialogueAIServiceSubsystem::RequestNpcTurn(FName PersonaId,const TArray<FDialogueMessage>& Messages,const FString& Catalog,const TArray<FName>& Allowed,FName FallbackFact,const FString& FallbackText,FAlchemyNpcReplyCompletion Callback,const TSharedPtr<FDialogueRequestScope>& Scope,const FString& ProposedPlayerMemory,const FString& ExperienceCatalog)
{
 if(Messages.IsEmpty() || Messages[0].Role!=TEXT("system")){FAlchemyDialogueTurnResult R;R.Error=TEXT("npc_prompt_missing");Callback.ExecuteIfBound(R);return;}
 auto* Gate=NewObject<UAlchemyDialogueReplyGate>(this);Gate->Service=this;Gate->Result=Callback;Gate->Messages=Messages;Gate->Messages[0].Content+=AlchemyDialogueKnowledge::GenerationRules();Gate->PersonaId=PersonaId;
 Gate->ExperienceCatalog=ExperienceCatalog;
 Gate->ProposedPlayerMemory=ProposedPlayerMemory;Gate->CommissionFacts=Catalog;Gate->AllowedFacts=Allowed;Gate->FallbackFact=FallbackFact;Gate->PurposeFallback=FallbackText;Gate->Scope=Scope;Gate->bStructured=true;Gate->bEnglish=DialogueOutputLanguage::English();
 for(int32 I=Messages.Num()-1;I>=0;--I)if(Messages[I].Role==TEXT("user")){Gate->PlayerText=Messages[I].Content;break;}
 NpcReplyGates.Add(Gate);Gate->Send();
}
void UDialogueAIServiceSubsystem::CancelNpcTurns(TSharedPtr<FDialogueRequestScope> Scope)
{
 if(!Scope)return;
 // Mark cancelled before invoking HTTP/gate callbacks. Both may synchronously
 // re-enter this service or clear the caller's ActiveTurnScope.
 Scope->Cancel();
 const auto Gates=NpcReplyGates;
 for(const auto& Gate:Gates)if(Gate && Gate->Scope==Scope)Gate->Finish(false,TEXT("turn_cancelled"));
}

void UDialogueAIServiceSubsystem::ReleaseNpcReplyGate(UAlchemyDialogueReplyGate* Gate){NpcReplyGates.Remove(Gate);}

void UDialogueAIServiceSubsystem::RequestWorldConsequence(
    const int32 CommissionOrderIndex,
    const FAlchemyEvaluationResult& Evaluation,
    const FString& CompactMemoryJson,
    FDialogueAICompletion Callback)
{
    UAlchemyGameplaySubsystem* Gameplay = GetGameInstance() ? GetGameInstance()->GetSubsystem<UAlchemyGameplaySubsystem>() : nullptr;
    if (!Gameplay)
    {
        Callback.ExecuteIfBound(false, TEXT("AlchemyGameplaySubsystem 不可用。"));
        return;
    }

    FDialogueMessage Message;
    Message.Role = TEXT("user");
    Message.Content = Gameplay->BuildWorldConsequencePrompt(CommissionOrderIndex, Evaluation, CompactMemoryJson);
    if (Message.Content.IsEmpty())
    {
        Callback.ExecuteIfBound(false, TEXT("commission_missing"));
        return;
    }
    TArray<FDialogueMessage> Messages;
    Messages.Add(Message);
    RequestChatCompletion(Messages, 0.7f, 500, Callback);
}

void UDialogueAIServiceSubsystem::CompleteRequest(
    const TSharedPtr<IHttpResponse, ESPMode::ThreadSafe>& Response,
    const bool bWasSuccessful,
    FDialogueAICompletion Callback) const
{
    // Never propagate the provider's raw error body to game state or Slate.
    // Some platforms also set bWasSuccessful=false for HTTP errors.
    const int32 Status=Response.IsValid()?Response->GetResponseCode():0;
    if(Status>=300 && Status<=599)
    {
        Callback.ExecuteIfBound(false,FString::Printf(TEXT("gateway_http_%d"),Status));
        return;
    }
    if (!bWasSuccessful || Status<200 || Status>=300)
    {
        Callback.ExecuteIfBound(false,TEXT("gateway_network"));
        return;
    }

    TSharedPtr<FJsonObject> Root;
    const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Response->GetContentAsString());
    if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
    {
        Callback.ExecuteIfBound(false, TEXT("gateway_invalid_json"));
        return;
    }

    const TArray<TSharedPtr<FJsonValue>>* Choices = nullptr;
    if (!Root->TryGetArrayField(TEXT("choices"), Choices) || !Choices || Choices->Num() == 0 ||
        !(*Choices)[0].IsValid() || (*Choices)[0]->Type != EJson::Object)
    {
        Callback.ExecuteIfBound(false, TEXT("gateway_invalid_response"));
        return;
    }

    const TSharedPtr<FJsonObject> ChoiceObject = (*Choices)[0]->AsObject();
    FString FinishReason;if(ChoiceObject && ChoiceObject->TryGetStringField(TEXT("finish_reason"),FinishReason) && FinishReason==TEXT("length")){Callback.ExecuteIfBound(false,TEXT("response_truncated"));return;}
    const TSharedPtr<FJsonObject>* MessageObject = nullptr;
    if (!ChoiceObject.IsValid() || !ChoiceObject->TryGetObjectField(TEXT("message"), MessageObject) ||
        !MessageObject || !MessageObject->IsValid())
    {
        Callback.ExecuteIfBound(false, TEXT("gateway_invalid_response"));
        return;
    }

    FString Content;
    if (!(*MessageObject)->TryGetStringField(TEXT("content"), Content))
    {
        Callback.ExecuteIfBound(false, TEXT("gateway_invalid_response"));
        return;
    }

    Content.TrimStartAndEndInline();if(Content.IsEmpty()){Callback.ExecuteIfBound(false,TEXT("response_empty"));return;}
    Callback.ExecuteIfBound(true, Content);
}

void UDialogueAIServiceSubsystem::CancelAllRequests()
{
 ++GatewayEpoch;NpcReplyGates.Reset();const auto Pending=ActiveHttp;ActiveHttp.Reset();for(const auto& R:Pending)if(R)R->CancelRequest();
}
void UDialogueAIServiceSubsystem::Deinitialize(){CancelAllRequests();ApiKey.Reset();Super::Deinitialize();}

void UDialogueAIServiceSubsystem::ConfigureForSession(const FString& Url,const FString& Model,const FString& ReplacementKey)
{const FString Key=ReplacementKey.TrimStartAndEnd().IsEmpty()?(NormalizeBaseUrl(Url)==GatewayBaseUrl?ApiKey:FString()):ReplacementKey;SetGatewayConfig(Url,Key,Model);}

FString UDialogueAIServiceSubsystem::NormalizeBaseUrl(const FString& Url)
{FString Out=Url.TrimStartAndEnd();while(Out.RemoveFromEnd(TEXT("/"))){}Out.RemoveFromEnd(TEXT("/chat/completions"));while(Out.RemoveFromEnd(TEXT("/"))){}return Out;}

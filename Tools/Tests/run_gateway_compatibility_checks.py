#!/usr/bin/env python3
"""Run the actual gateway policy and player-facing error mapping without UE or HTTP."""
from pathlib import Path
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
PLUGIN = ROOT / "Plugins/DialogueMemoryTable/Source/DialogueMemoryTable"
GAME = ROOT / "Source/demo3_UE58"

SHIM = r"""
#pragma once
#include <algorithm>
#include <cassert>
#include <cctype>
#include <cstdlib>
#include <cstdio>
#include <iostream>
#include <string>
#define TEXT(x) x
using int32=int;
using TCHAR=char;
struct FString:std::string {
 using std::string::string;
 FString(std::string s):std::string(std::move(s)){}
 const char* operator*() const{return c_str();}
 int Len() const{return int(size());}
 bool IsEmpty() const{return empty();}
 FString ToLower() const{
  FString s=*this;
  for(char& c:s)c=char(std::tolower(static_cast<unsigned char>(c)));
  return s;
 }
 FString TrimStartAndEnd() const{
  auto start=find_first_not_of(" \t\r\n");
  return start==npos?std::string():substr(start,find_last_not_of(" \t\r\n")-start+1);
 }
 bool StartsWith(const FString& prefix) const{return ToLower().starts_with(prefix.ToLower());}
 bool RemoveFromEnd(const FString& suffix){
  if(!ToLower().ends_with(suffix.ToLower()))return false;
  resize(size()-suffix.size());return true;
 }
 FString Right(int n) const{return substr(size()-std::min(size(),size_t(n)));}
 bool IsNumeric() const{return !empty()&&find_first_not_of("0123456789")==npos;}
 static FString Printf(const char* fmt,int n){char b[64];std::snprintf(b,sizeof b,fmt,n);return b;}
};
struct FCString {static int Atoi(const char* s){return std::atoi(s);}};
namespace ForestLanguage {
 bool English=false;
 FString Pick(const char* zh,const char* en){return English?en:zh;}
}
"""

HARNESS = r"""
#include "DialogueGatewayPolicy.h"
#include "ForestGatewayFeedback.h"
struct UDialogueAIServiceSubsystem {static FString NormalizeBaseUrl(const FString&);};
@NORMALIZE@

struct ResponseDouble {
 int status;
 bool IsValid() const{return status!=0;}
 int GetResponseCode() const{return status;}
 const ResponseDouble* operator->() const{return this;}
 FString GetContentAsString() const{assert(false && "Read a private error body");return "PRIVATE_BODY";}
};
struct CallbackDouble {
 FString result;
 void ExecuteIfBound(bool success,const FString& code){assert(!success && result.empty());result=code;}
};
void CheckHttp(ResponseDouble Response,bool bWasSuccessful,CallbackDouble& Callback)
{
@HTTP@
}
enum class EDialogueRequestStage{Other,Analysis,Generation,Review};
struct TestScope{EDialogueRequestStage Stage;double Deadline;};
struct FPlatformTime{static inline double Now=0.;static double Seconds(){return Now;}};
struct FMath{static float Clamp(float x,float lo,float hi){return std::clamp(x,lo,hi);}};
struct Timers{
 float all=0.f,idle=30.f;
 void SetTimeout(float t){all=t;}
 void SetActivityTimeout(float t){idle=t;}
};
Timers CheckTimers(const TestScope* Scope)
{
 Timers Out;
 auto* Request=&Out;
@TIMERS@
 return Out;
}
int main(){
 using namespace DialogueGatewayPolicy;
 using namespace ForestGatewayFeedback;
 assert(NpcTurnSeconds>=60.);
 // Reproduce a successful one-shot probe followed by a slow three-step turn.
 TestScope probe{EDialogueRequestStage::Other,20.};
 assert(CheckTimers(&probe).all==20.f);
 assert(CheckTimers(nullptr).all==35.f && CheckTimers(nullptr).idle==30.f);
 TestScope turn{EDialogueRequestStage::Analysis,NpcTurnSeconds};
 auto first=CheckTimers(&turn);
 assert(first.all>=36.f && first.idle>=36.f);
 FPlatformTime::Now=36.;turn.Stage=EDialogueRequestStage::Generation;
 auto second=CheckTimers(&turn);
 assert(second.all>=12.f && second.idle==second.all);
 FPlatformTime::Now=48.;turn.Stage=EDialogueRequestStage::Review;
 auto third=CheckTimers(&turn);
 assert(third.all>=10.f && third.idle==third.all && third.all==NpcTurnSeconds-48.);
 FPlatformTime::Now=NpcTurnSeconds-2.;
 assert(CheckTimers(&turn).all==2.f && CheckTimers(&turn).idle==2.f);
 for(const char* raw:{"https://api.deepseek.com","https://api.deepseek.com/v1",
                      " HTTPS://API.DEEPSEEK.COM/v1/ ","https://api.deepseek.com/chat/completions",
                      "https://api.deepseek.com/v1/chat/completions/"}){
  auto base=UDialogueAIServiceSubsystem::NormalizeBaseUrl(raw);
  assert(IsOfficial(base));
  assert(Endpoint(base)=="https://api.deepseek.com/chat/completions");
  for(const char* old:{"", "deepseek-chat", " deepseek-reasoner ", "DeepSeek-Chat"}){
   auto model=ModelFor(base,old);
   assert(model=="deepseek-flash" && DisableThinking(base,model));
  }
  for(const char* explicitName:{"deepseek-flash","deepseek-v4-flash","deepseek-v4-flash-vision-exp","deepseek-v4-pro"}){
   assert(ModelFor(base,explicitName)==explicitName && DisableThinking(base,explicitName));
  }
  assert(ModelFor(base,"Other-Model")=="Other-Model" && !DisableThinking(base,"Other-Model"));
 }
 for(const char* custom:{"https://proxy.example/v1","https://api.deepseek.com.example/v1",
                         "https://api.deepseek.com/v10","http://127.0.0.1:11434/v1"}){
  auto base=UDialogueAIServiceSubsystem::NormalizeBaseUrl(FString(custom)+"/chat/completions/");
  assert(base==custom && !IsOfficial(base) && Endpoint(base)==FString(custom)+"/chat/completions");
  for(const char* name:{"deepseek-chat","deepseek-reasoner","deepseek-v4-pro","deepseek-flash","Local:7b"}){
   assert(ModelFor(base,name)==name && !DisableThinking(base,name));
  }
 }
 for(int status=300;status<=599;++status){
  for(bool success:{true,false}){
   CallbackDouble callback;CheckHttp({status},success,callback);
   assert(callback.result=="gateway_http_"+std::to_string(status));
   assert(SafeCode(callback.result)==callback.result);
   for(bool english:{false,true}){
    ForestLanguage::English=english;
    auto line=Message(SafeCode(callback.result));
    assert(!line.empty() && line.find("PRIVATE_BODY")==FString::npos);
    bool ascii=std::all_of(line.begin(),line.end(),[](unsigned char c){return c<128;});
    assert(ascii==english);
    if(status==408 || status==504)assert(line==Message("gateway_timeout"));
    else assert(line.find(std::to_string(status))!=FString::npos);
   }
  }
 }
 for(int status:{0,199,200,600}){
  CallbackDouble callback;CheckHttp({status},false,callback);
  assert(callback.result=="gateway_network");
 }
 for(const char* raw:{"","PRIVATE_BODY","gateway_http_401 PRIVATE_BODY","gateway_http_401\n",
                      "gateway_http_20X","gateway_http_200","gateway_http_600","https://example.invalid",
                      "gateway_timeout PRIVATE_BODY","{\"error\":\"PRIVATE_BODY\"}"}){
  assert(SafeCode(raw)=="gateway_unknown");
  for(bool english:{false,true}){
   ForestLanguage::English=english;
   assert(Message(SafeCode(raw))==Message("gateway_unknown"));
  }
 }
 assert(SafeCode("turn_cancelled_or_expired")=="gateway_timeout");
 for(const char* code:{"gateway_timeout","gateway_network","gateway_key_missing","gateway_invalid_json",
                      "gateway_invalid_response","response_empty","response_truncated","turn_request_budget",
                      "npc_prompt_missing","dialogue_service_missing"}){
  assert(SafeCode(code)==code);
  ForestLanguage::English=false;const auto zh=Message(code);
  ForestLanguage::English=true;const auto en=Message(code);
  assert(!zh.empty() && !en.empty() && zh!=en);
 }
 ForestLanguage::English=true;
 assert(Message("gateway_http_401").find("key")!=FString::npos);
 assert(Message("gateway_http_402").find("balance")!=FString::npos);
 assert(Message("gateway_http_429").find("requests")!=FString::npos);
 ForestLanguage::English=false;
 assert(Message("gateway_http_401").find("密钥")!=FString::npos);
 assert(Message("gateway_http_402").find("余额")!=FString::npos);
 assert(Message("gateway_http_429").find("频繁")!=FString::npos);
 std::cout<<"PASS: official aliases and endpoints, thinking policy, custom providers, "
             "delayed NPC stages, 600 HTTP failures, redaction and bilingual messages (offline)\n";
}
"""


def main():
    service = (PLUGIN / "Private/DialogueAIServiceSubsystem.cpp").read_text(encoding="utf-8")
    # Exercise the production URL normalization and pre-JSON failure paths.
    start = service.index("FString UDialogueAIServiceSubsystem::NormalizeBaseUrl(")
    normalize = service[start:service.index("return Out;}", start) + len("return Out;}")]
    start = service.index("{", service.index("void UDialogueAIServiceSubsystem::CompleteRequest(")) + 1
    http = service[start:service.index("TSharedPtr<FJsonObject> Root", start)]
    start = service.index("const bool Npc=Scope")
    timers = service[start:service.index("if(Scope)Scope->Requests.Add(Request)", start)]
    gate = (PLUGIN / "Private/AlchemyDialogueReplyGate.cpp").read_text(encoding="utf-8")
    assert "EDialogueRequestStage::Analysis" in (GAME / "ForestNPCDialogueSubsystem.cpp").read_text(encoding="utf-8")
    assert "EDialogueRequestStage::Generation" in gate and "EDialogueRequestStage::Review" in gate
    for required in ("DialogueGatewayPolicy::ModelFor(", "DialogueGatewayPolicy::Endpoint(",
                     "DialogueGatewayPolicy::DisableThinking(", 'TEXT("disabled")',
                     'SetObjectField(TEXT("thinking")'):
        assert required in service, required
    for name in ("ForestFrontEnd.cpp", "ForestNPCDialogueSubsystem.cpp"):
        ui = (GAME / name).read_text(encoding="utf-8")
        assert "ForestGatewayFeedback::SafeCode(" in ui and "ForestGatewayFeedback::Message(" in ui
    compiler = shutil.which("clang++") or shutil.which("g++")
    if not compiler:
        raise SystemExit("A C++20 compiler is required")
    with tempfile.TemporaryDirectory(prefix="forest-gateway-policy-") as folder:
        work = Path(folder)
        # Shadow UE-only includes; neither production header is modified.
        (work / "CoreMinimal.h").write_text(SHIM, encoding="utf-8")
        (work / "ForestLanguage.h").write_text('#include "CoreMinimal.h"\n', encoding="utf-8")
        shutil.copyfile(GAME / "ForestGatewayFeedback.h", work / "ForestGatewayFeedback.h")
        source = work / "checks.cpp"
        source.write_text(HARNESS.replace("@NORMALIZE@", normalize).replace("@HTTP@", http).replace("@TIMERS@", timers), encoding="utf-8")
        binary = work / "checks"
        subprocess.run([compiler, "-std=c++20", "-I", work, "-I", PLUGIN / "Public",
                        source, "-o", binary], check=True)
        subprocess.run([binary], check=True, cwd=work)


if __name__ == "__main__":
    main()

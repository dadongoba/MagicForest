#pragma once
#include "ForestLanguage.h"

namespace ForestGatewayFeedback
{
 // Only these local codes can be retained as a failed turn. Do not keep the
 // response body, a rejected candidate, an endpoint or the player's text.
 inline FString SafeCode(const FString& Raw)
 {
  if(Raw.Len()==16 && Raw.StartsWith(TEXT("gateway_http_")) && Raw.Right(3).IsNumeric())
  {
   const int32 Status=FCString::Atoi(*Raw.Right(3));
   if(Status>=300 && Status<=599)return FString::Printf(TEXT("gateway_http_%d"),Status);
  }
  if(Raw==TEXT("turn_cancelled_or_expired"))return TEXT("gateway_timeout");
  for(const TCHAR* Code:{TEXT("gateway_key_missing"),TEXT("gateway_timeout"),TEXT("gateway_network"),
      TEXT("gateway_invalid_json"),TEXT("gateway_invalid_response"),TEXT("response_empty"),TEXT("response_truncated"),
      TEXT("turn_request_budget"),TEXT("npc_reply_unavailable"),TEXT("npc_prompt_missing"),TEXT("dialogue_service_missing")})
   if(Raw==Code)return Code;
  return TEXT("gateway_unknown");
 }
 inline FString Message(const FString& Code)
 {
  using ForestLanguage::Pick;
  if(Code==TEXT("npc_reply_unavailable"))return Pick(TEXT("这次没能收到答复，可以重试。"),TEXT("No reply this time. Please try again."));
  if(Code==TEXT("gateway_key_missing"))return Pick(TEXT("请先在 AI 设置中填写密钥。"),TEXT("Enter an API key in AI settings."));
  if(Code==TEXT("gateway_http_401"))return Pick(TEXT("密钥验证失败，请检查 AI 设置。（401）"),TEXT("API key rejected. Check AI settings. (401)"));
  if(Code==TEXT("gateway_http_402"))return Pick(TEXT("AI 账户余额不足。（402）"),TEXT("Insufficient AI account balance. (402)"));
  if(Code==TEXT("gateway_http_403"))return Pick(TEXT("当前账户无权访问该模型。（403）"),TEXT("Access denied. Check model permissions. (403)"));
  if(Code==TEXT("gateway_http_404"))return Pick(TEXT("请检查接口地址和模型名称。（404）"),TEXT("Check the base URL and model name. (404)"));
  if(Code==TEXT("gateway_http_429"))return Pick(TEXT("请求过于频繁，请稍后再试。（429）"),TEXT("Too many requests. Try again shortly. (429)"));
  if(Code==TEXT("gateway_timeout") || Code==TEXT("gateway_http_408") || Code==TEXT("gateway_http_504"))
   return Pick(TEXT("AI 回复超时，请稍后重试。"),TEXT("The AI request timed out. Please try again."));
  if(Code.StartsWith(TEXT("gateway_http_")))
  {
   const FString Explanation=Code.StartsWith(TEXT("gateway_http_5"))?
    Pick(TEXT("AI 服务暂不可用，请稍后重试。"),TEXT("AI service unavailable. Try again later.")):
    Pick(TEXT("请求被拒绝，请检查模型名称和接口设置。"),TEXT("Request rejected. Check model and API settings."));
   return Explanation+TEXT(" (")+Code.Right(3)+TEXT(")");
  }
  if(Code==TEXT("gateway_network"))return Pick(TEXT("连不上 AI 服务，请检查网络和接口地址。"),TEXT("Cannot reach the AI service. Check your network and base URL."));
  if(Code==TEXT("response_truncated"))return Pick(TEXT("模型回复被截断，请检查模型设置。"),TEXT("Reply cut short. Check your model settings."));
  if(Code==TEXT("response_empty"))return Pick(TEXT("模型没有返回正文，请再试一次。"),TEXT("The model sent an empty reply. Try again."));
  if(Code==TEXT("gateway_invalid_json") || Code==TEXT("gateway_invalid_response"))
   return Pick(TEXT("返回格式不兼容，请检查模型的 JSON 支持。"),TEXT("Unexpected reply. Check the model's JSON support."));
  return Pick(TEXT("暂时没能收到答复，请稍后重试。"),TEXT("No reply received. Please try again."));
 }
}

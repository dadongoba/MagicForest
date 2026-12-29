#pragma once
#include "CoreMinimal.h"

namespace DialogueGatewayPolicy
{
 inline constexpr double NpcTurnSeconds=75.;
 inline constexpr const TCHAR* DefaultBase=TEXT("https://api.deepseek.com");
 inline constexpr const TCHAR* DefaultModel=TEXT("deepseek-flash");

 inline bool IsOfficial(const FString& NormalizedBase)
 {
  const FString Base=NormalizedBase.ToLower();
  return Base==DefaultBase || Base==TEXT("https://api.deepseek.com/v1");
 }
 inline FString ModelFor(const FString& Base,const FString& Requested)
 {
  const FString Model=Requested.TrimStartAndEnd();
  if(IsOfficial(Base))
  {
   const FString Name=Model.ToLower();
   // Keep the game on the Flash family. Never rewrite aliases on a proxy.
   if(Name.IsEmpty() || Name==TEXT("deepseek-chat") || Name==TEXT("deepseek-reasoner"))return DefaultModel;
  }
  return Model.IsEmpty()?FString(TEXT("deepseek-chat")):Model;
 }
 inline bool DisableThinking(const FString& Base,const FString& Model)
 {
  if(!IsOfficial(Base))return false;
  const FString Name=Model.ToLower();
  return Name==DefaultModel || Name==TEXT("deepseek-v4-flash") ||
         Name==TEXT("deepseek-v4-flash-vision-exp") || Name==TEXT("deepseek-v4-pro");
 }
 inline FString Endpoint(const FString& Base)
 {
  // Retain the configured URL for session-key isolation. Both official input
  // forms post to the documented endpoint, without changing providers.
  return (IsOfficial(Base)?FString(DefaultBase):Base)+TEXT("/chat/completions");
 }
}

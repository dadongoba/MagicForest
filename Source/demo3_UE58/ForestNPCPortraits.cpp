#include "ForestNPCPortraits.h"
#include "ForestUITheme.h"
#include "Brushes/SlateDynamicImageBrush.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"

FName ForestNPCPortraits::CanonicalId(FName Id)
{
 if(Id==TEXT("forest_witch") || Id==TEXT("novelist") || Id==TEXT("Morganna") || Id==TEXT("森林女巫"))return TEXT("novelist");
 if(Id==TEXT("natta") || Id==TEXT("blacksmith"))return TEXT("blacksmith");
 if(Id==TEXT("fawnia") || Id==TEXT("operator"))return TEXT("operator");
 return NAME_None;
}
const FSlateBrush* ForestNPCPortraits::BrushFor(FName Id)
{
 // Slate holds raw brush pointers: retain the owning brushes for the life of the process.
 static const TMap<FName,TSharedPtr<FSlateDynamicImageBrush>> Images=[]
 {
  TMap<FName,TSharedPtr<FSlateDynamicImageBrush>> Result;
  const FString Directory=FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()/TEXT("UI/Textures/NPCPortraits"));
  for(const auto& Row:TArray<TPair<FName,FString>>{{TEXT("novelist"),TEXT("Novelist.png")},{TEXT("blacksmith"),TEXT("Blacksmith.png")},{TEXT("operator"),TEXT("Operator.png")}})
  {
   const FString Path=Directory/Row.Value;
   if(!IFileManager::Get().FileExists(*Path)){UE_LOG(LogTemp,Warning,TEXT("NPC portrait missing: %s"),*Path);continue;}
   auto Brush=MakeShared<FSlateDynamicImageBrush>(FName(*Path),FVector2D(512,576));
   Brush->DrawAs=ESlateBrushDrawType::RoundedBox;
   Brush->OutlineSettings=FSlateBrushOutlineSettings(FVector4(24,24,3,3),ForestTheme::Edge,1.f);
   Result.Add(Row.Key,Brush);
  }
  return Result;
 }();
 const auto* Found=Images.Find(CanonicalId(Id));return Found?Found->Get():nullptr;
}

const FSlateBrush* ForestNPCPortraits::BustFor(FName Id)
{
 // Unframed, square dialogue art. The smaller, framed portraits stay in the finder.
 static const auto Images=[](){
  TMap<FName,TSharedPtr<FSlateDynamicImageBrush>> Result;
  const FString Directory=FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()/TEXT("UI/Textures/DawnJournal"));
  for(const TCHAR* Name:{TEXT("Morganna"),TEXT("Natta"),TEXT("Fawnia")})
  {
   const FString Path=Directory/(FString(Name)+TEXT(".png"));
   if(IFileManager::Get().FileExists(*Path))
    Result.Add(CanonicalId(FName(Name)),MakeShared<FSlateDynamicImageBrush>(FName(*Path),FVector2D(400,400)));
  }
  return Result;
 }();
 const auto* Found=Images.Find(CanonicalId(Id));
 return Found?Found->Get():nullptr;
}

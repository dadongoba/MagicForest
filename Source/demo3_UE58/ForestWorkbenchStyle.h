#pragma once
#include "CoreMinimal.h"
#include "Styling/SlateTypes.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "ForestUITheme.h"
namespace ForestWorkbenchStyle
{
 inline FLinearColor Color(const TCHAR* Hex){return FLinearColor::FromSRGBColor(FColor::FromHex(Hex));}
 // Reference dimensions are CSS pixels; Slate font sizes are points, not pixels.
 inline FSlateFontInfo Font(int32 Pixels)
 {
  const int32 Points=FMath::Max(8,FMath::RoundToInt(Pixels*.75f));
  const FString Path=FPaths::ProjectContentDir()/TEXT("UI/Fonts/SourceHanSerifCN-Regular.otf");
  return IFileManager::Get().FileExists(*Path)?FSlateFontInfo(Path,Points):ForestTheme::Font(FMath::Max(8,Points-2));
 }
}

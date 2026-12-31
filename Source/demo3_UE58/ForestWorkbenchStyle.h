#pragma once
#include "CoreMinimal.h"
#include "Styling/SlateTypes.h"
#include "Fonts/CompositeFont.h"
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
  static const TSharedPtr<const FCompositeFont> Face=[]()->TSharedPtr<const FCompositeFont>
  {
   const FString Path=FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()/TEXT("UI/Fonts/SourceHanSerifCN-Regular.otf"));
   if(!IFileManager::Get().FileExists(*Path))return nullptr;
   return MakeShared<FStandaloneCompositeFont>(NAME_None,Path,EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
  }();
  return Face.IsValid()?FSlateFontInfo(Face,Points):ForestTheme::Font(FMath::Max(8,Points-2));
 }
}

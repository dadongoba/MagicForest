#pragma once
#include "CoreMinimal.h"
#include "ForestUITheme.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SScrollBox.h"
/** Shared readable content layout for travel stories and tutorial notes.
 * The caller supplies the existing paper border, adaptive frame and input policy. */
namespace ForestNarrativePanel
{
 inline FSlateFontInfo Font(int32 Size){return ForestTheme::Font(FMath::Max(16,Size+4));}
 inline TSharedRef<SWidget> Content(TSharedRef<SWidget> Header,TSharedRef<SWidget> Prose,TSharedRef<SWidget> Footer)
 {
  return SNew(SVerticalBox)
   +SVerticalBox::Slot().AutoHeight()[Header]
   +SVerticalBox::Slot().FillHeight(1).Padding(0,14)[SNew(SScrollBox)+SScrollBox::Slot()[Prose]]
   +SVerticalBox::Slot().AutoHeight()[Footer];
 }
}

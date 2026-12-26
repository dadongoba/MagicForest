#pragma once
#include "CoreMinimal.h"
struct FSlateBrush;
namespace ForestNPCPortraits
{
 FName CanonicalId(FName IdOrDisplayName);
 const FSlateBrush* BustFor(FName IdOrDisplayName);
 const FSlateBrush* BrushFor(FName IdOrDisplayName);
}

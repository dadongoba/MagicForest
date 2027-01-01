#pragma once
#include "CoreMinimal.h"
#include "Widgets/SWidget.h"

// Both the live ending and the gallery pass chapters in reading order: forest, smith, messenger, novelist.
namespace ForestEpilogueBook
{
 struct FVolume
 {
  int32 Chapter=0;
  bool Narrow=false;
  bool Ready[4]={true,true,true,true};
  FString Prose,Status;
  TFunction<void(int32,int32)> Navigate;
  TFunction<void()> Close,History,Save,Retry,Quit;
 };
 TSharedRef<SWidget> Build(const FVolume& Volume,int32& TextPage);
}

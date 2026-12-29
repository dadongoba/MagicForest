#pragma once
#include "ForestFieldLayout.h"

// Local Slate units, after viewport DPI. The title column stays on the dark
// side of the painting. Short windows give space back to the scrolling body.
namespace ForestTitleLayout
{
 struct FColumn
 {
  float Scale,Left,Width,Height,ShadeEdge,ShadeEnd;
 };
 inline FColumn Measure(float Width,float Height,float ColumnWidth,float ColumnHeight)
 {
  const auto View=ForestFieldLayout::Measure(Width,Height);
  const float Left=std::clamp(View.Width*.07f,32.f,180.f);
  const float W=std::min(ColumnWidth,View.Width-2.f*Left);
  const float H=std::min(ColumnHeight,View.Height-48.f);
  return {View.Scale,Left,W,H,Left+W,Left+W+300.f};
 }
}

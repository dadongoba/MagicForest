#pragma once

// Irregular painted atlas. The art review reordered each element independently.
namespace ForestItemTiers
{
 constexpr int Width=1145, Height=1374;
 struct Cell { int Left,Top,Right,Bottom; float WidthRatio,HeightRatio; };
 inline Cell Resolve(int Element,int Points)
 {
  if(Element<0 || Element>2 || Points<1 || Points>10)return {};
  constexpr int Order[3][10]={{1,2,3,6,4,7,8,5,9,10},{1,2,6,4,3,7,8,5,9,10},{1,2,3,4,6,5,7,8,9,10}};
  constexpr int X[]={0,234,452,675,907,Width},Y[]={0,246,469,687,910,1111,Height};
  constexpr float Scale[2][10]={{.87f,.86f,.88f,.88f,.91f,.93f,.96f,.97f,.99f,1.f},{.8f,.78f,.78f,.79f,.86f,.92f,.96f,.97f,.99f,1.f}};
  const int Index=Order[Element][Points-1]-1,Row=2*Element+Index/5,Col=Index%5;
  const int W=X[Col+1]-X[Col],H=Y[Row+1]-Y[Row];
  const float Factor=Scale[Element==1?1:0][Points-1]/float(W>H?W:H);
  return {X[Col],Y[Row],X[Col+1],Y[Row+1],W*Factor,H*Factor};
 }
}

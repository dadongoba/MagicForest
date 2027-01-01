#pragma once
#include <algorithm>
#include <cmath>
#include <initializer_list>

namespace ForestMinimapGuide
{
 // All coordinates are Slate units relative to the centre of the north-up disc.
 struct FPoint { double X=0, Y=0; };
 inline double Squared(FPoint P){return P.X*P.X+P.Y*P.Y;}
 inline double DistanceSquared(FPoint A,FPoint B){return Squared({A.X-B.X,A.Y-B.Y});}

 struct FTarget
 {
  FPoint Site;
  double Distance=0;
  bool Present=false,Local=false;

  // Prefer a visible pin, even when the terrain window is clamped at a map border.
  bool Consider(FPoint P,FPoint Player,double Radius)
  {
   const bool Inside=Squared(P)<=Radius*Radius;
   const double D=DistanceSquared(P,Player);
   if(!Present || (Inside!=Local ? Inside : D<Distance))
   {
    Site=P;Distance=D;Present=true;Local=Inside;
   }
   return Inside;
  }

  // Where the ray from the player to the actual site exits the circle.
  FPoint Anchor(FPoint Player,double Radius) const
  {
   if(Local)return Site;
   const double Length=std::sqrt(DistanceSquared(Site,Player));
   if(Length<1e-6)return Player;
   const FPoint Dir{(Site.X-Player.X)/Length,(Site.Y-Player.Y)/Length};
   const double Along=Player.X*Dir.X+Player.Y*Dir.Y;
   const double Travel=std::sqrt(std::max(0.,Along*Along+Radius*Radius-Squared(Player)))-Along;
   return {Player.X+Dir.X*Travel,Player.Y+Dir.Y*Travel};
  }
 };

 // Move only the badge when another icon occupies the site. The pin never moves.
 template<class IsFree>
 FPoint Place(FPoint Anchor,FPoint Player,bool Local,double Radius,double Size,IsFree Free)
 {
  if(Free(Anchor))return Anchor;
  if(Local)
  {
   // As the pin passes under the player arrow, keep the badge on the same bearing.
   const double Heading=std::atan2(Anchor.Y-Player.Y,Anchor.X-Player.X);
   const bool Close=DistanceSquared(Player,Anchor)<(Size+13.)*(Size+13.);
   const FPoint Origin=Close?Player:Anchor;
   for(int Ring=1;Ring<=2;++Ring)
    for(int I=0;I<12;++I)
    {
     const double Angle=Heading+(I%2 ? (I+1)/2 : -I/2)*.5235987755982988;
     const double Offset=(Close?Size+14.:2.2*Size)+(Ring-1)*1.8*Size;
     FPoint P{Origin.X+Offset*std::cos(Angle),Origin.Y+Offset*std::sin(Angle)};
     if(Squared(P)<=Radius*Radius && Free(P))return P;
    }
  }
  const double Bearing=std::atan2(Anchor.Y,Anchor.X);
  const double Step=Size*.55/Radius;
  for(int I=1;I*Step<=3.15;++I)
   for(int Sign:{1,-1})
   {
    const double Angle=Bearing+Sign*I*Step;
    FPoint P{Radius*std::cos(Angle),Radius*std::sin(Angle)};
    if(Free(P))return P;
   }
  return Anchor;
 }
}

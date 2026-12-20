#pragma once
#include <cmath>
#include <algorithm>

namespace ForestGroundPattern
{
 // DeferredDecal.usf: UV=(local Z,local Y); pitch -90 maps these to world X,Y.
 struct Point {double X,Y;};
 inline Point WorldPoint(double U,double V,double Radius,double CenterX,double CenterY)
 {return {CenterX+(2*U-1)*Radius,CenterY+(2*V-1)*Radius};}
 template<class Membership>
 double Coverage(double X,double Y,double CenterX,double CenterY,double Radius,double PixelSize,Membership Inside)
 {
  const double Distance=std::hypot(X-CenterX,Y-CenterY);
  if(Distance>=Radius || !Inside(X,Y))return 0;
  // Erode by two texels: bilinear filtering cannot paint over a protected boundary.
  const double Margin=PixelSize*2;
  for(int I=0;I<8;++I)
  {const double A=I*3.141592653589793/4;if(!Inside(X+std::cos(A)*Margin,Y+std::sin(A)*Margin))return 0;}
  return std::clamp((Radius-Distance-Margin)/(PixelSize*3),0.0,1.0);
 }
 inline double Mottle(double X,double Y,bool Disturbed)
 {
  const double Large=std::sin(X*.004+std::sin(Y*.003))*std::cos(Y*.0035-X*.001);
  const double Fine=std::sin(X*.021+Y*.015)*std::cos(Y*.017);
  return std::clamp(.7+(Disturbed?.28:.15)*Large+.06*Fine,.32,1.0);
 }
 // Same field at every grade: increasing severity expands existing damage instead of relocating it.
 inline double Smooth(double A,double B,double X)
 {const double T=std::clamp((X-A)/(B-A),0.0,1.0);return T*T*(3-2*T);}
 // The radii are less than half the spawn spacing, so no two patches compete.
 inline double AtHarvest(double Base,double DistanceSquared,double Radius,bool Spent)
 {
  const double Weight=1.-Smooth(.12,.99,DistanceSquared/(Radius*Radius));
  return Base+((Spent?1.:0.)-Base)*Weight;
 }
 inline double Field(double X,double Y)
 {
  return .50+.26*std::sin(X*.0023+std::sin(Y*.0017))+
   .16*std::cos(Y*.002-X*.0007)+.08*std::sin(X*.006+Y*.004);
 }
 inline double Damage(double X,double Y,int Severity)
 {
  if(Severity<=0)return 0;
  const double Threshold=Severity==1?.76:Severity==2?.53:.28;
  return Smooth(Threshold-.07,Threshold+.07,Field(X,Y));
 }
 struct Surface {double Mask,Roughness,Height;};
 inline Surface Sample(double X,double Y,int Severity,bool Wet)
 {
  const double Mask=Damage(X,Y,Severity);
  const double Grain=.5+.5*std::sin(X*.038+std::sin(Y*.019))*std::cos(Y*.033);
  // Shallow pits for dry damage; low smooth pooling for wet damage. Units are centimetres.
  const double Height=-Mask*(8+Severity*8)*(Wet?.75:(.55+.45*Grain));
  return {Mask,Wet?(.30-.035*Severity):(.78+.045*Severity),Height};
 }
 struct Normal {double X,Y,Z;};
 inline Normal SurfaceNormal(double X,double Y,double Step,int Severity,bool Wet)
 {
  const double DX=(Sample(X+Step,Y,Severity,Wet).Height-Sample(X-Step,Y,Severity,Wet).Height)/(2*Step);
  const double DY=(Sample(X,Y+Step,Severity,Wet).Height-Sample(X,Y-Step,Severity,Wet).Height)/(2*Step);
  const double Length=std::sqrt(1+DX*DX+DY*DY);
  return {-DX/Length,-DY/Length,1/Length};
 }
}

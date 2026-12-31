#include "ForestGroundPattern.h"
#include "ForestZonePolicy.h"
#include <cassert>
#include <iostream>
int main()
{
 using namespace ForestGroundPattern;
 for(double R:{112.,146.})for(int I=0;I<=100;++I)
 {
  const double Base=I/100.;
  assert(AtHarvest(Base,0,R,true)==1.);
  assert(AtHarvest(Base,0,R,false)==0.);
  assert(AtHarvest(Base,R*R,R,true)==Base);
  assert(AtHarvest(Base,R*R,R,false)==Base);
  // The shell can drift 18 cm. Even including half a texel it stays in the healthy core.
  assert(AtHarvest(Base,36.*36.,R,false)==0.);
  for(int D=0;D<150;++D)
  {
   assert(AtHarvest(Base,D*D,R,true)>=Base);
   assert(AtHarvest(Base,D*D,R,false)<=Base);
  }
 }
 auto Center=WorldPoint(.5,.5,4000,10000,20000);assert(Center.X==10000 && Center.Y==20000);
 auto Corner=WorldPoint(1,0,4000,10000,20000);assert(Corner.X==14000 && Corner.Y==16000);
 // A sector with an embedded protected circle, simulating the authoritative membership callback.
 auto Inside=[](double X,double Y){return ForestZonePolicy::Classify(X,Y,.5)==ForestZonePolicy::Part::A && std::hypot(X+1200,Y-1500)>500;};
 int Painted=0,Blocked=0;
 for(int V=0;V<256;++V)for(int U=0;U<256;++U)
 {
  auto P=WorldPoint((U+.5)/256,(V+.5)/256,4000,0,0);
  auto A=Coverage(P.X,P.Y,0,0,4000,8000./256,Inside);
  assert(A>=0 && A<=1);
  if(!Inside(P.X,P.Y) || std::hypot(P.X,P.Y)>=4000){assert(A==0);++Blocked;}
  if(A>0)++Painted;
  auto M=Mottle(P.X,P.Y,true);assert(M>=.32 && M<=1 && M==Mottle(P.X,P.Y,true));
 }
 assert(Painted>10000 && Blocked>30000);
 assert(Coverage(-1200,1500,0,0,4000,31.25,Inside)==0);
 // Near a sector edge stays empty rather than leaking under bilinear sampling.
 assert(Coverage(-2000,1,0,0,4000,31.25,Inside)==0);
 // Cross the entry and rear edges of both gathering sectors. The original
 // two-texel safety margin remains clear, then four ground texels ease in.
 for(const double Radius:{4000.,6000.})for(const int Side:{-1,1})
 for(const bool EntryEdge:{false,true})for(const int Resolution:{256,1024})
 {
  const SectorEdge Edge(1,0,60);
  const double Pixel=2*Radius/Resolution,Width=Radius/32.;
  const auto Member=[&](double X,double Y){
   return ForestZonePolicy::Classify(X,Y,.5)==(Side>0?ForestZonePolicy::Part::A:ForestZonePolicy::Part::B);
  };
  double Last=0;
  for(int I=-8;I<=8;++I)
  {
   const double D=2*Pixel+I*Width/4;
   const double X=EntryEdge?Radius/4-D*std::sqrt(.75):-Radius/2;
   const double Y=Side*(EntryEdge?Radius/2*std::sqrt(.75)+D/2:D);
   const auto C=Coverage(X,Y,0,0,Radius,Pixel,Member,Edge);
   if(I<=0)assert(C<1.e-10);
   if(I==2)assert(std::abs(C-.5)<1.e-10);
   if(I>=4)assert(C>1-1.e-10);
   assert(C+1.e-10>=Last && C-Last<=.344);
   Last=C;
  }
 }
 // Severity must expand the same scars, preserve protected boundaries, and change more than tint.
 double Area[4]={};int Relief=0;
 for(int V=0;V<256;++V)for(int U=0;U<256;++U)
 {
  const auto P=WorldPoint((U+.5)/256,(V+.5)/256,4000,0,0);
  const auto C=Coverage(P.X,P.Y,0,0,4000,31.25,Inside);
  double Prev=0;
  for(int Grade=1;Grade<=3;++Grade)
  {
   const auto S=Sample(P.X,P.Y,Grade,false);assert(S.Mask>=Prev && S.Mask<=1);Prev=S.Mask;
   Area[Grade]+=C*S.Mask;assert(S.Roughness>=0 && S.Roughness<=1);
   if(C==0)assert(C*S.Mask==0);
   const auto N=SurfaceNormal(P.X,P.Y,31.25,Grade,false);
   assert(std::abs(N.X*N.X+N.Y*N.Y+N.Z*N.Z-1)<1e-9 && N.Z>0);
   if(C>0 && Grade==3 && std::hypot(N.X,N.Y)>.01)++Relief;
  }
  assert(Damage(P.X,P.Y,0)==0);
 }
 assert(Area[1]>100 && Area[2]>Area[1]*1.5 && Area[3]>Area[2]*1.25 && Relief>100);
 std::cout<<"Grade coverage: "<<Area[1]<<", "<<Area[2]<<", "<<Area[3]<<"; relief pixels: "<<Relief<<"\n";
 std::cout<<"PASS: projected UV orientation, full-area coverage, protected holes, sector edges, deterministic mottling\n";
}

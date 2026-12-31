#pragma once
#include <cmath>

// Angle envelopes in character space. Only produced during a dialogue clip.
namespace ForestGesture
{
 struct Pose
 {
  double Bow = 0, Arm = 0, Elbow = 0;
 };
 inline double Ease(double t)
 {
  if(t<=0)return 0;
  if(t>=1)return 1;
  return t*t*(3-2*t);
 }
 inline double Reach(double t,double begin,double peak,double leave,double end)
 {
  return Ease((t-begin)/(peak-begin))*(1-Ease((t-leave)/(end-leave)));
 }
 inline Pose Sample(double t,double accent,bool greeting,bool inspect,bool explain,bool wideBrim=false)
 {
  if(t<=0 || t>=1 || !std::isfinite(t))return {};
  const double nod=wideBrim?.46:1.;
  // Lift the brim before the small answering nod, leaving the eyes visible for the greeting.
  if(greeting && wideBrim)return {accent*(-8*Reach(t,.025,.25,.36,.63)+2*Reach(t,.47,.645,.665,.94)),0,0};
  if(greeting)return {accent*8*Reach(t,.05,.33,.36,.77),0,0};
  if(inspect)return {nod*accent*11*Reach(t,.04,.34,.58,.93),
    accent*6*Reach(t,.12,.42,.59,.88),accent*20*Reach(t,.17,.45,.62,.94)};
  if(explain)return {0,accent*10*Reach(t,.04,.32,.47,.84),
    accent*31*Reach(t,.09,.51,.53,.96)};
  return {};
 }
}

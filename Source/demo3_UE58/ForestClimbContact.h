#pragma once

#include <algorithm>
#include <cmath>

namespace ForestClimbContact
{
 // Distances are in centimetres, measured from the centre of the capsule.
 // Initial reach allows a small step. A held grip cannot bridge the same gap.
 inline double Reach(double Radius,bool Attached)
 {
  return Radius+(Attached?18.:40.);
 }
 inline bool InReach(double Radius,bool Attached,double Distance,double Facing)
 {
  return Distance>0. && Distance<=Reach(Radius,Attached) && Facing>=.55;
 }
 inline bool ConfirmsCentre(bool SamePiece,double NormalDot,double PlaneOffset)
 {
  return SamePiece && NormalDot>=.78 && std::abs(PlaneOffset)<=14.;
 }
 // The outer capsule already ignores the held surface. Fit the actual swept
 // body core at the three torso heights instead of pushing the climber away
 // from an overhang by the entire height of an upright walking capsule.
 inline double StandOff(double Radius,double NormalZ)
 {
  const double Core=std::min(14.,Radius*.35);
  const double Horizontal=std::sqrt(std::max(.01,1.-NormalZ*NormalZ));
  return std::max(Radius+2.,(Core+24.*std::abs(NormalZ)+3.)/Horizontal);
 }
 inline bool LipInReach(double HalfHeight,double RelativeZ)
 {
  return RelativeZ>=-12. && RelativeZ<=HalfHeight*.85;
 }
 inline bool ContinuousTop(double PreviousZ,double NextZ,double Run)
 {
  return Run>0. && std::abs(NextZ-PreviousZ)<=Run*.75+5.;
 }
}

#pragma once
#include "ForestOpeningPolicy.h"

namespace ForestTutorialApproach
{
 enum class EIntent { Idle, WaitOutside, Meet };

 inline EIntent Choose(bool Pending,int Presence,bool Blocked)
 {
  if(!Pending || Blocked)return EIntent::Idle;
  if(ForestOpening::MessengerCanApproach(Presence,Blocked))return EIntent::Meet;
  return Presence==1?EIntent::WaitOutside:EIntent::Idle;
 }

 // Check again after navigation projection. Allow for a 25 cm arrival
 // radius without occupying the walking lane through the middle of the door.
 inline bool SafeLanding(double Outward,double Side,double Height)
 {
  return Outward>=140 && Outward<=475 && (Side>=115 || Side<=-115)
   && Side>=-185 && Side<=185 && Height>=-180 && Height<=105;
 }
}

#pragma once

namespace ForestDay
{
 enum class EPhase { Day, Dusk, Moonlight, DeepNight };
 constexpr double Dusk = 18 * 60;
 constexpr double Moonlight = 25 * 60;
 constexpr double DeepNight = 30 * 60;
 constexpr double FadeEnd = DeepNight + 60;

 inline EPhase PhaseAt(double Seconds)
 {
  if (Seconds >= DeepNight) return EPhase::DeepNight;
  if (Seconds >= Moonlight) return EPhase::Moonlight;
  return Seconds >= Dusk ? EPhase::Dusk : EPhase::Day;
 }

 struct FClock
 {
  int Day = 0;
  bool WasInside = false;
  double Departure = -1;
  double Elapsed = 0;

  void Update(int CurrentDay, int Presence, double Now)
  {
   if (CurrentDay != Day)
   {
    *this = FClock{};
    Day = CurrentDay;
   }
   if (Departure < 0)
   {
    if (Presence == 1) WasInside = true;
    if (WasInside && Presence == 0) Departure = Now;
   }
   if (Departure >= 0) Elapsed = Now - Departure;
  }

  bool IsBrewingTime(int CurrentDay) const
  {
   return Day==CurrentDay && Departure>=0 && Elapsed>=Moonlight;
  }

  EPhase Phase() const { return PhaseAt(Elapsed); }
 };
}

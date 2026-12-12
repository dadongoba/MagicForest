#include "ForestDayClock.h"
#include <cassert>
#include <iostream>

int main()
{
 using namespace ForestDay;
 FClock Clock;
 Clock.Update(1, -1, 0);
 Clock.Update(1, 0, 12);
 assert(Clock.Departure < 0);
 Clock.Update(1, 1, 45);
 Clock.Update(1, 1, 7200);
 assert(Clock.Elapsed == 0);
 Clock.Update(1, 0, 7300);
 Clock.Update(1, 1, 7350);
 assert(Clock.Elapsed == 50);
 Clock.Update(1, 0, 7360);
 assert(Clock.Elapsed == 60);
 Clock.Update(1, -1, 7300 + 18*60);
 assert(Clock.Phase() == EPhase::Dusk);
 Clock.Update(1, -1, 7300 + 25*60);
 assert(Clock.Phase() == EPhase::Moonlight);
 Clock.Update(1, 1, 7300 + 30*60);
 assert(Clock.Phase() == EPhase::DeepNight);
 Clock.Update(1, 0, 200000);
 assert(Clock.Phase() == EPhase::DeepNight);
 Clock.Update(2, 0, 200001);
 assert(Clock.Phase() == EPhase::Day && Clock.Departure < 0);
 Clock.Update(2, 1, 200002);
 Clock.Update(2, 0, 200003);
 Clock.Update(2, 0, 200063);
 assert(Clock.Elapsed == 60);
 Clock.Update(3, 1, 200064);
 assert(Clock.Elapsed == 0 && Clock.Departure < 0);
 std::cout << "PASS: first exit, reentry, continuous time, dusk, moonlight, deep night, early and late settlement\n";
}

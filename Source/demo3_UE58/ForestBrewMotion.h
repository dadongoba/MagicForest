#pragma once
// Pure timing for the Slate view. Playback never writes into a recipe or the inventory.
namespace ForestBrewMotion
{
 constexpr double Interval=1.95;
 constexpr double Steam=.87;
 constexpr int Frames=24;
 constexpr double Drop(bool Card){return Card?.91:.65;}
 constexpr double Saturate(double T){return T<=0?0:T>=1?1:T;}
 constexpr double Ease(double T){const double V=Saturate(T);return V*V*(3-2*V);}
 constexpr int MistFrame(double Age){return Age<0||Age>=Steam?-1:int(Age*Frames/Steam);}
 constexpr double Progress(double Age){return Ease((Age-.12)/.63);}
 constexpr int ReplayIndex(double T,int Count){return T<0 || T>=Interval*Count?-1:int(T/Interval);}
}

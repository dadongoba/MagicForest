#pragma once
#include <cmath>
#include <initializer_list>

// Local coordinates on the 142 x 512 print. All effects finish in a single pass.
// No game RNG, asset loads or wall-clock timers during painting.
namespace ForestFortune
{
 inline constexpr const TCHAR* Ids[]={
  TEXT("0"),TEXT("I"),TEXT("II"),TEXT("III"),TEXT("IV"),TEXT("V"),TEXT("VI"),TEXT("VII"),
  TEXT("VIII"),TEXT("IX"),TEXT("X"),TEXT("XI"),TEXT("XII"),TEXT("XIII"),TEXT("XIV"),TEXT("XV"),
  TEXT("XVI"),TEXT("XVII"),TEXT("XVIII"),TEXT("XIX"),TEXT("XX"),TEXT("XXI")
 };
 inline constexpr float Duration=2.4f;
 enum Tone { Amber, Ice, Rose, Leaf, Ember, Pearl };
 inline float Clamp(float V){return V<0?0:V>1?1:V;}
 inline float Ease(float V){V=Clamp(V);return V*V*(3-2*V);}
 template<typename F> void Paint(int Card,float Time,F&& Stroke)
 {
  if(Time<=.36f || Time>=Duration || Card<0 || Card>=22)return;
  constexpr float Pi=3.14159265f;
  const float T=(Time-.36f)/(Duration-.36f);
  const float K=Ease(T*5)*Ease((1-T)*5);
  auto Line=[&](float X,float Y,float U,float V,Tone C,float A,float W=1.5f)
  {if(A>0)Stroke(X,Y,U,V,C,Clamp(A*K),W);};
  auto Glow=[&](float X,float Y,Tone C,float A,float R=10)
  {
   for(int I=5;I>0;--I)
   {
    const float D=R*I*.2f;
    Line(X-D*.46f,Y,X+D*.46f,Y,C,A*(6-I)*.05f,D);
   }
   Line(X-R*.38f,Y,X+R*.38f,Y,C,A,1.4f);
   Line(X,Y-R*.6f,X,Y+R*.6f,C,A,1.4f);
  };
  auto Arc=[&](float X,float Y,float RX,float RY,float Start,float Sweep,Tone C,float A)
  {
   for(int I=0;I<32;++I)
   {
    float B=Start+Sweep*I/32,End=B+Sweep/32;
    Line(X+RX*std::cos(B),Y+RY*std::sin(B),X+RX*std::cos(End),Y+RY*std::sin(End),C,A*(I+1)/32);
   }
  };
  auto Pulse=[&](float At){return 1-Ease(std::abs(T-At)*3);};
  const float P=Ease(T);
  switch(Card)
  {
   case 0: // The Fool. A halo breaks into motes above the antlers.
    Arc(83,142,43,43,Pi,2*Pi*P,Amber,1-P);
    for(int I=0;I<9;++I)Glow(83+42*std::sin(I*2.f+P),142+25*std::cos(I*2.f)-76*P,Amber,P,5);
    break;
   case 1: // Magus. Charge rises along the wand, then passes through its rings.
    Line(70,160,70,160-100*P,Amber,.65f);
    Glow(70,160-100*P,Amber,1,22);
    Arc(70,70,51,9,4*Pi*P,Pi,Amber,1);
    Arc(70,264,52,9,-4*Pi*P,Pi,Pearl,1);
    break;
   case 2: // Priestess. A wash of silver light descends through three glass vessels.
    for(int I=-1;I<=1;++I)
    {
     float Y=52+P*103;
     float R=I==0?23:9;
     Line(71+I*46-R,Y,71+I*46+R,Y,Ice,.7f,4);
     Glow(71+I*46,Y,Ice,1,14);
    }
    Glow(71,263,Pearl,Pulse(.78f),20);break;
   case 3: // Empress. Flowers open in sequence.
    for(int I=0;I<5;++I)
    {
     constexpr float X[]={24,48,97,22,123},Y[]={374,339,272,289,210};
     float A=Pulse(.18f+.15f*I);
     for(int J=0;J<5;++J)Glow(X[I]+8*A*std::cos(1.257f*J),Y[I]+8*A*std::sin(1.257f*J),Rose,A,7);
    }break;
   case 4: // Emperor. The two sides of the crest seal together.
    for(int I:{-1,1})
    {
     Line(71+I*39,126,71+I*39*(1-P),126-48*P,Ember,1,3);
     Line(71+I*17,170,71+I*17,170-70*P,Amber,.9f,2);
    }
    Glow(71,78,Amber,Pulse(.77f),35);break;
   case 5: // Hierophant. Light threads the double helix.
   case 14: // Art. Two streams descend from the cups and exchange sides.
    for(int I:{-1,1})
    {
    for(int J=0;J<26;++J)
    {
     float U=Clamp(P-J*.006f);
     float Y=Card==5?376-U*321:131+U*216;
     float X=71+I*(Card==5?8*std::sin(U*30):27*std::cos(U*16));
     const Tone Color=Card==5?Amber:(I<0?Ice:Ember);
     if(J==0)Glow(X,Y,Color,1,11);
     else Line(X-1,Y,X+1,Y,Color,1-J/26.f,2);
    }
    }
    break;
   case 6: // Lovers. Two glimmers meet at the fingertips.
    for(int I:{-1,1})
    {
     float U=Ease(T*1.7f);
     Glow(71+I*(1-U)*56,281-69*U, I<0?Rose:Amber,1,12);
    }
    Glow(71,212,Pearl,Pulse(.68f),44);break;
   case 7: // Chariot. Parallel streaks pass the two horses.
    for(int I=0;I<10;++I)
    {
     float U=Clamp(1.65f*T-(I%5)*.14f),X=12+I*13;
     Line(X,260+U*124,X,282+U*148,I<5?Pearl:Ice,std::sin(Pi*U),2);
    }break;
   case 8: // Adjustment. The two pans come to rest at the same height.
    for(int I:{-1,1})
    {
     float Y=216+I*19*(1-P)*std::sin(10*T),X=71+I*42;
     Line(X-18,Y,X+18,Y,Leaf,.85f,2);Glow(X,Y,Amber,.9f,14);
    }
    Line(71,120,71,120+285*P,Leaf,.55f);break;
   case 9: // Hermit. The seedling inside the lamp catches light.
    Glow(106,274,Amber,1,38+4*std::sin(T*15));
    Glow(106,279-18*P,Leaf,Pulse(.62f),15);break;
   case 10: // Fortune. Follow the wheel, lighting spokes in turn.
    Arc(71,231,77,77,-Pi*.5f,2*Pi*P,Amber,.9f);
    for(int I=0;I<12;++I)
    {
     float B=Pi*(I/6.f-.5f);
     Line(71,231,71+75*std::cos(B),231+75*std::sin(B),Amber,Pulse(I/12.f),2);
    }break;
   case 11: // Lust. Follow the coiling ribbon around the lion.
    for(int I=0;I<16;++I)
    {
     float U=Clamp(P-I*.009f);
     Glow(71+48*std::sin(U*10),411-336*U,Ember,1-I/16.f,12-I*.5f);
    }break;
   case 12: // Hanged Man. A reversed halo gathers upwards.
    Arc(72,328,48,48,Pi*.5f,-2*Pi*P,Amber,1);
    for(int I=0;I<8;++I)Glow(25+13*I,395-185*P+18*std::sin(I*2.f),Pearl,.85f,5);
    break;
   case 13: // Death. Spores rise from the glowing fungi.
    for(int I=0;I<16;++I)
    {
     float U=Clamp(T*1.6f-I*.04f);
     Glow(71+38*std::sin(I*5.f+U*2),344-U*175+24*std::cos(I*4.f),Amber,std::sin(Pi*U),6);
    }break;
   case 15: // Devil. A scan passes through the rows of glass chambers.
    for(int I=0;I<3;++I)
    {
     float Y=84+300*P+I*6;
     Line(15,Y,127,Y,Rose,.65f-I*.18f,2);
    }
    Glow(71,125,Rose,Pulse(.29f),19);break;
   case 16: // Tower. A single lightning strike forks at the broken crown.
    {
     constexpr float X[]={111,97,100,86,75,51,27},Y[]={38,62,64,91,113,96,86};
     for(int I=0;I<6;++I)Line(X[I],Y[I],X[I+1],Y[I+1],Pearl,Pulse(.27f+I*.039f),2.6f);
     Glow(75,113,Ember,Pulse(.47f),58);
     for(int I=0;I<8;++I)Glow(75+P*61*std::cos(I*4.f),113+P*P*114-30*P*std::sin(I*4.f),Ember,Pulse(.72f),6);
    }break;
   case 17: // Star. Flare at the printed star, then two glints follow the outer astrolabe.
    {
     const float Wave=std::sin(Pi*Clamp((Time-.36f)/1.04f));
     const float Flash=Wave*Wave;
     Glow(71,61,Amber,Flash,112);
     for(int I=0;I<12;++I)
     {
      float B=Pi*I/6,R=(I%3==0?96.f:55.f)*(.46f+.54f*Flash);
      Line(71,61,71+std::cos(B)*R,61+std::sin(B)*R,Amber,Flash,2);
     }
     float U=Clamp((Time-.76f)/1.58f),A=Ease(U*8)*Ease((1-U)*5);
     for(int I:{-1,1})
     {
      float B=-Pi*.5f+I*Pi*(.5f-.5f*std::cos(Pi*U));
      constexpr float Radius=256.f*.92f/.86f;
      Arc(71,256,Radius,Radius,B-I*.27f,I*.27f,Amber,A);
      Glow(71+Radius*std::cos(B),256+Radius*std::sin(B),Amber,A,26);
     }
    }break;
   case 18: // Moon. The reflection ripples below the moon.
    Glow(76,87,Ice,.75f,73);
    for(int I=0;I<3;++I)
    {
     float U=Clamp(T*1.5f-I*.22f);
     Arc(71,383,62*U,16*U,0,2*Pi,Ice,std::sin(Pi*U));
    }break;
   case 19: // Sun. Rays spread over the high branches.
    Glow(71,83,Amber,1,105);
    for(int I=0;I<20;++I)
    {
     float B=Pi*I/10,R=36+P*(I%2?54:83);
     Line(71+33*std::cos(B),83+33*std::sin(B),71+R*std::cos(B),83+R*std::sin(B),Amber,1-P*.72f,2);
    }break;
   case 20: // Aeon. Light rises through the figure to the opening overhead.
    for(int I=-3;I<=3;++I)
    {
     float Y=363-P*293+I*I*3;
     Line(71+I*8,Y,71+I*8,Y+60, Pearl, .62f-.11f*std::abs(I),2);
    }
    Arc(71,60,34,10,0,2*Pi*P,Amber,1);break;
   case 21: // Universe. Complete an orbit around the figure.
    for(int I=0;I<3;++I)
    {
     float B=2*Pi*(P+I/3.f);
     Arc(71,241,71,170,B-1.1f,1.1f,Leaf,.84f);
     Glow(71+71*std::cos(B),241+170*std::sin(B),I?Amber:Pearl,1,13);
    }break;
  }
 }
}

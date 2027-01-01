#pragma once
#include <vector>

// Measure in words or Han characters, but splice at whole paragraph boundaries
// in the original string. Leave the opening and ending intact whenever possible.
namespace ForestEpilogueEdit
{
 // Never append extra scenes after the ending. Vary the seam for a second edit.
 template<class String> int InteriorBreak(const String& Text,int Length,int Attempt)
 {
  int Best=-1,Distance=Length;
  const int Pivot=Attempt==1?Length/2:Attempt==2?Length/3:Length*2/3;
  bool HasText=false,AfterBreak=false;
  for(int I=0;I<Length;++I)
  {
   if(Text[I]=='\r'||Text[I]=='\n'){AfterBreak=true;continue;}
   if(Text[I]==' '||Text[I]=='\t')continue;
   const int D=I>Pivot?I-Pivot:Pivot-I;
   if(HasText && AfterBreak && D<Distance){Best=I;Distance=D;}
   HasText=true;AfterBreak=false;
  }
  return Best;
 }
 struct Span { int Begin=0,End=0,Min=0,Target=0,Max=0; };
 template<class String,class Measure>
 Span Choose(const String& Text,int Length,int Low,int High,Measure Size)
 {
  struct Paragraph {int Begin,End,Units;};
  std::vector<Paragraph> P;
  for(int I=0;I<Length;)
  {
   int B=I;
   while(I<Length && Text[I]!='\n' && Text[I]!='\r')++I;
   const int N=Size(B,I);
   if(N>0)P.push_back({B,I,N});
   while(I<Length && (Text[I]=='\n'||Text[I]=='\r'))++I;
  }
  const int Total=Size(0,Length),Aim=(Low+High)/2;
  const int Desired=Total>Aim?Total-Aim+80:120;
  Span Best{0,Length,Low,Aim,High};
  int Score=2147483647;
  for(int I=0;I<int(P.size());++I)
  {
   int N=0;
   for(int J=I;J<int(P.size());++J)
   {
    N+=P[J].Units;
    const int Outside=Total-N;
    if(Aim-Outside<40)continue;
    const int Diff=N>Desired?N-Desired:Desired-N;
    const int Cost=Diff+(I==0?120:0)+(J==int(P.size())-1?160:0);
    if(Cost<Score)
    {
     Score=Cost;
     Best={P[I].Begin,P[J].End,Low-Outside<20?20:Low-Outside,Aim-Outside,High-Outside};
    }
    if(N>=Desired)break;
   }
  }
  return Best;
 }
}

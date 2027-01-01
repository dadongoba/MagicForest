#include <cassert>
#include <iostream>
#include <string>
#include "ForestEpilogueEdit.h"

int main(int argc, char** argv)
{
 // The host feeds paragraph measures, never story text. Return paragraph indices.
 if(argc>3)
 {
  std::string S;
  for(int I=3;I<argc;++I){if(I>3)S+='\n';S+='p';}
  auto Span=ForestEpilogueEdit::Choose(S,int(S.size()),std::stoi(argv[1]),std::stoi(argv[2]),
   [&](int B,int E){int N=0;for(int I=B;I<E;++I)if(S[I]=='p')N+=std::stoi(argv[3+I/2]);return N;});
  std::cout<<Span.Begin/2<<" "<<(Span.End-1)/2<<" "<<Span.Min<<" "<<Span.Max<<" "<<Span.Target;
  return 0;
 }
 for(int Attempt=1;Attempt<=3;++Attempt)
 {
  for(const std::string S:{"","one","only one\r\n  ","\n single paragraph\n"})
   assert(ForestEpilogueEdit::InteriorBreak(S,int(S.size()),Attempt)==-1);
  const std::string S="start\r\n\r\nnext\nlast";
  const auto I=ForestEpilogueEdit::InteriorBreak(S,int(S.size()),Attempt);
  assert(I==9 || I==14);
  assert(S[I-1]=='\n' && I<int(S.size()));
 }
 int Cases=0;
 for(int Total=150;Total<=1100;++Total)for(int Parts:{1,2,4,8,13})for(int Low:{400,435,600,696})
 {
  const int High=Low<500?500:800;
  if(Total>=Low && Total<=High)continue;
  std::string S;
  for(int I=0;I<Parts;++I){if(I)S+="\r\n\r\n";S+=std::string(Total/Parts+(I<Total%Parts),'x');}
  auto Count=[&](int B,int E){int N=0;for(int I=B;I<E;++I)N+=S[I]=='x';return N;};
  auto V=ForestEpilogueEdit::Choose(S,int(S.size()),Low,High,Count);
  assert(V.Begin>=0 && V.Begin<V.End && V.End<=int(S.size()));
  assert(!V.Begin || S[V.Begin-1]=='\n');
  assert(V.End==int(S.size()) || S[V.End]=='\r');
  const int Kept=Total-Count(V.Begin,V.End);
  assert(V.Min>0 && V.Target>=V.Min && V.Target<=V.Max);
  assert(Kept+V.Min>=Low && Kept+V.Max<=High && Kept+V.Target==(Low+High)/2);
  ++Cases;
 }
 std::cout<<Cases<<" paragraph edit checks passed\n";
}

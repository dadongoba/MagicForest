#pragma once
#include <algorithm>
#include <vector>

// Offsets into the original string. Fits(start, end) measures a half-open range
// with exactly the same wrapping policy and font as the on-screen Slate block.
namespace ForestDawnPages
{
 inline int IllustrationRow(int Commission, int Day)
 {
  return Day>=1 && Day<=3 && Commission>=1 && Commission<=9 && (Commission-1)%3+1==Day
   ? (Commission-1)/3 : -1;
 }
 inline bool IsSpace(unsigned C){return C==32 || C==9 || C==10 || C==13 || C==0x3000;}
 inline bool Closing(unsigned C)
 {
  return C==',' || C=='.' || C=='!' || C=='?' || C==';' || C==':' || C==')' ||
   C==0x3002 || C==0x3001 || C==0xff0c || C==0xff01 || C==0xff1f || C==0x2019 ||
   C==0x201d || C==0xff09 || C==0x300d || C==0x300b || C==0xff1b || C==0xff1a;
 }
 inline bool Safe(unsigned L,unsigned R)
 {
  return !(L>=0xd800 && L<=0xdbff && R>=0xdc00 && R<=0xdfff) &&
    !(L==13 && R==10) && L!=0x200d && R!=0x200d &&
    !(R>=0x300 && R<=0x36f) && !(R>=0xfe00 && R<=0xfe0f);
 }
 template<class Str,class Measure>
 std::vector<int> Breaks(const Str& Text, int Count, Measure Fits)
 {
  std::vector<int> Ends;
  for(int Start=0;Start<Count;)
  {
   int Low=Start,High=std::min(Count,Start+256);
   while(High<Count)
   {
    while(High<Count && !Safe(Text[High-1],Text[High]))++High;
    if(!Fits(Start,High))break;
    Low=High;High=std::min(Count,Start+2*(High-Start));
   }
   while(Low<High)
   {
    int Mid=(Low+High+1)/2;
    int Probe=Mid;
    while(Probe<Count && !Safe(Text[Probe-1],Text[Probe]))++Probe;
    if(Probe<=High && Fits(Start,Probe))Low=Probe;
    else High=Mid-1;
   }
   int End=Low;
   if(End<Count)
   {
    int Word=0,Sentence=0,Paragraph=0;
    for(int J=End;J>Start;--J)
    {
     unsigned L=Text[J-1],R=Text[J];
     if(!Safe(L,R) || Closing(R))continue;
     if(!Paragraph && L=='\n')Paragraph=J;
     if(!Sentence && (L==0x3002 || L==0xff01 || L==0xff1f || L==0x201d ||
       ((L=='.'||L=='?'||L=='!') && IsSpace(R))))Sentence=J;
     if(!Word && (IsSpace(L) || L=='-' || Closing(L) || (L>=0x3000 && R>=0x3000)))Word=J;
    }
    if(Paragraph>Start+(Low-Start)/2)End=Paragraph;
    else if(Sentence>Start+2*(Low-Start)/3)End=Sentence;
    else if(Word>Start)End=Word;
    if(End<=Start){End=Start+1;while(End<Count && !Safe(Text[End-1],Text[End]))++End;}
   }
   Ends.push_back(End);Start=End;
  }
  return Ends;
 }
}

#pragma once
#include <algorithm>
#include <string>
#include <vector>
namespace ForestReadingPages {
// Measure is supplied by Slate; keep pagination testable without the engine.
template<class Measure> std::vector<std::u16string> Split(const std::u16string& Text,float Width,int Lines,Measure GlyphWidth) {
 std::vector<std::u16string> Pages;Width=std::max(1.f,Width);Lines=std::max(1,Lines);
 for(size_t Start=0;Start<Text.size();) {
  size_t End=Start,Paragraph=Start,Sentence=Start;float Used=0;int Line=1;
  while(End<Text.size()) {
   const char16_t C=Text[End];float W=std::max(0.f,GlyphWidth(C));
   int NextLine=Line;float NextUsed=Used;
   if(C==u'\n'){++NextLine;NextUsed=0;}else if(Used>0 && Used+W>Width){++NextLine;NextUsed=W;}else NextUsed+=W;
   if(NextLine>Lines && End>Start)break;
   Line=NextLine;Used=NextUsed;++End;
   if(C==u'\n')Paragraph=End;
   if(C==u'。'||C==u'！'||C==u'？'||C==u'；')Sentence=End;
  }
  if(End<Text.size()) {
   const size_t Count=End-Start;
   if(Paragraph>Start && Paragraph-Start>=Count/2)End=Paragraph;
   else if(Sentence>Start && Sentence-Start>=Count*3/4)End=Sentence;
  }
  if(End==Start)++End;
  Pages.push_back(Text.substr(Start,End-Start));Start=End;
 }
 if(Pages.empty())Pages.push_back(u"");return Pages;
}
}

#pragma once

// Format a display copy only. Leave dialogue history, user input, translations
// and the stored story untouched. Slate handles visual wrapping at the panel width.
namespace ForestDisplayText
{
 enum class ELayout { Paragraph, Rows, Book };

 inline bool IsCJK(unsigned C)
 {
  return (C>=0x3000 && C<=0x30ff) || (C>=0x3400 && C<=0x9fff) ||
         (C>=0xf900 && C<=0xfaff) || (C>=0xff01 && C<=0xff60);
 }

 template<class String>
 auto OutputLength(const String& S)->decltype(S.Len()){return S.Len();}
 template<class String>
 auto OutputLength(const String& S)->decltype(S.size()){return S.size();}
 template<class String>
 String Format(const String& Source,ELayout Layout=ELayout::Paragraph)
 {
  String Result;
  unsigned Last=0;
  int Breaks=0,Gap=0,Index=0;
  bool AfterCR=false;
  auto Latin=[](unsigned Letter){return (Letter>='A' && Letter<='Z') || (Letter>='a' && Letter<='z');};
  bool AfterLetter=false;
  for(auto C:Source)
  {
   ++Index;
   const bool CRLF=AfterCR && C=='\n';
   AfterCR=C=='\r';
   if(CRLF)continue;
   if(C=='\n' || C=='\r' || C==0x0b || C==0x0c || C==0x85 || C==0x2028 || C==0x2029)
   {
    ++Breaks;
    continue;
   }
   if(C==' ' || C=='\t' || C==0xa0 || (C>=0x2000 && C<=0x200a) ||
      C==0x202f || C==0x205f || C==0x3000)
   {
    ++Gap;
    continue;
   }
   if(Last && Breaks && Layout!=ELayout::Paragraph)
   {
    Result+=static_cast<decltype(C)>('\n');
    if(Breaks>1 && Layout==ELayout::Book)Result+=static_cast<decltype(C)>('\n');
   }
   else if(Last && !Breaks && Layout!=ELayout::Paragraph)
   {
    // Keep deliberate spacing within a row or a printed paragraph.
    for(int I=Index-1-Gap;I<Index-1;++I)Result+=Source[I];
   }
   else if(Last && (Breaks || Gap) && !(IsCJK(Last) && IsCJK(C)))
   {
    // A hard return inside a sentence must not glue English words together.
    if(!Breaks || (C!=',' && C!='.' && C!='!' && C!='?' && C!=':' && C!=';' && C!=')' &&
                  C!=0x2019 && C!=0x201d && Last!='(' && Last!=0x201c))
     Result+=static_cast<decltype(C)>(' ');
   }
   // The CJK typeface has a full-width right quote. Replace only a
   // contraction or possessive between letters, never quoted speech.
   if(Last==0x2019 && AfterLetter && Latin(C) && !Breaks && !Gap)
    Result[OutputLength(Result)-1]=static_cast<decltype(C)>(0x27);
   Result+=C;
   AfterLetter=Latin(Last) && !Breaks && !Gap;
   Last=C;
   Gap=0;
   Breaks=0;
  }
  return Result;
 }
}

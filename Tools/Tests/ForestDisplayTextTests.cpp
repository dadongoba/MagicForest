#include "ForestDisplayText.h"
#include <cassert>
#include <cstdio>
#include <string>

int main()
{
 using namespace ForestDisplayText;
 using Text=std::u16string;
 int Cases=0;
 const auto Check=[&](const Text& Input,const Text& Expected,ELayout Layout=ELayout::Paragraph){
  const Text Original=Input;
  const Text Result=Format(Input,Layout);
  assert(Result==Expected && Format(Result,Layout)==Expected && Input==Original);
  ++Cases;
 };
 Check(u"\t\r\n　\n\u2028",u"");
 Check(u" \n到 了。\r\n \t\n等我。\n",u"到了。等我。");
 Check(u"  Wait\r\n \t\nfor\u2028me.\n",u"Wait for me.");
 Check(u"A\nwell-worn\nbook\n.",u"A well-worn book.");
 Check(u"You: “\nIt’s safe.\n”",u"You: “It's safe.”");
 Check(u"送信的 Fawnia\n在门外。",u"送信的 Fawnia 在门外。");
 Check(u"Fire\n6 · Wind\t0 · Water 0",u"Fire 6 · Wind 0 · Water 0");
 Check(u"单行。\r\n下段。",u"单行。\n下段。",ELayout::Book);
 Check(u"Two  spaces\r\n\r\nA new paragraph.",u"Two  spaces\n\nA new paragraph.",ELayout::Book);
 Check(u"Press E   Gather\r\n \t\r\nQ   Talk\n",u"Press E   Gather\nQ   Talk",ELayout::Rows);
 Check(u"一封信。\n\n\n \r\n又一封。",u"一封信。\n\n又一封。",ELayout::Book);
 Check(u"\r\nA letter 🌱 and e\u0301.\n",u"A letter 🌱 and e\u0301.");
 Check(u"Fawnia’s note",u"Fawnia's note",ELayout::Book);
 Check(u"‘She’s here.’",u"‘She's here.’",ELayout::Rows);
 Check(u"‘她来了。’",u"‘她来了。’");
 Check(u"Today’s commissions",u"Today's commissions",ELayout::Rows);
 Check(u"Draw today’s fortunes.\n\nE   Draw",u"Draw today's fortunes.\nE   Draw",ELayout::Rows);
 for(const Text& Break:{Text(u"\r"),Text(u"\n"),Text(u"\r\n"),Text(u"\u2028"),Text(u"\u2029"),Text(u"\u0085")})
 {
  const Text Blank=Break+u" \t\u3000\u00a0"+Break+Break;
  Check(Blank+u"The"+Blank+u"river"+Blank+u"is"+Blank+u"still."+Blank,u"The river is still.");
  Check(u"风"+Blank+u"停了。",u"风停了。");
  Check(u"Fawnia"+Break+u"Wait!",u"Fawnia\nWait!",ELayout::Book);
  Check(u"Fawnia"+Blank+u"Wait!",u"Fawnia\n\nWait!",ELayout::Book);
  Check(u"Fawnia"+Blank+u"Wait!",u"Fawnia\nWait!",ELayout::Rows);
 }
 std::printf("%d bilingual display cases passed, including blank rows, word spacing and book paragraphs\n",Cases);
}

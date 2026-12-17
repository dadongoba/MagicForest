#pragma once
#include "CoreMinimal.h"
#include "ForestLanguage.h"

// A glimpse of each fortune. The numerical rules stay in the guide and inventory.
namespace ForestFortuneText
{
 struct FVerse { const TCHAR* Id; const TCHAR* Chinese; const TCHAR* English; };
 inline constexpr FVerse Verses[]={
  {TEXT("0"),TEXT("女巫刚念完咒语，林子里的回声便又施了一遍魔法。"),TEXT("The witch finishes her spell. An echo in the woods casts it all over again.")},
  {TEXT("I"),TEXT("魔术师摊开空空的手掌。两滴露水在掌心相遇，合成一颗，滚回溪里。"),TEXT("The Magus opens an empty hand. Two dewdrops meet in his palm and roll back into the brook as one.")},
  {TEXT("II"),TEXT("女祭司掀起面纱，风落进了湖里，湖水却吹动了树梢。"),TEXT("The Priestess lifts her veil. The wind falls into the lake, and the lake stirs the treetops.")},
  {TEXT("III"),TEXT("女皇走过花园，每一根已经破土的嫩芽都悄悄长高了一寸。"),TEXT("As the Empress crosses the garden, every shoot above the soil grows an inch taller.")},
  {TEXT("IV"),TEXT("皇帝俯身添了一把柴，壁炉里的火一下子照亮了整座大厅。"),TEXT("The Emperor leans down to feed the fire. In a breath, the hearth lights the whole hall.")},
  {TEXT("V"),TEXT("教皇把钟声最响的那一刻封进了琥珀。贴近耳边，钟声依旧。"),TEXT("The Hierophant seals the loudest peal of the bell in amber. Hold it to your ear. It rings as clear as ever.")},
  {TEXT("VI"),TEXT("恋人在篝火旁交换了秘密。风从此有了温度，火也学会了吹口哨。"),TEXT("The lovers trade secrets by the fire. The wind learns to give warmth, and the flames learn to whistle.")},
  {TEXT("VII"),TEXT("战车驶上岔路，沿途捎上三位旅人，又赶在日落前汇入了车队。"),TEXT("The Chariot takes a side road, gathers three travellers and rejoins the caravan before dusk.")},
  {TEXT("VIII"),TEXT("天平轻轻一晃，最响的那口钟放低了声音，恰好让人听见远处的风铃。"),TEXT("The scales tilt. The loudest bell softens just enough for you to hear the distant chimes.")},
  {TEXT("IX"),TEXT("隐者提灯走进夜色。万籁俱寂，只听得见瀑布的轰鸣。"),TEXT("The Hermit carries his lamp into the night. Every sound falls away except the roar of the falls.")},
  {TEXT("X"),TEXT("命运之轮转过一格，火化作风，风落成雨，雨滴溅起了火星。"),TEXT("The wheel turns a notch. Fire becomes wind, wind falls as rain, and raindrops scatter sparks.")},
  {TEXT("XI"),TEXT("狮子仰头长啸，山谷里像有三头雄狮在齐声咆哮。"),TEXT("A lion throws back its head. The valley rings as if three lions were roaring together.")},
  {TEXT("XII"),TEXT("从树枝上倒过来看，炉火吸走了暖意，雨水也在一滴滴地飞回云里。"),TEXT("Hanging upside down, you see the fire draw warmth away and the rain fly back into the clouds, drop by drop.")},
  {TEXT("XIII"),TEXT("死神经过窗前，烛台上最微弱的那簇火苗熄灭了。"),TEXT("Death passes the window. The faintest flame on the candle stand goes out.")},
  {TEXT("XIV"),TEXT("两只杯子轻轻一碰，霜冻从花瓣上偷走的暖意，便一丝不少地还了回来。"),TEXT("Two cups touch. Every bit of warmth the frost stole from the petals finds its way back.")},
  {TEXT("XV"),TEXT("恶魔替你翻了一页。接下来那句咒语，偏偏会照着相反的意思应验。"),TEXT("The Devil turns the page for you. The very next spell will do the opposite of what you intended.")},
  {TEXT("XVI"),TEXT("一道闪电劈过山头，最高的塔只剩下了半截。"),TEXT("Lightning strikes the hilltop. The tallest tower stands at half its height.")},
  {TEXT("XVII"),TEXT("星光落向林间，原本微弱的风也有了吹满船帆的力量。"),TEXT("Starlight falls among the trees. A breeze that barely stirred the leaves can fill a sail.")},
  {TEXT("XVIII"),TEXT("月亮一升起来，白日里还能蹚过的小溪，已经深得可以行船了。"),TEXT("The moon rises. The brook you waded across this afternoon is deep enough to float a boat.")},
  {TEXT("XIX"),TEXT("日光倾泻而下，万物的力量在这一刻一同盛放。"),TEXT("Sunlight pours down. For one bright moment, the power in all things bursts into bloom.")},
  {TEXT("XX"),TEXT("号角响起，泉眼里涌出了火焰，壁炉里淌出一股清泉。"),TEXT("A horn sounds. Flames spring from the well, and a clear stream flows from the hearth.")},
  {TEXT("XXI"),TEXT("一颗露珠里也有一片星空。露珠落进湖里，满天的星星便跟着落了进去。"),TEXT("A dewdrop holds a sky of its own. When it falls into the lake, a whole heaven of stars falls with it.")}
 };

 inline FString Verse(FName Id)
 {
  for(const auto& Row:Verses)
   if(Id==FName(Row.Id))return ForestLanguage::Pick(Row.Chinese,Row.English);
  return ForestLanguage::Pick(TEXT("瓶中的微光落在牌面上，慢慢显出一道花纹。"),TEXT("The light settles on the card, tracing a faint pattern."));
 }

 inline FString DrawStatus(int32 Drawn,int32 Limit)
 {
  if(Limit<=0)return {};
  const int32 Left=Limit-Drawn;
  if(Left<=0)
   return Limit==3?ForestLanguage::Pick(TEXT("今日的三张日运已经集齐。"),TEXT("You have drawn all three fortunes for today.")):
                   ForestLanguage::Pick(TEXT("今日的日运已经集齐。"),TEXT("You have drawn all your fortunes for today."));
  if(Left==1)return ForestLanguage::Pick(TEXT("今天还可以抽一张日运。"),TEXT("You can draw one more fortune today."));
  return FString::Format(*ForestLanguage::Pick(TEXT("今天还可以抽 {0} 张日运。"),TEXT("You can draw {0} more fortunes today.")),{Left});
 }
 inline FString BeforeDraw()
 {
  return ForestLanguage::Pick(TEXT("工作台上的药瓶正泛着微光。走近一只，按 E 抽取日运。"),TEXT("The bottles on the worktable are glowing. Walk up to one and press E to draw a fortune."));
 }
}

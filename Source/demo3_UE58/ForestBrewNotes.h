#pragma once
// Public copy only. Reading an existing grade never changes the assessment.
namespace ForestBrewNotes
{
 struct FLine { const TCHAR* Zh; const TCHAR* En; };
 // Success, unusable brew, then short/excess for fire, wind and water in that order.
 inline constexpr FLine Lines[9][8]={
  {
   {TEXT("炉砖从外到里都干透了。Natta 可以开炉了。"),TEXT("The bricks dried to the core. Natta can light the furnace.")},
   {TEXT("Natta 没拿到能用的药。新炉还得空着。"),TEXT("Natta had no usable brew. The new furnace will have to wait.")},
   {TEXT("火太弱，砖芯还潮。"),TEXT("The heat never reached the damp core.")},
   {TEXT("火太急，炉砖表面容易裂。"),TEXT("The sudden heat could crack the bricks.")},
   {TEXT("药压住了原本的气流。"),TEXT("The brew stilled the air.")},
   {TEXT("风一阵紧一阵松，炉砖受热不匀。"),TEXT("The extra draught heated the bricks unevenly.")},
   {TEXT("药还抽走了水分，原本不需要这一步。"),TEXT("The brew drew out moisture unnecessarily.")},
   {TEXT("药里带了水，炉壁更难干透。"),TEXT("The added water kept the bricks damp.")}
  },
  {
   {TEXT("旧铁烧红后还能稳稳搁在砧上。弯的地方敲直了。"),TEXT("The hot iron held its shape on the anvil. The bend came out.")},
   {TEXT("没拿到能用的药，Natta 只好把弯铁搁在一边。"),TEXT("With no usable brew, Natta set the bent iron aside.")},
   {TEXT("火候不够，旧铁还敲不动。"),TEXT("The iron stayed too cold to bend.")},
   {TEXT("火太旺，铁件的边都快烧软了。"),TEXT("Too much heat softened the edges.")},
   {TEXT("风太弱，砧边的闷气散不掉。"),TEXT("Too little air reached the anvil.")},
   {TEXT("风太猛，锤子难落准。"),TEXT("The gusts threw off her hammer blows.")},
   {TEXT("药还抽走了水分，原本不需要这一步。"),TEXT("The brew drew out moisture unnecessarily.")},
   {TEXT("水来得太早，铁还没敲直就凉了。"),TEXT("Water cooled the iron before it was straight.")}
  },
  {
   {TEXT("缝里的旧污洗净了。两截铁烧红后一锤接牢，又能用了。"),TEXT("The clean edges took the weld. The iron is fit for use again.")},
   {TEXT("没有能用的药，拆下的铁件还接不回去。"),TEXT("Without a usable brew the iron pieces stayed apart.")},
   {TEXT("接缝没烧透，敲了也合不牢。"),TEXT("The joint was too cool to weld.")},
   {TEXT("火烧过了头，接缝变了形。"),TEXT("Excess heat warped the joint.")},
   {TEXT("风箱鼓不起来，炉火忽明忽暗。"),TEXT("The bellows barely moved. The flame faltered.")},
   {TEXT("风箱送风太猛，接缝难烧匀。"),TEXT("The blast heated the seam unevenly.")},
   {TEXT("水太少，铁缝里的旧污没泡开。"),TEXT("Too little water left dirt in the seams.")},
   {TEXT("水漫过了头，小铁件难捞。"),TEXT("The small pieces were hard to retrieve.")}
  },
  {
   {TEXT("风撑满了小帆。Fawnia 赶得上送信，信袋也干干爽爽。"),TEXT("The sail filled. Fawnia was on her way with a dry bag of letters.")},
   {TEXT("Fawnia 没拿到能用的药，没能借风抄近路。"),TEXT("With no usable brew, Fawnia lost her shortcut across the river.")},
   {TEXT("药带走了原本要留住的热量。"),TEXT("The brew drew away heat that was needed.")},
   {TEXT("信袋被烘得发烫，得挪开护好。"),TEXT("Heat forced her to move the mailbag.")},
   {TEXT("风只掀起帆角，小舟走得慢。"),TEXT("The wind barely lifted the sail. The boat crept along.")},
   {TEXT("风把帆扯得太紧，船头很难扳回来。"),TEXT("The wind kept pulling the boat off course.")},
   {TEXT("药还抽走了水分，原本不需要这一步。"),TEXT("The brew drew out moisture unnecessarily.")},
   {TEXT("信袋受了潮，信也得赶紧晾。"),TEXT("The mailbag got wet. The letters need airing.")}
  },
  {
   {TEXT("货舟到了岸。封口胶还软着，里面的药粉一粒也没受潮。"),TEXT("The boat arrived with supple seals and dry powder.")},
   {TEXT("没有能用的药，Fawnia 没能按计划运走药粉。"),TEXT("Without a usable brew, Fawnia could not ship the powder as planned.")},
   {TEXT("药带走了原本要留住的热量。"),TEXT("The brew drew away heat that was needed.")},
   {TEXT("封口胶被烤干了，一碰就容易裂。"),TEXT("The heat left the seals brittle.")},
   {TEXT("这阵风推得动小舟，推不动满载的货舟。"),TEXT("The wind fell short of what a laden boat needs.")},
   {TEXT("风太猛，船上的药包放不稳。"),TEXT("The gusts tossed the packets about.")},
   {TEXT("封口胶太干，容易裂开。"),TEXT("The dry seals could split.")},
   {TEXT("水浸过封口，药粉也受了潮。"),TEXT("Water seeped past the seals into the powder.")}
  },
  {
   {TEXT("烟道通了，补漏的泥也和匀了。屋里能歇脚，还能吃上热饭。"),TEXT("The flue is clear, the clay is ready and a hot meal awaits.")},
   {TEXT("没拿到能用的药，Fawnia 还没法把歇脚处收拾好。"),TEXT("With no usable brew, Fawnia had to leave the shelter unfinished.")},
   {TEXT("锅里冒了热气，食物却还没熟透。"),TEXT("The food steamed but was raw inside.")},
   {TEXT("火太急，锅底的食物焦了。"),TEXT("The fierce heat scorched the food.")},
   {TEXT("风送不到烟道深处，烟还堵在里面。"),TEXT("Smoke lingered deep in the flue.")},
   {TEXT("风刮得太急，器具都摆不稳。"),TEXT("The gusts knocked the tools about.")},
   {TEXT("土团掰开还有干芯，揉不成泥。"),TEXT("The clods stayed dry at the centre.")},
   {TEXT("泥和得太稀，补上去就往下淌。"),TEXT("The wet clay slid off the patch.")}
  },
  {
   {TEXT("墨迹干了，纸角也没焦。Morganna 能把旧稿一页页收好了。"),TEXT("The ink dried and the edges stayed intact. Morganna can file the pages.")},
   {TEXT("没拿到能用的药，Morganna 只好把湿稿继续摊着。"),TEXT("Without a usable brew, Morganna left the damp pages spread out.")},
   {TEXT("火太弱，纸上还留着湿墨。"),TEXT("The faint heat left the ink wet.")},
   {TEXT("火太旺，纸边一碰就碎。"),TEXT("The heat made the edges brittle.")},
   {TEXT("纸页间不透风，潮气散不去。"),TEXT("Moisture stayed trapped between the pages.")},
   {TEXT("风翻乱了还没晾干的稿子。"),TEXT("The draught scattered the damp pages.")},
   {TEXT("药还抽走了水分，原本不需要这一步。"),TEXT("The brew drew out moisture unnecessarily.")},
   {TEXT("纸刚晾干一点，又被药里的水打湿了。"),TEXT("The added water dampened the pages again.")}
  },
  {
   {TEXT("墨调得开，落笔也清楚。字干透了，稿页可以叠起来了。"),TEXT("The ink ran smoothly and dried clear. The pages can be stacked.")},
   {TEXT("没有能用的药，Morganna 没能把新稿写完收好。"),TEXT("Without a usable brew, Morganna could not finish the manuscript.")},
   {TEXT("墨还没干，叠起来就会印到下一页。"),TEXT("The wet ink would mark the next sheet.")},
   {TEXT("火太旺，稿纸被烤坏了。"),TEXT("The heat scorched the manuscript.")},
   {TEXT("纸边的墨气迟迟散不去。"),TEXT("The smell of ink hung over the page.")},
   {TEXT("风翻动纸页，没干的字容易蹭花。"),TEXT("The pages fluttered against the wet ink.")},
   {TEXT("水不够，浓墨在笔尖化不开。"),TEXT("The ink was too thick to flow.")},
   {TEXT("水添多了，墨色浅，纸也软了。"),TEXT("The thin ink left the paper limp.")}
  },
  {
   {TEXT("纸浆揉匀了，木封面上的字也烙得清清楚楚。"),TEXT("The pulp came out smooth and the lettering on the wood is clear.")},
   {TEXT("没拿到能用的药，Morganna 没能做好这册书。"),TEXT("Without a usable brew, Morganna could not finish the book.")},
   {TEXT("烙痕太浅，木纹把字吃掉了。"),TEXT("The faint letters disappeared into the grain.")},
   {TEXT("烙得太深，木面焦坏了。"),TEXT("The brand charred the cover.")},
   {TEXT("风带不走工作台边的潮气。"),TEXT("The damp air hung over the table.")},
   {TEXT("风卷起帘子，连纸料也跟着动。"),TEXT("The curtain blew into the paper stock.")},
   {TEXT("纸浆里还有硬块，压不成平整的纸。"),TEXT("Hard lumps kept the paper uneven.")},
   {TEXT("纸浆太稀，捞不成整张纸。"),TEXT("The thin pulp would not hold together.")}
  }
 };
 inline int Select(int Grade,bool Unusable,const int* Target,const int* Actual)
 {
  if(Unusable)return 1;
  if(Grade<=1)return 0;
  int Best=-1;
  long long Biggest=0;
  for(int I=0;I<3;++I)
  {
   const long long Delta=static_cast<long long>(Actual[I])-Target[I];
   const long long Magnitude=Delta<0?-Delta:Delta;
   if(Magnitude>Biggest){Biggest=Magnitude;Best=2+2*I+(Delta>0);}
  }
  return Best<0?1:Best;
 }
 inline const TCHAR* Get(int Id,int Choice,bool English)
 {
  if(Id<1 || Id>9 || Choice<0 || Choice>=8)return English?TEXT("The brew has been recorded."):TEXT("这瓶药已记入手札。");
  const auto& Line=Lines[Id-1][Choice];
  return English?Line.En:Line.Zh;
 }
}

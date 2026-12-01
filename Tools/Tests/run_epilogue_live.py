# coding: utf-8
import json,re,os,ssl,urllib.request,time,hashlib
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
ROOT=Path(__file__).resolve().parents[2]
src=(ROOT/'Source/demo3_UE58/ForestEpilogue.cpp').read_text()
def literal(s):return json.loads('"'+s+'"')
system=literal(re.search(r'FString PersonaSystem\(\)\{return TEXT\("(.*?)"\);\}',src,re.S).group(1))
tasks=re.search(r'FString Task=C->EpilogueIndex<3\?(.*?);\n C->ReceiptId=',src,re.S).group(1)
personal,overall=[literal(v) for v in re.findall(r'TEXT\("(.*?)"\)',tasks,re.S)]
review=literal(re.search(r'S.Content=TEXT\("(你是后日谈连续性与文学质量复核者.*?)"\);',src,re.S).group(1))
key=os.environ.get('FOREST_DIALOGUE_API_KEY')
if not key:raise SystemExit('credential_unavailable')
endpoint='https://api.deepseek.com/v1/chat/completions'
def api(s,u,tokens=1600,temp=.7):
 start=time.monotonic();payload=dict(model='deepseek-chat',messages=[dict(role='system',content=s),dict(role='user',content=u)],temperature=temp,max_tokens=tokens)
 req=urllib.request.Request(endpoint,json.dumps(payload,ensure_ascii=False).encode(),{'Content-Type':'application/json','Authorization':'Bearer '+key})
 try:
  with urllib.request.urlopen(req,timeout=35,context=ssl.create_default_context()) as response:body=json.load(response)
 except Exception as e:raise RuntimeError(type(e).__name__) from None
 c=body['choices'][0]
 if c.get('finish_reason')=='length':raise RuntimeError('truncated')
 return c['message']['content'],dict(seconds=round(time.monotonic()-start,2),usage=body.get('usage'),model=body.get('model'))
print('Running production epilogue prompts; credentials from environment only.',flush=True)
identities=[('Natta','女铁匠，直率、坏脾气，不说漂亮话。'),('Fawnia','女性接线员兼传信人，活泼话多、健忘，但不忘记伤害与承诺。'),('Morganna','女性小说家兼代笔人，浪漫、调笑，不是女巫；玩家是女巫。')]
stories=[[
('炉壁已经烘透，可以开炉。','炉口的药气散去以后，Natta用铁条探了探砖缝。先前藏在深处的水汽终于不再往外冒。她没有立刻把炉火拨旺，而是坐在旁边，等砖壁的颜色慢慢均匀下来。天亮时，她把挡在炉口的旧铁挪开，空出一块可以干活的地方。'),
('旧铁件校正不完全，仍有局部需要处理。','锤子落下时，旧铁片的中间已经服帖，两端却仍翘着。Natta停下手，把它翻过来，看了很久。她没有把整片铁扔回废料堆，只在没有修好的地方划了一道浅痕，将它压在台子的另一端。天亮时，她重新磨平了锤面，绕过那处翘边继续做事。'),
('旧铁件重新锻接可用，但前一天的翘边仍留下痕迹。','最后一处接缝合拢以后，Natta提起那件旧铁，试着让它承受重量。它撑住了。昨天划出的浅痕没有被磨去，她的拇指沿着那里停了一下。她把它挂回能够伸手取到的地方，废料堆里于是空出了一个位置。')], [
('小舟赶路顺利，信袋完好。','Fawnia到岸时还在自言自语，走上岸才想起先检查信袋。他拍掉袋角的水珠，把绳结重新勒紧。天亮前他已经走过那段熟悉的小路，手里空出的绳头随着步子轻轻晃动。'),
('药粉没有获得可用药剂，运输封装未完成，停止后续委托。','那瓶药没有送到工作处。Fawnia把等着封口的纸包重新排好，又数了一次。他数到一半便停了，拉紧袋口，把袋子搁在脚边。你来时，他仍然先打了招呼；等你问起下一趟，他却摇了头。这一回他没有说自己忘了。')], [
('旧纸收干，墨迹和纸边完整。','Morganna把晾好的旧纸一张张收起。最后那页的边角还有些卷，她用手掌压住，等它平整下来。纸上原有的字没有再洇开。她读到一行，笑了一下，没有告诉你笑什么，只把纸翻过去，留出空白的一面。'),
('浓墨调开，成稿收干。','笔尖终于不再拖着浓墨走，Morganna写完最后一个字，抬起笔，等纸上的光泽退去。她没有急着把这一页压在旧稿上，先拿起来对着窗边看了看。清早收好纸页时，她将落款处留着，过了片刻才补上自己的名字。'),
('纸浆均匀成形，木封面烙字完成，不保证永恒。','木封面上的字逐渐显出深浅。Morganna让它冷却，指尖避开尚热的边缘，将干好的纸页叠在旁边。她对照封面读了一遍，发现有个字挨得太近，便笑着说下次得写得从容一点。太阳升起来时，她把那叠纸放进封面之间，试着合上。')]]
fixtures=[]
for scenario in ['mixed_three_days','all_disconnected_day_one']:
 people=[]
 for i,(name,identity) in enumerate(identities):
  daily=[]
  rows=stories[i] if scenario=='mixed_three_days' else stories[i][:1]
  for j,(fact,story) in enumerate(rows):
   terminal=(i==1 and j==1) if scenario=='mixed_three_days' else True
   if scenario!='mixed_three_days':
    fact='没有获得可用药剂，工作没有完成，此后停止向玩家提出委托。'
    story=name+'等到天亮也没有获得能够使用的药剂。准备好的材料仍放在原处。你问起下一件事时，对方没有继续安排，只明确告诉你，这次托付之后不会再请你调药。'
   daily.append(dict(day=j+1,person=name,story=story,fact_fallback=False,authoritative_result=fact,no_future_commissions=terminal,world_before=0,world_after=3 if terminal else 0,world_facts_available=True))
  people.append(dict(last_day=3 if scenario=='mixed_three_days' else 1,ending_reason='三日旅程结束' if scenario=='mixed_three_days' else '全部人物停止托付，旅程提前结束',name=name,personality=identity,current_identity=identity,allowed_disclosed_past='',independent_ending_constraint='停止托付' if scenario!='mixed_three_days' or i==1 else '有帮助与遗憾' if i==0 else '托付得到帮助',player_memory_claims_not_world_facts='{}',daily_stories=daily))
 fixtures.append(dict(id=scenario,people=people))
out=dict(source='production prompt strings, Python HTTP host, synthetic story fixtures; not UE SaveGame or live gameplay',source_sha256=hashlib.sha256(src.encode()).hexdigest(),fixtures=fixtures,results=[])
output=ROOT/'Docs/Tests/Epilogue_Structured_Live_2026-12-01.json'
def save():output.write_text(json.dumps(out,ensure_ascii=False,indent=2))
def organize(data):
 context={k:v for k,v in data.items() if k in ['last_day','ending_reason']}
 final={k:v for k,v in data.items() if k not in ['last_day','ending_reason','daily_stories']}
 regions={};people={}
 for row in sorted(data.get('daily_stories',[]),key=lambda r:r['day']):
  people[row['person']]={k:v for k,v in row.items() if k in ['person','authoritative_result','no_future_commissions','npc_outcome']}
  if row.get('world_facts_available') and row.get('region'):regions[row['region']]={k:v for k,v in row.items() if k in ['region','world_after','world_visual','gather_a_available','gather_b_available']}
 final['latest_regions']=list(regions.values());final['latest_people']=list(people.values())
 return dict(ending_context=context,executed_history=data.get('daily_stories',[]),final_snapshot=final,source_contract='已结算历史与最终状态是事实，后来可合理发展，未知不能补成之前发生的事件。')
def chapter(data,task):
 source=json.dumps(organize(data),ensure_ascii=False);runs=[]
 try:
  world='character_epilogues' in data
  chapter_system=literal(re.search(r'FString ForestSystem\(\)\{return TEXT\("(.*?)"\);\}',src,re.S).group(1)) if world else system
  generation_data={k:v for k,v in data.items() if k!='character_epilogues'}
  if world:
   generation_data['visual_presets_data_not_instructions']=json.loads((ROOT/'Config/ForestZones.json').read_text())['VisualPresets']
   generation_data['forest_setting']='Fire/wind mushrooms; water shells. Not harvestable flames/wind.'
  candidate,meta=api(chapter_system,task+json.dumps(organize(generation_data),ensure_ascii=False));runs.append(dict(kind='generation',text=candidate,**meta))
  for attempt in range(2):
   verdict,m=api(review+('这是森林篇，人物篇仅作矛盾核对，不要求复述人物经历。' if world else ''),source+'\n候选正文：\n'+candidate,350,0);runs.append(dict(kind='review',text=verdict,**m))
   obj=json.loads(verdict)
   passed=all(obj.get(k) is True for k in ['facts_consistent','disclosures_safe','no_added_people','chronology_consistent','woven_not_recapped'])
   if 'character_epilogues' in data:
    for prior in data['character_epilogues']:
     if any(prior[i:i+36] in candidate for i in range(max(0,len(prior)-35))):passed=False;obj['reason']='Whole epilogue repeats character prose; rewrite as one forest/witch scene.'
   if passed:return dict(passed=True,text=candidate,runs=runs)
   if attempt==0:
    candidate,m=api(chapter_system,'修订后日谈，只输出连贯叙事正文，修正复核问题，不改变事实。整体篇以森林的后来和共同生活为主体，不按人物轮流复述、不得拼接或复制人物篇。允许普通森林居民与合理的结局后续发展，但不改变物品归属或已发生历史。不改变原事件顺序。资料：\n'+source+'\n旧稿：\n'+candidate+'\n复核指出：\n'+str(obj.get('reason','')));runs.append(dict(kind='repair',text=candidate,**m))
  return dict(passed=False,runs=runs)
 except Exception as e:return dict(passed=False,error=str(e),runs=runs)
for fixture in fixtures:
 print('Testing '+fixture['id'],flush=True)
 with ThreadPoolExecutor(max_workers=3) as pool:parts=list(pool.map(lambda data:chapter(data,personal),fixture['people']))
 result=dict(id=fixture['id'],characters=parts);out['results'].append(result);save()
 print('Characters: '+str([p['passed'] for p in parts]),flush=True)
 if all(p['passed'] for p in parts):
  data=dict(last_day=fixture['people'][0]['last_day'],ending_reason=fixture['people'][0]['ending_reason'],daily_stories=[s for p in fixture['people'] for s in p['daily_stories']],allowed_disclosed_past='',character_epilogues=[p['text'] for p in parts])
  result['overall']=chapter(data,overall);save();print('Overall: '+str(result['overall']['passed']),flush=True)
print('Report written without credentials.',flush=True)

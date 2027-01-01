"""Live EN or ZH story regression (FOREST_STORY_LOCALE=zh for Chinese): production prompt literals, synthetic saved-result fixtures.
No UE callbacks, saves, UI or map execution is claimed. Keys are environment-only.
"""
import json,re,os,ssl,urllib.request,time,hashlib
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
ROOT=Path(__file__).resolve().parents[2]
SRC=(ROOT/'Source/demo3_UE58/ForestEpilogue.cpp').read_text()
TRAVEL=(ROOT/'Source/demo3_UE58/ForestTravelNarrativeSubsystem.cpp').read_text()
ZH=os.getenv('FOREST_STORY_LOCALE','en')=='zh'
KEY=os.environ['FOREST_DIALOGUE_API_KEY']
OUT=Path(os.environ.get('FOREST_STORY_REPORT',str(ROOT/'Saved/English_Story_Live_2026-12-10.json')))
def lit(s):return json.loads('"'+s+'"')
def fn(name):return lit(re.search(r'FString '+name+r'\(\)\{return TEXT\("((?:\\.|[^"\\])*)"\);\}',SRC).group(1))
append=lit(re.search(r'FString System\(bool Whole\).*?S\+=TEXT\("((?:\\.|[^"\\])*)"\)',SRC).group(1))
review=lit(re.search(r'S.Content=TEXT\("(你是后日谈连续性与文学质量复核者(?:\\.|[^"\\])*)"\);',SRC).group(1))
report={'complete':False,'limitations':['Synthetic result fixtures and HTTP host using production prompt literals; not UE state/callback/save/UI execution.','Semantic reviewer is the same provider; human reading remains necessary.'],'source_sha256':{'epilogue':hashlib.sha256(SRC.encode()).hexdigest(),'travel':hashlib.sha256(TRAVEL.encode()).hexdigest()},'epilogues':[],'travel':[]}
def save():OUT.write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n')
def api(system,user,tokens=2400,json_mode=False,temp=.7):
 payload={'model':'deepseek-flash','thinking':{'type':'disabled'},'messages':[{'role':'system','content':system},{'role':'user','content':user}],'max_tokens':tokens,'temperature':temp}
 if json_mode:payload['response_format']={'type':'json_object'}
 req=urllib.request.Request('https://api.deepseek.com/v1/chat/completions',json.dumps(payload,ensure_ascii=False).encode(),{'Content-Type':'application/json','Authorization':'Bearer '+KEY})
 with urllib.request.urlopen(req,timeout=45,context=ssl.create_default_context()) as response:r=json.load(response)
 report.setdefault('gateway_metrics',[]).append({'provider_usage':r.get('usage',{}),'max_tokens':tokens,'json_mode':json_mode})
 c=r['choices'][0]
 if c.get('finish_reason')=='length':raise ValueError('truncated')
 return c['message']['content']
def words(t):return len(re.findall(r"[A-Za-z]+(?:['’\-][A-Za-z]+)*",t))
config=json.loads((ROOT/'Config/ForestCommissionKnowledge.json').read_text())['entries']
world=json.loads((ROOT/'Config/ForestWorldRules.json').read_text());tasks={int(t['Id']):t for t in world['Commissions']}
people=['Natta','Fawnia','Morganna'];identities=['female forest blacksmith, repairs tools and furnaces','female operator and forest messenger, carries letters and packages','female novelist and ghostwriter, not the witch']
def count(t):
 return len(re.findall(r'[一-鿿]',t)) if ZH else words(t)
def text_for(prefix):
 return json.JSONDecoder().raw_decode(SRC.split(prefix,1)[1])[0]
def valid_plan(plan,data):
 ids={e['event_id'] for e in data['meta_events']}
 return (isinstance(plan,dict) and isinstance(plan.get('causal_links'),list) and all(isinstance(plan.get(k),str) and plan[k].strip() for k in ['new_event','career_life_resolution','past_present_choice','departure_decision'])
   and bool(plan.get('causal_links')) and all(isinstance(r,dict) and isinstance(r.get('consequence_used'),str) and r.get('meta_event_id') in ids and r.get('role') in ['obstacle','condition','choice'] and r.get('consequence_used','').strip() for r in plan['causal_links']))
def findings_ok(audit,prose):
 f=audit.get('findings',[])
 return len(f)==6 and len({r['dimension'] for r in f})==6 and all(isinstance(r.get('passed'),bool) and audit.get(r['dimension']) is r['passed'] and r['quote'].lower() in prose.lower() and len(r['analysis'].strip())>=12 for r in f)
import tempfile,subprocess
temp=tempfile.TemporaryDirectory()
exe=Path(temp.name)/'edit'
subprocess.run(['clang++','-std=c++17','-I'+str(ROOT/'Source/demo3_UE58'),str(ROOT/'Tools/Tests/ForestEpilogueEditTests.cpp'),'-o',str(exe)],check=True)
def edit(prose,low,high,attempt=1):
 paras=[m for m in re.finditer(r'[^\n\r]+',prose) if count(m.group())]
 start,end,a,b,aim=map(int,subprocess.check_output([str(exe),str(low),str(high),*[str(count(m.group())) for m in paras]]).split())
 left,right=paras[start].start(),paras[end].end()
 terms=[lit(t) for t in re.findall(r'TEXT\("((?:\\.|[^"\\])*)"\)',SRC.split('C->EpilogueEditBegin=Edit.Begin;',1)[1].split('S.Content=C->bEnglishEpilogue?',1)[1].split('U.Content+=Draft.Left',1)[0])]
 system=terms[int(ZH)]+terms[(2 if count(prose)<low else 4)+int(ZH)]
 user=terms[6+int(ZH)]%(a,b,aim)+prose[:left]+'\n<EDIT>\n'+prose[left:right]+'\n</EDIT>\n'+prose[right:]
 if count(prose)>high:
  n=count(prose[left:right])
  user=terms[6+int(ZH)]%(a,b,aim)+terms[8+int(ZH)]%(n,n-aim,aim)+'<EDIT>\n'+prose[left:right]+'\n</EDIT>'
 if count(prose)<low and len(paras)>1:
  pivot=len(prose)//2 if attempt==1 else len(prose)//3 if attempt==2 else len(prose)*2//3
  left=right=min((m.start() for m in paras[1:]),key=lambda i:abs(i-pivot))
  gap=SRC.split('if(At!=INDEX_NONE)',1)[1].split('U.Content+=Draft.Left(At)',1)[0]
  terms=[lit(t) for t in re.findall(r'TEXT\("((?:\\.|[^"\\])*)"\)',gap)]
  system=terms[int(ZH)]
  user=terms[2+int(ZH)]%((low+high)//2-count(prose),low-count(prose),high-count(prose))+prose[:left]+'\n<GAP>\n'+prose[right:]
 extras=SRC.split('S.Content+=C->bEnglishEpilogue?',1)[1].split('EpilogueStarted=',1)[0]
 terms=[lit(t) for t in re.findall(r'TEXT\("((?:\\.|[^"\\])*)"\)',extras)]
 system+=terms[-4+int(ZH)]
 if attempt>1 and count(prose)<low:user+=terms[-2+int(ZH)]
 result=api(system,user,2400,False,.45).strip()
 if not result.strip() or '<GAP>' in result or '<EDIT>' in result or '</EDIT>' in result:raise ValueError('bad edit')
 return prose[:left]+result+('\n\n' if left==right else '')+prose[right:]
def source(idx):
 events=[];history=[]
 for e in config:
  if idx!=3 and (e['commission_id']-1)//3!=idx:continue
  cid=e['commission_id'];person=(cid-1)//3;day=(cid-1)%3+1;t=tasks[cid];bad=person==1 and day==3;partial=person==0 and day==2
  row={'event_id':'E'+str(cid),'day':day,'person':people[person],'task_purpose':e['purpose'],'authoritative_result':t['Terminal'] if bad else t['Partial'] if partial else t['Success'],'no_future_commissions':bad,'npc_outcome':t['Terminal'] if bad else 'Remembers the actual help or failure; may continue future commissions.','world_before':0,'world_after':3 if bad else 1 if partial else 0,'region':['fire','wind','water'][person],'world_facts_available':True}
  events.append(row);history.append(row)
 latest={row['region']:{'region':row['region'],'world_after':row['world_after'],'gather_a_available':.4 if row['world_after']==3 else .85 if row['world_after']==1 else 1.,'gather_b_available':.85 if row['world_after']==3 else 1.} for row in events}
 return {'meta_events':events,'executed_history':history,'ending_context':{'last_day':3,'ending_reason':'Three days completed'},'final_snapshot':{'name':people[idx] if idx<3 else 'The forest','current_identity':identities[idx] if idx<3 else 'An inhabited magical forest; the witch lives in her cabin, not everyone else.','allowed_disclosed_past':'','latest_regions':list(latest.values()),'world_state_legend':'0 normal, 1 mild local anomaly, 2 marked local anomaly, 3 severe local damage; each region is only a part of the forest. Basic entrance resources remain.','world_people':[{'name':n,'current_identity':v,'allowed_disclosed_past':''} for n,v in zip(people,identities)],'forest_setting':'Fire and wind mushrooms; water shells. Elemental items are refined from them. Local damaged patches do not mean the entire forest is destroyed. There is no day four gameplay.'}}
def epilogue(idx,prior=None):
 data=source(idx);runs=[]
 try:
  facts=json.dumps(data,ensure_ascii=False)
  others=prior if idx==3 and prior else []
  plan_user=('为森林整体构思一个新事件，人物篇仅用于保持其后来去留一致。' if idx==3 else '为final_snapshot.name指定人物构思一个新事件。')+'\n'+facts+''.join('\n人物后来：\n'+t for t in others)
  for i in range(2):
   raw=api(fn('ForestPlanSystem' if idx==3 else 'PersonPlanSystem')+fn('PlanContract'),plan_user,1800,True,.6)
   try:plan=json.loads(raw)
   except json.JSONDecodeError:plan=None
   runs.append({'kind':'plan','value':plan})
   if not valid_plan(plan,data):
    if i:raise ValueError('invalid_plan')
    plan_user=facts+''.join('\n人物后来：\n'+t for t in others)+'\n上次格式不合格。重新构思，按约定只输出 JSON，四段文字都用字符串，引用给定的事件编号。'
    continue
   verdict=json.loads(api(fn('PlanReviewSystem'),facts+'\n候选构思：\n'+raw+''.join('\n已确定人物后来：\n'+t for t in others),600,True,0))
   runs.append({'kind':'plan_review','value':verdict})
   if all(verdict.get(k) is True for k in ['causal_valid','history_consistent','character_consistent','resolution_supported']):break
   plan_user=facts+'\n旧构思：\n'+raw+'\n修正复核问题，仍只输出构思JSON：\n'+verdict['reason']
  else:raise ValueError('plan_rejected')
  counts=[count(p) for p in (prior or [])] if idx<3 else []
  low=max([600 if ZH else 400]+[(n*100+114)//115 for n in counts])
  high=min([800 if ZH else 500]+[n*115//100 for n in counts])
  aim=(low+high)//2
  system=fn('ForestSystem' if idx==3 else 'PersonaSystem')
  if not ZH:
   system=system.replace('600—800汉字','400–500 English words')+append
   system+=json.JSONDecoder().raw_decode(SRC.split('FString EnglishEpilogueLengthPrompt',1)[1].split('return FString::Printf(TEXT(',1)[1])[0]%(low,high,aim)
   if idx<3:system+=text_for('+(Index<3?FString::Printf(TEXT(')%people[idx]
  else:
   system+=json.JSONDecoder().raw_decode(SRC.split('FString ChineseEpilogueLengthPrompt',1)[1].split('return FString::Printf(TEXT(',1)[1])[0]%(low,high,aim)
  review_data=facts+'\nstory_plan：\n'+raw+''.join('\n人物篇仅作一致性核对：\n'+t for t in others)
  if idx==3:
   used={link['meta_event_id'] for link in plan['causal_links']}
   selected={**data,'meta_events':[e for e in data['meta_events'] if e['event_id'] in used]}
   selected.pop('executed_history',None)
   facts=json.dumps(selected,ensure_ascii=False)
   if not ZH:system+=text_for('if(Whole)S+=TEXT(')
  user='事实资料：\n'+facts+'\nstory_plan：\n'+raw
  if idx==3:user+=text_for('if(C->EpilogueIndex==3)U.Content+=TEXT(')
  prose=api(system,user);runs.append({'kind':'story','text':prose,'words':count(prose)})
  edits=0
  for attempt in range(3):
   while not low<=count(prose)<=high:
    if edits>=3:raise ValueError('length budget')
    prose=edit(prose,low,high,edits+1)
    edits+=1
    runs.append({'kind':'length_edit','text':prose,'words':count(prose)})
   verdict=json.loads(api(review+(text_for('if(C->EpilogueIndex==3){S.Content+=TEXT(') if idx==3 else ''),review_data+'\n候选正文：\n'+prose,600,True,0));runs.append({'kind':'review','value':verdict})
   size=low<=count(prose)<=high and (ZH or not re.search('[\u3400-\u9fff]',prose))
   semantic_good=all(verdict.get(k) is True for k in ['facts_consistent','disclosures_safe','no_added_people','chronology_consistent','woven_not_recapped','causally_grounded'])
   good=size and semantic_good
   audit_good=False
   if semantic_good:
    audit=json.loads(api(fn('EpilogueEvidenceAuditSystem'),json.dumps({'source':data,'candidate':prose,'whole_forest':idx==3},ensure_ascii=False),1800,True,0));runs.append({'kind':'evidence_audit','value':audit})
    audit_good=findings_ok(audit,prose) and all(audit.get(k) is True for k in ['timeline_consistent','past_relationships_consistent','player_agency_safe','no_commission_loophole']+(['forest_focus'] if idx==3 else ['protagonist_focus'])) and isinstance(audit.get('contradictions'),list) and not audit['contradictions']
    good=size and audit_good
    if not audit_good:verdict={'evidence_audit_failed':audit}
   if good:break
   if attempt<2:
    reason=json.dumps(verdict,ensure_ascii=False)
    prose=api(system,'修订后日谈，只输出完整叙事正文，保留因果。'+user+('' if idx==3 else '\n旧稿：\n'+prose)+'\n复核指出：\n'+reason)
    runs.append({'kind':'story_repair','text':prose,'words':count(prose)})
  return {'index':idx,'name':people[idx] if idx<3 else 'The forest','passed':good,'text':prose,'word_count':count(prose),'runs':runs}
 except Exception as e:return {'index':idx,'passed':False,'error_type':type(e).__name__,'runs':runs}
only=os.environ.get('FOREST_STORY_ONLY_INDEX');indices=[] if only=='travel' else [int(only)] if only is not None else list(range(3))
prior_file=os.environ.get('FOREST_STORY_PRIOR');prior_rows=json.loads(Path(prior_file).read_text()).get('epilogues',[]) if prior_file else []
for idx in indices:
 row=epilogue(idx,[r.get('text','') for r in prior_rows+report['epilogues'] if r.get('passed') and r.get('index',3)<idx]);report['epilogues'].append(row);save();print('Epilogue',row['index'],row['passed'],flush=True)
if only is None and all(r.get('passed') for r in report['epilogues']):
 forest=epilogue(3,[r.get('text','') for r in report['epilogues'] if r.get('passed')]);report['epilogues'].append(forest);save()
# Extract the actual printf prompt and English amendment, with frozen test item facts.
body=TRAVEL.split('FString UForestTravelNarrativeSubsystem::BuildPrompt',1)[1].split('bool UForestTravelNarrativeSubsystem::ParseResult',1)[0]
base=''.join(lit(x) for x in re.findall(r'TEXT\("((?:\\.|[^"\\])*)"\)',body.split('*Input.ConsumedItemName',1)[0]))
en=lit(re.search(r'Prompt\+=TEXT\("((?:\\.|[^"\\])*)"\)',body).group(1))
system=TRAVEL.split('ForestTravelNarrative::Message(TEXT("system"),TEXT(',1)[1]
system=json.JSONDecoder().raw_decode(system)[0]
def travel_fixtures():
 if os.getenv('FOREST_TRAVEL_ITEMS'):
  for row in json.loads(Path(os.environ['FOREST_TRAVEL_ITEMS']).read_text())['cases']:
   if row['pip'] not in (2,6,9) or not row['passed']:continue
   item=json.loads(row['attempts'][-1]['raw_content'])
   suffix='' if ZH else '_en'
   yield item['name'+suffix],item['description'+suffix],people[(row['pip']+list(('fire','wind','water')).index(row['element']))%3],dict(fire='火',wind='风',water='水')[row['element']],row['pip']
 elif ZH:
  yield '炉火纽扣','磨旧的铜扣边缘藏着一点火光。','Natta','火',4
  yield '空心风铃','空荡荡的铃口，风穿过才响。','Fawnia','风',5
  yield '雨窗纽扣','玻璃扣里有扇下雨的小窗。','Morganna','水',6
 else:
  yield 'Hearthfire Button','A brass button shelters a tiny flame within its worn rim.','Natta','火',4
  yield 'Clapperless Copper Bell','A hollow copper bell rings when the breeze crosses its empty mouth.','Fawnia','风',5
  yield 'Rain-window Button','A glass button holds a small window with rain falling beyond it.','Morganna','水',6
def travel(case):
 name,description,npc,element,pip=case
 row=dict(item=name,npc=npc,element=element,pip=pip,passed=False)
 try:
  prompt=base%(name,description,npc,element,pip)
  if not ZH:prompt=prompt.replace('50至120个汉字','45–85 English words')+en
  text=json.loads(api(system,prompt,320,True,.85))['narrative']
  row.update(text=text,word_count=count(text))
  verdict=json.loads(api('Review this forest travel narrative. Return JSON booleans identity_preserved, item_is_guide, destination_correct, no_new_gameplay, coherent. The guide must be the supplied item, an existing part or an explicitly transformed form, never an unrelated guide. The background may react.',json.dumps({'item':name,'description':description,'npc':npc,'story':text},ensure_ascii=False),400,True,0))
  length=(50<=count(text)<=120 and len(text)<=180) if ZH else (45<=count(text)<=85 and len(text)<=850 and not re.search('[一-鿿]',text))
  row.update(review=verdict,passed=name in text and npc in text and length and all(verdict.get(k) is True for k in ['identity_preserved','item_is_guide','destination_correct','no_new_gameplay','coherent']))
 except Exception as e:row['error_type']=type(e).__name__
 return row
if only in (None,'travel'):
 with ThreadPoolExecutor(max_workers=2) as pool:
  for row in pool.map(travel,travel_fixtures()):
   report['travel'].append(row);save()
 if not report['travel']:raise ValueError('No travel samples')
report['complete']=True;report['passed']=all(x['passed'] for x in report['epilogues']+report['travel']);save();print('Story test complete:',report['passed'],flush=True)

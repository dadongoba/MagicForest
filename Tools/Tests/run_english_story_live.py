"""Live English story regression: production prompt literals, synthetic saved-result fixtures.
No UE callbacks, saves, UI or map execution is claimed. Keys are environment-only.
"""
import json,re,os,ssl,urllib.request,time,hashlib
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
ROOT=Path(__file__).resolve().parents[2]
SRC=(ROOT/'Source/demo3_UE58/ForestEpilogue.cpp').read_text()
TRAVEL=(ROOT/'Source/demo3_UE58/ForestTravelNarrativeSubsystem.cpp').read_text()
KEY=os.environ['FOREST_DIALOGUE_API_KEY']
OUT=Path(os.environ.get('FOREST_STORY_REPORT',str(ROOT/'Saved/English_Story_Live_2026-12-10.json')))
def lit(s):return json.loads('"'+s+'"')
def fn(name):return lit(re.search(r'FString '+name+r'\(\)\{return TEXT\("((?:\\.|[^"\\])*)"\);\}',SRC).group(1))
append=lit(re.search(r'FString System\(bool Whole\).*?S\+=TEXT\("((?:\\.|[^"\\])*)"\)',SRC).group(1))
review=lit(re.search(r'S.Content=TEXT\("(你是后日谈连续性与文学质量复核者(?:\\.|[^"\\])*)"\);',SRC).group(1))
report={'complete':False,'limitations':['Synthetic result fixtures and HTTP host using production prompt literals; not UE state/callback/save/UI execution.','Semantic reviewer is the same provider; human reading remains necessary.'],'source_sha256':{'epilogue':hashlib.sha256(SRC.encode()).hexdigest(),'travel':hashlib.sha256(TRAVEL.encode()).hexdigest()},'epilogues':[],'travel':[]}
def save():OUT.write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n')
def api(system,user,tokens=2400,json_mode=False,temp=.7):
 payload={'model':'deepseek-chat','messages':[{'role':'system','content':system},{'role':'user','content':user}],'max_tokens':tokens,'temperature':temp}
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
  plan=json.loads(api(fn('ForestPlanSystem' if idx==3 else 'PersonPlanSystem'),(('为final_snapshot.name指定人物构思新事件。' if idx<3 else '为森林整体构思共同生活和环境的后日谈，不写人物篇。')+json.dumps(data,ensure_ascii=False)),1800,True,.6));runs.append({'kind':'plan','value':plan})
  verdict=json.loads(api(fn('PlanReviewSystem'),json.dumps({'source':data,'candidate_plan':plan},ensure_ascii=False),600,True,0));runs.append({'kind':'plan_review','value':verdict})
  plan_ok=all(verdict.get(k) is True for k in ['causal_valid','history_consistent','character_consistent','resolution_supported'])
  if not plan_ok:
   plan=json.loads(api(fn('ForestPlanSystem' if idx==3 else 'PersonPlanSystem'),json.dumps({'source':data,'old_plan':plan,'repair':verdict},ensure_ascii=False),1800,True,.6));runs.append({'kind':'plan_repair','value':plan})
  counts=[words(p) for p in (prior or [])];low=max([400]+[__import__('math').ceil(n/1.15) for n in counts]) if idx<3 else 400;high=min([500]+[__import__('math').floor(n*1.15) for n in counts]) if idx<3 else 500
  system=fn('ForestSystem' if idx==3 else 'PersonaSystem').replace('600—800汉字','400–500 English words')+append+f'\nAllowed English word interval for this chapter: {low}–{high}. Aim for {min(470,high)}. Character chapters must stay within fifteen percent of one another.'
  if idx<3:system+=f'\nThe sole protagonist is {people[idx]}. Resolve her career, life and choices, not the witch’s. Other main characters are canon references, not a required cast. Choose new residents or established characters according to the story; previously unrecorded acquaintance or cooperation is allowed when coherent with established identities and events.'
  user=json.dumps({'source':data,'story_plan':plan,'character_endings_consistency_only':prior or []},ensure_ascii=False)
  prose=api(system,user);runs.append({'kind':'story','text':prose,'words':words(prose)})
  for attempt in range(3):
   verdict=json.loads(api(review,json.dumps({'source':data,'story_plan':plan,'candidate':prose,'character_endings_consistency_only':prior or []},ensure_ascii=False),700,True,0));runs.append({'kind':'review','value':verdict})
   size=low<=words(prose)<=high and not re.search('[\u3400-\u9fff]',prose)
   semantic_good=all(verdict.get(k) is True for k in ['facts_consistent','disclosures_safe','no_added_people','chronology_consistent','woven_not_recapped','causally_grounded'])
   good=size and semantic_good
   audit_good=False
   if semantic_good:
    audit=json.loads(api(fn('EpilogueEvidenceAuditSystem'),json.dumps({'source':data,'candidate':prose,'whole_forest':idx==3},ensure_ascii=False),1800,True,0));runs.append({'kind':'evidence_audit','value':audit})
    audit_good=all(audit.get(k) is True for k in ['timeline_consistent','past_relationships_consistent','player_agency_safe','no_commission_loophole']+(['forest_focus'] if idx==3 else ['protagonist_focus'])) and isinstance(audit.get('contradictions'),list) and not audit['contradictions']
    good=size and audit_good
    if not audit_good:verdict={'evidence_audit_failed':audit}
   if good:break
   if attempt<2:
    if audit_good and words(prose)<low:
     added=api('Continue the approved story with one final English paragraph only. Preserve facts and choices. Do not repeat or rewrite the story, contradict established past, assign work or a career to the player, or add a moral summary.',f'Add between {low-words(prose)} and {high-words(prose)} words, aiming for {min(470,high)-words(prose)}. Source: '+user+'\nExisting story: '+prose,1200)
     prose+='\n\n'+added;runs.append({'kind':'length_append','text':added,'total_words':words(prose)});continue
    prose=api(system,user+f'\nThe current story has {words(prose)} words. Aim for {min(470,high)} words, strictly {low}–{high}; add or remove about {abs(min(470,high)-words(prose))} words, developing the central event rather than adding unrelated detail. Revise the previous story, preserving facts. Problems: '+json.dumps(verdict,ensure_ascii=False)+'\nPrevious story: '+prose);runs.append({'kind':'story_repair','text':prose,'words':words(prose)})
  return {'index':idx,'name':people[idx] if idx<3 else 'The forest','passed':good,'text':prose,'word_count':words(prose),'runs':runs}
 except Exception as e:return {'index':idx,'passed':False,'error_type':type(e).__name__,'runs':runs}
only=os.environ.get('FOREST_STORY_ONLY_INDEX');indices=[int(only)] if only is not None else list(range(3))
prior_file=os.environ.get('FOREST_STORY_PRIOR');prior_rows=json.loads(Path(prior_file).read_text()).get('epilogues',[]) if prior_file else []
for idx in indices:
 row=epilogue(idx,[r.get('text','') for r in prior_rows+report['epilogues'] if r.get('passed') and r.get('index',3)<idx]);report['epilogues'].append(row);save();print('Epilogue',row['index'],row['passed'],flush=True)
if only is None:
 forest=epilogue(3,[r.get('text','') for r in report['epilogues'] if r.get('passed')]);report['epilogues'].append(forest);save()
# Extract the actual printf prompt and English amendment, with frozen test item facts.
body=TRAVEL.split('FString UForestTravelNarrativeSubsystem::BuildPrompt',1)[1].split('bool UForestTravelNarrativeSubsystem::ParseResult',1)[0]
base=''.join(lit(x) for x in re.findall(r'TEXT\("((?:\\.|[^"\\])*)"\)',body.split('*Input.ConsumedItemName',1)[0]))
en=lit(re.search(r'Prompt\+=TEXT\("((?:\\.|[^"\\])*)"\)',body).group(1))
for name,description,npc in ([] if only is not None else [('Hearthfire Button','A brass button shelters a tiny flame within its worn rim.','Natta'),('Clapperless Copper Bell','A hollow copper bell rings when the breeze crosses its empty mouth.','Fawnia'),('Rain-window Button','A glass button holds a small window with rain falling beyond it.','Morganna')]):
 try:
  prompt=(base%(name,description,npc,'fire',5)).replace('50至120个汉字','45–85 English words')+en
  text=json.loads(api('Write the supplied forest travel story, preserving item identity and JSON.',prompt,500,True,.85))['narrative']
  verdict=json.loads(api('Review this English travel narrative. Return JSON booleans identity_preserved, item_is_guide, destination_correct, no_new_gameplay, coherent. The guide must be the supplied item, an existing part or an explicitly transformed form, never an unrelated being. No target NPC dialogue, task or reward invented.',json.dumps({'name':name,'description':description,'npc':npc,'story':text}),400,True,0))
  passed=name in text and npc in text and 45<=words(text)<=85 and all(verdict.get(k) is True for k in ['identity_preserved','item_is_guide','destination_correct','no_new_gameplay','coherent'])
  report['travel'].append({'item':name,'npc':npc,'text':text,'word_count':words(text),'review':verdict,'passed':passed})
 except Exception as e:report['travel'].append({'item':name,'passed':False,'error_type':type(e).__name__})
 save()
report['complete']=True;report['passed']=all(x['passed'] for x in report['epilogues']+report['travel']);save();print('Story test complete:',report['passed'],flush=True)

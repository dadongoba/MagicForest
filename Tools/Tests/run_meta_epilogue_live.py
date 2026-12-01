# coding: utf-8
import json,re,os,urllib.request,concurrent.futures
from pathlib import Path
key=os.environ.get('FOREST_DIALOGUE_API_KEY')
if not key:raise SystemExit('Set FOREST_DIALOGUE_API_KEY before running.')
def api(messages):
 req=urllib.request.Request('https://api.deepseek.com/v1/chat/completions',json.dumps(dict(model='deepseek-chat',messages=messages,temperature=.65,max_tokens=2400),ensure_ascii=False).encode(),{'Content-Type':'application/json','Authorization':'Bearer '+key})
 with urllib.request.urlopen(req,timeout=35) as response:body=json.load(response)
 if body['choices'][0]['finish_reason']=='length':raise RuntimeError('truncated')
 return body['choices'][0]['message']['content']
def count(text):return len(re.findall(r'[\u4e00-\u9fff]',text))

root=Path(__file__).resolve().parents[2];profiles=(root/'Plugins/DialogueMemoryTable/Source/DialogueMemoryTable/Private/AlchemyPersonaProfiles.inl').read_text();src=(root/'Source/demo3_UE58/ForestEpilogue.cpp').read_text()
def literal(t):return json.loads('"'+t+'"')
def prompt(name):return literal(re.search(r'FString '+name+r'\(\)\{return TEXT\("(.*?)"\);\}',src,re.S)[1])
plan_system=prompt('PlanSystem');plan_review_system=prompt('PlanReviewSystem');story_system=prompt('PersonaSystem')
review_system=literal(re.search(r'S.Content=TEXT\("(你是后日谈连续性与文学质量复核者.*?)"\);',src,re.S)[1])
profile=profiles.split('UAlchemyGameplaySubsystem::MakeOperatorProfile()')[1].split('return Profile;')[0]
past=re.search(r'Profile.SecretPast=TEXT\("(.*?)"\);',profile)[1].replace('促使他离开','促使她离开').replace('他想要的','她想要的')
def source(failed):
 events=[dict(event_id='E1',day=1,person='Fawnia',task_purpose='帮助小舟赶路并保护信袋',authoritative_result='小舟顺利抵达，信袋完好。',no_future_commissions=False),dict(event_id='E2',day=2,person='Fawnia',task_purpose='封装运输药粉，防止散失或受潮',authoritative_result='药剂未能用于封装，运输准备受阻。' if failed else '药剂成功用于封装，药粉保持干燥完整，运输顺利。',no_future_commissions=failed)]
 if not failed:events.append(dict(event_id='E3',day=3,person='Fawnia',task_purpose='准备可放心私下谈话的歇脚处',authoritative_result='歇脚处可以使用，谈话不必担心被旁人听见。',no_future_commissions=False))
 return dict(world_people=[dict(name='Natta',current_identity='女性铁匠',allowed_disclosed_past='曾参与安置办清理运动，亲手拆除住处装置和旧物，真心赞同，有人反对，有人后来被带走，不知道其去向。'),dict(name='Fawnia',current_identity='女性传信跑腿人，曾在总局接线监听',allowed_disclosed_past=past),dict(name='Morganna',current_identity='女性小说家兼代笔人',allowed_disclosed_past='曾出版三本书，作品因作者身份不当被禁，被告知以后不用写了，当晚逃走，没有带走样书。')],ending_context=dict(last_day=3,ending_reason='三日完整收官；其余同伴完成当日委托'),meta_events=events,executed_history=[],final_snapshot=dict(name='Fawnia',personality='女性，热情活泼话多，健忘小事但记路好。',current_identity='森林接线员兼传信跑腿人',allowed_disclosed_past=past,latest_people=[events[-1]]),source_contract='人工构造结算夹具；假设所列过去均已披露。不补未发生的第三次失败委托。')
def valid(p,raw):
 ids={e['event_id'] for e in raw['meta_events']}
 return all(isinstance(p.get(k),str) and p[k].strip() for k in ['new_event','career_life_resolution','past_present_choice','departure_decision']) and bool(p.get('causal_links')) and all(l.get('meta_event_id') in ids and l.get('role') in ['condition','obstacle','choice'] and l.get('consequence_used') for l in p['causal_links'])
def test(failed):
 raw=source(failed);record=dict(case='failed_sealing' if failed else 'successful_three_tasks',source=raw,runs=[])
 try:
  for plan_attempt in range(2):
   plan_messages=[dict(role='system',content=plan_system),dict(role='user',content='为final_snapshot.name构思。资料：'+json.dumps(raw,ensure_ascii=False))]
   if plan_attempt:plan_messages.append(dict(role='user',content='旧构思：'+plan_text+'\n请修正以下问题，仍输出构思JSON：'+pv.get('reason','')))
   plan_text=api(plan_messages);record['plan']=json.loads(plan_text);record['plan_valid']=valid(record['plan'],raw)
   if not record['plan_valid']:return record
   pv=json.loads(api([dict(role='system',content=plan_review_system),dict(role='user',content=json.dumps(raw,ensure_ascii=False)+'\n候选构思：'+plan_text)]))
   record.setdefault('plan_reviews',[]).append(dict(plan=record['plan'],review=pv))
   plan_passed=all(pv.get(k) is True for k in ['causal_valid','history_consistent','character_consistent','resolution_supported'])
   if plan_passed:break
  record['plan_review_passed']=plan_passed
  if not plan_passed:return record
  material=json.dumps(raw,ensure_ascii=False)+'\nstory_plan：\n'+plan_text
  text=api([dict(role='system',content=story_system),dict(role='user',content=material)])
  for attempt in range(2):
   verdict=api([dict(role='system',content=review_system),dict(role='user',content=material+'\n候选正文：\n'+text)])
   v=json.loads(verdict);c=count(text);passed=all(v.get(k) is True for k in ['facts_consistent','disclosures_safe','no_added_people','chronology_consistent','woven_not_recapped','causally_grounded']) and 600<=c<=800
   record['runs'].append(dict(text=text,han_count=c,review=v,passed=passed))
   if passed:break
   if attempt==0:text=api([dict(role='system',content=story_system),dict(role='user',content=material+'\n旧稿：\n'+text+'\n修订问题：'+str(v.get('reason',''))+f' 当前{c}汉字，须600—800汉字。只输出完整故事，保留真实因果，不解释修订。')])
  record['passed']=passed
 except Exception as e:record['error']=type(e).__name__
 return record
with concurrent.futures.ThreadPoolExecutor(max_workers=2) as ex:out=list(ex.map(test,[True,False]))
p=root/'Docs/Tests/Meta_Event_Epilogue_Cast_2026-12-02.json';p.write_text(json.dumps(dict(source='Production prompts via Python HTTP, synthetic counterfactual fixtures, not UE playthrough; no keys persisted',results=out),ensure_ascii=False,indent=2))
for r in out:print(json.dumps(r,ensure_ascii=False),flush=True)

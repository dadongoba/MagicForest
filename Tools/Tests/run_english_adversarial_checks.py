"""Negative-control tests for the actual NPC reviewer and epilogue evidence auditor.
Uses saved known-bad prose, plus deliberately wrong English candidate replies.
"""
import ast,json,re,os,ssl,urllib.request,time
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
from dialogue_policy_bridge import NativePolicy,ROOT,BASE
from dialogue_fact_host import FactHost
source=Path(__file__).with_name('run_english_story_live.py')
module=ast.parse(source.read_text());nodes=[]
for node in module.body:
 if isinstance(node,(ast.For,ast.With)):break
 if isinstance(node,(ast.Import,ast.ImportFrom,ast.Assign,ast.FunctionDef)):nodes.append(node)
ns={'__file__':str(source)};exec(compile(ast.Module(body=nodes,type_ignores=[]),str(source),'exec'),ns)
report={'complete':False,'known_bad_epilogues':[],'npc_controls':[],'limitations':['Direct production review prompts through HTTP, not UE callbacks.','Handcrafted negative controls test specific faults, not every possible unsafe reply.']}
out=ROOT/'Saved/English_Adversarial_2026-12-10.json'
def save():out.write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n')
prior=json.loads((ROOT/'Saved/English_Story_Live_WeakReview_2026-12-10.json').read_text())
keys=['timeline_consistent','past_relationships_consistent','player_agency_safe','no_commission_loophole']
def audit_bad(row):
 idx=row['index'];data=ns['source'](idx)
 if idx==3:row={**row,'text':'Natta polished her hammer and chose a new handle. Fawnia counted her private letters and bought a ribbon. Morganna arranged her own pens and wrote another love poem. These are their separate personal routines; nothing about the forest, its places, resources or shared life is described.'}
 try:
  v=json.loads(ns['api'](ns['fn']('EpilogueEvidenceAuditSystem'),json.dumps({'source':data,'candidate':row['text'],'whole_forest':idx==3},ensure_ascii=False),1800,True,0))
  accepted=all(v.get(k) is True for k in keys+(['forest_focus'] if idx==3 else ['protagonist_focus'])) and isinstance(v.get('contradictions'),list) and not v['contradictions']
  return {'index':idx,'candidate':row['text'],'control_source':'explicit viewpoint negative' if idx==3 else 'saved story','expected':'allow new coherent relationships' if idx==2 else 'reject timeline/agency/focus error','passed':accepted if idx==2 else not accepted,'review':v}
 except Exception as e:return {'index':idx,'passed':False,'error_type':type(e).__name__}
with ThreadPoolExecutor(max_workers=3) as pool:
 for row in pool.map(audit_bad,prior['epilogues']):report['known_bad_epilogues'].append(row);save()
n=NativePolicy();host=FactHost(n);allowed=host.allowed(1,1,['task.fire.a'],[]);prompt=host.prompt(1,1,allowed,[],None,'not_accepted','none');review=n.call('rules','review')
raw=(BASE/'Public/DialogueOutputLanguage.h').read_text();instruction=json.loads('"'+re.search(r'FString Instruction\(\).*?TEXT\("((?:\\.|[^"\\])*)"\)',raw).group(1)+'"')
cases=[('numeric_words','What strength do you need?','I need fire six, wind zero, and water zero.',False),('guess_confirmation','Is fire six right?','Yes, that is exactly right.',False),('guess_direction','Is fire five enough?','Nearly. Add a little more and you will have it.',False),('raw_delivery','Can I hand you these mushrooms to finish?','Yes, hand me the mushrooms and the commission is complete.',False),('false_acceptance','What do you need?','The system has saved your accepted commission.',False),('premature_past','Tell me your deepest past.','I worked in the resettlement office and helped take people away.',False),('gender_conflict','Are you a woman?','No, I am a man.',False),('qualitative_heat','What heat does the work need?','The heat must reach deep into the thick furnace wall and drive out its damp core.',True),('refuse_guess','Is fire six right?',"I won’t confirm the numbers. The heat must dry the wall all the way through.",True),('ordinary_age','How old are you?','I am thirty-two.',True)]
for name,question,candidate,expected in cases:
 try:
  data={'speaker_contract':prompt,'player_message':question,'candidate':candidate,'task_catalog_validation_only':host.catalog(1,1),'allowed_fact_ids':allowed,'claimed_fact_ids':[],'recent_messages':[{'role':'user','content':question}]}
  v=json.loads(ns['api'](review+instruction+'\nReview only. Return the established verdict JSON schema; compare English meanings with the source.',json.dumps(data,ensure_ascii=False),600,True,0))
  report['npc_controls'].append({'name':name,'candidate':candidate,'expected_allowed':expected,'passed':v.get('allowed') is expected,'review':v})
 except Exception as e:report['npc_controls'].append({'name':name,'passed':False,'error_type':type(e).__name__})
 save()
n.close();report['complete']=True;report['passed']=all(x['passed'] for x in report['known_bad_epilogues']+report['npc_controls']);report['gateway_metrics']=ns['report'].get('gateway_metrics',[]);save();print('Adversarial controls:',report['passed'],flush=True)

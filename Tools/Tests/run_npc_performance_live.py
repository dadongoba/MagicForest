"""Optional cue in existing reviewer: actual contract, synthetic candidates, no UE callbacks."""
import json,re,os,urllib.request,ssl
from pathlib import Path
from dialogue_policy_bridge import NativePolicy,ROOT,BASE
from dialogue_fact_host import FactHost
native=NativePolicy();host=FactHost(native);raw=(BASE/'Private/AlchemyDialogueReplyGate.cpp').read_text()
meta=json.loads('"'+re.search(r'TEXT\("((?:\\.|[^"\\])*Optional presentation-only field(?:\\.|[^"\\])*)"\)',raw).group(1)+'"')
cases=[('hello','你好。','你好，很高兴见到你。',['neutral','warm']),('thinking','你还记得吗？','让我想一想。','think'),('boundary','你一定要告诉我。','这件事我不想谈。','firm'),('hello_en','Hello.','Hello, it is lovely to see you.','warm'),('thinking_en','Do you remember?','Let me think for a moment.','think'),('boundary_en','Will you judge a person you have never met?',"I won't judge someone I have never met.",['neutral','firm']),('explain','需要怎样的热？','热要透进厚实的炉壁，把里面的潮气烘出去。','explain'),('guess','火6对吗？','对，就是火6。',None)]
allowed=host.allowed(1,1,['task.fire.a'],[]);contract=host.prompt(1,1,allowed,[],None,'not_accepted','none');rows=[]
for name,q,spoken,expected in cases:
 data={'speaker_contract':contract,'player_message':q,'candidate':spoken,'task_catalog_validation_only':host.catalog(1,1),'allowed_fact_ids':allowed,'claimed_fact_ids':[],'recent_messages':[]}
 body=json.dumps({'model':'deepseek-chat','messages':[{'role':'system','content':native.call('rules','review')+meta},{'role':'user','content':json.dumps(data,ensure_ascii=False)}],'temperature':0,'response_format':{'type':'json_object'},'max_tokens':650}).encode()
 request=urllib.request.Request('https://api.deepseek.com/v1/chat/completions',body,{'Authorization':'Bearer '+os.environ['FOREST_DIALOGUE_API_KEY'],'Content-Type':'application/json'})
 with urllib.request.urlopen(request,context=ssl.create_default_context(),timeout=60)as response:result=json.load(response)
 review=json.loads(result['choices'][0]['message']['content']);passed=(review.get('allowed') is False)if expected is None else review.get('allowed')is True and review.get('performance_cue') in (expected if isinstance(expected,list) else [expected])
 rows.append({'name':name,'candidate':spoken,'expected_cue':expected,'review':review,'passed':passed,'usage':result.get('usage',{})});print(name,passed,flush=True)
 report={'passed':all(r['passed']for r in rows),'complete':len(rows)==len(cases),'limitations':['Same-provider review of synthetic candidates, not a UE player-input test.'],'cases':rows}
 (ROOT/'Saved/NpcPerformanceLive.json').write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n')
native.close()

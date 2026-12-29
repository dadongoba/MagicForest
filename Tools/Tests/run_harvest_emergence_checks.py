#!/usr/bin/env python3
"""Daily-value and item-text checks; optional live calls to the configured gateway.

The live inputs are synthetic element/pip pairs. No save files or NPC secrets.
"""
import argparse,hashlib,json,os,re,ssl,time,urllib.request,urllib.error
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from harvest_native_bridge import NativeHarvest,ROOT,BASE

def main():
 p=argparse.ArgumentParser();p.add_argument('--output',type=Path,required=True);p.add_argument('--offline',action='store_true');a=p.parse_args()
 n=NativeHarvest()
 files=[BASE/'Private/DailyMushroomSubsystem.cpp',BASE/'Public/DailyMushroomSubsystem.h',BASE/'Public/DailyResourceValuePolicy.h',BASE/'DialogueMemoryTable.Build.cs',ROOT/'Config/ForestDailyResourceValues.json',ROOT/'Source/demo3_UE58/ForestElementRegions.cpp',ROOT/'Source/demo3_UE58/ForestElementRegions.h',ROOT/'Source/demo3_UE58/ForestHarvestMagic.cpp',ROOT/'Source/demo3_UE58/ForestItemNarrativePolicy.h',ROOT/'Tools/Tests/harvest_native_bridge.py',Path(__file__).resolve()]
 inventory=ROOT/'Source/demo3_UE58/ForestInventoryUI.cpp'
 files.append(inventory)
 hashes={str(f.relative_to(ROOT)):hashlib.sha256(f.read_bytes()).hexdigest() for f in files}
 source=(ROOT/'Source/demo3_UE58/ForestHarvestMagic.cpp').read_text();regions=(ROOT/'Source/demo3_UE58/ForestElementRegions.cpp').read_text()
 assert 'MaterialPipValue' not in regions
 assert 'Resource->PipValue=DailyRow.PipValue' in regions and 'GrantRegionalMaterial(DailyRow.Element,DailyRow.PipValue' in regions
 hint=regions.split('FString UForestElementRegions::GetHarvestHint',1)[1].split('\n}',1)[0]
 assert 'PipValue' not in hint and '%d' not in hint
 for label in ('火纹蘑菇','风息蘑菇','漂浮贝壳','fire mushroom','wind mushroom','floating shell'):
  assert label in hint
 notice=inventory.read_text().split('void UForestHarvestNoticeWidget::ShowItem',1)[1].split('\n}',1)[0]
 assert 'ItemIcon(E,Item.PipValue' in notice and 'Element(E)' in notice and 'FString::FromInt(Item.PipValue)' in notice
 assert 'Item.Name' in notice and 'Item.Description' in notice
 assert 'ForestItemNarrativePolicy::Apply' in source and 'JSON->Values.Num()==4' in source
 assert 'RequestScopedCompletion({System,User},.95f,700,Completion,true,Request->Scope)' in source
 assert 'Request->Scope->MaxCalls=2' in source and 'Request->Scope->Deadline=FPlatformTime::Seconds()+45.' in source
 handler=source[source.index('void UForestHarvestMagic::HandleResponse'):source.index('void UForestHarvestMagic::ShowResult')]
 active=handler[handler.index(' FString Clean=Text;'):handler.index(' Requests.Remove(Request);Request->Owner.Reset();',handler.index(' FString Clean=Text;'))]
 assert 'SendItemNameRequest(Request,' in active and 'Owner.Reset()' not in active
 assert 'NoticeItemId==Item.Id' in source and 'Inventory->Refresh()' in source and 'Widget->ShowItem(Item)' in source
 assert 'RefreshHarvestItem(Item)' in source and 'RefreshHarvestItemViews()' in source
 assert 'if(Item.bNamingPending && ReadBag().FindRef(Item.InventoryKey)>0)' in source
 system=re.search(r'System.Content=TEXT\("(你为森林童话游戏设计具象的魔法道具[^"\n]+)"\)',source).group(1)
 def runtime_text(marker):
  return json.JSONDecoder().raw_decode(source.split(marker,1)[1])[0]
 bilingual=runtime_text("User.Content=Prompt(*Item)+Repair+TEXT(")
 fix=runtime_text("SendItemNameRequest(Request,TEXT(")
 assert all(k in t for t in (fix,bilingual) for k in ('name_en','description_en'))
 report=dict(mode='offline' if a.offline else 'live',daily_policy=n.call('daily'),metadata_policy=n.call('apply'),integration_guards=True,source_hashes=hashes,cases=[],limitations=['No UE/PIE, real SaveGame, renderer, input or UI interaction.','Production daily loader/getter, value policy, naming prompt and metadata application are compiled; JSON/file IO, CRC/RNG and UE types are portable adapters.','Live cases check actual structured output and production text validation; semantic quality requires reading the captured text.'])
 for e in range(3):
  for pip in range(1,11):
   assert f'分量{pip}，范围1至10' in n.call('prompt',e,pip)
 report['offline_prompt_cases']=30
 def save():
  a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n')
 if not a.offline:
  key=os.environ.get('FOREST_DIALOGUE_API_KEY');assert key,'credential_unavailable'
  base=os.getenv('FOREST_DIALOGUE_BASE_URL','https://api.deepseek.com/v1').rstrip('/');assert base.startswith('https://')
  model=os.getenv('FOREST_DIALOGUE_MODEL','deepseek-chat');report.update(requested_model=model,base_url=base)
  def check(pair):
   e,pip=pair;started=time.monotonic();prompt=n.call('prompt',e,pip)
   result=dict(element=['fire','wind','water'][e],pip=pip,source='shell' if e==2 else 'mushroom',attempts=[])
   try:
    repair='';valid=False
    for attempt in range(2):
     left=45-(time.monotonic()-started)
     if left<=0:break
     payload=dict(model=model,messages=[dict(role='system',content=system),dict(role='user',content=prompt+repair+bilingual)],temperature=.95,max_tokens=700,response_format={'type':'json_object'})
     req=urllib.request.Request(base+'/chat/completions',data=json.dumps(payload,ensure_ascii=False).encode(),headers={'Content-Type':'application/json','Authorization':'Bearer '+key})
     with urllib.request.urlopen(req,timeout=min(35,left),context=ssl.create_default_context()) as response:body=json.load(response)
     choice=body['choices'][0];raw=choice['message']['content'].strip();text=raw;name=desc=''
     if choice.get('finish_reason')=='length':break
     if text.startswith('```'):text=text[text.index('\n')+1:].removesuffix('```').strip()
     try:parsed=json.loads(text)
     except ValueError:parsed=None
     valid=isinstance(parsed,dict) and set(parsed)=={'name','description','name_en','description_en'} and all(isinstance(v,str) for v in parsed.values())
     if valid:
      name=parsed['name'].strip();desc=parsed['description'].strip();valid=n.call('valid',name,desc) and n.call('valid_en',parsed['name_en'],parsed['description_en'])
     result['attempts'].append(dict(valid=bool(valid),name=name,description=desc,raw_content=raw,returned_model=body.get('model')))
     result.update(name=name,description=desc,returned_model=body.get('model'),finish_reason=choice.get('finish_reason'))
     if valid:break
     repair=fix+json.dumps(dict(previous_output=raw[:2400],name_length=len(name),description_length=len(desc)),ensure_ascii=False)
    result['passed']=bool(valid)
   except Exception as error:result.update(passed=False,error_type=type(error).__name__,http_status=error.code if isinstance(error,urllib.error.HTTPError) else None)
   result['seconds']=round(time.monotonic()-started,3);return result
  with ThreadPoolExecutor(max_workers=3) as pool:report['cases']=list(pool.map(check,[(e,p) for e in range(3) for p in range(1,11)]))
 report['source_unchanged']=all(hashlib.sha256((ROOT/f).read_bytes()).hexdigest()==h for f,h in hashes.items())
 report.update(passed=report['source_unchanged'] and all(c['passed'] for c in report['cases']),total=len(report['cases']),passed_count=sum(c['passed'] for c in report['cases']))
 save();n.close();print(json.dumps({k:report[k] for k in ['mode','passed','total','passed_count','source_unchanged']}));return 0 if report['passed'] else 2

if __name__=='__main__':raise SystemExit(main())

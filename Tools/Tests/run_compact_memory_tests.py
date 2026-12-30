#!/usr/bin/env python3
"""Deterministic source-backed compact memory regressions. No network or UE launch."""
import json,argparse,hashlib
from compact_memory_bridge import NativeCompact,ROOT,BASE

def run(n):
 checks=[]
 def check(name,v):assert v,name;checks.append(name)
 def apply(store=None,owner='natta',turn=1,day=1,commission=1,player='请叫我青苔。',spoken='好，我记住这个称呼了。',change=None,review=None,catalog=None):
  return n.call('apply',dict(store=store or {},owner=owner,turn=turn,day=day,commission=commission,revision='test-rev',player=player,spoken=spoken,analysis={'change':change} if change else {},review=review if review is not None else {'player_change_allowed':True},catalog=catalog or {}))
 def fact(text='青苔',kind='preferred_name',op='add',id='',quote='请叫我青苔'):
  return dict(op=op,id=id,kind=kind,text=text,quote=quote,explicit=True,scope='personal')
 a=apply(change=fact());s=a['store'];check('extract_player_preference',len(s['facts'])==1 and s['facts'][0]['text']=='青苔')
 check('replay_idempotent',apply(s,change=fact())['store']==s)
 b=apply(s,owner='fawnia',change=fact('小雨',quote='请叫我小雨'),player='请叫我小雨。')['store'];check('same_local_id_different_npc',len(b['facts'])==2 and {x['text'] for x in b['facts']}=={'青苔','小雨'})
 c=apply(b,turn=2,change=fact('小石头',quote='以后叫我小石头'),player='以后叫我小石头。')['store'];check('fixed_slot_correction',len(c['facts'])==2 and next(x for x in c['facts'] if x['owner']=='natta')['text']=='小石头')
 for name,change,review in [('unreviewed',fact(),{}),('rejected',fact(),{'player_change_allowed':False}),('not_boolean',fact(),{'player_change_allowed':1}),('wrong_quote',fact(quote='不存在的原话'),None),('wrong_kind',fact(kind='npc_disclosure'),None),('numeric_guess',fact('火6',quote='请叫我青苔'),None),('oversized',fact('甲'*61),None),('foreign_update',fact(op='update',id='foreign'),None)]:
  x=apply(change=change,review=review);check(name,not x['store']['facts'])
 loop=dict(op='add',id='',kind='dialogue_promise',text='下次继续聊炉子的往事',quote='下次我们再谈这件事',explicit=True,scope='personal')
 x=apply(spoken='下次我们再谈这件事。',review={'change':loop,'note':'约好下次继续谈。','note_quote':'下次我们再谈这件事'})['store'];check('last_npc_line_without_next_turn',len(x['loops'])==1 and x['loops'][0]['source']=='assistant' and x['states'][0]['note']=='约好下次继续谈。')
 old=x['loops'][0];catalog={'loops':[dict(id=old['id'],kind='dialogue_promise',status='open',commission=0)]}
 done=dict(loop,op='resolve',id=old['id'],text='这件事已经说清楚',quote='这件事已经说清楚')
 y=apply(x,turn=2,spoken='这件事已经说清楚。',review={'change':done},catalog=catalog)['store'];check('resolve_existing_only',y['loops'][0]['status']=='resolved')
 z=apply(spoken='这件事已经说清楚。',review={'change':done})['store'];check('cannot_fabricate_closed_row',not z['loops'])
 state={}
 for i in range(1,41):
  text='偏好'+str(i);player='我喜欢'+text;ch=fact(text,'preference',quote=player)
  state=apply(state,turn=i,player=player,change=ch)['store']
 check('facts_bounded_and_roundtrip',len(state['facts'])==12 and len(state['states'])==1)
 state={}
 for i in range(1,7):
  item=dict(loop,text='继续聊话题'+str(i),quote='下次继续谈话题'+str(i));state=apply(state,turn=i,spoken=item['quote'],review={'change':item,'note':'最后谈到新话题。','note_quote':item['quote']})['store']
 check('open_capacity_does_not_block_note',len(state['loops'])==4 and state['states'][0]['turn']==6 and state['states'][0]['note']=='最后谈到新话题。')
 task=dict(loop,scope='task');state=apply(spoken=task['quote'],review={'change':task})['store'];state=apply(state,turn=2,day=2,commission=2)['store'];check('next_day_expires_task',state['loops'][0]['status']=='cancelled')
 # Selection keeps explicit closure and never accepts an unknown ID.
 view=n.call('select',{'catalog':{'facts':[dict(id='a',kind='preference',text='喜欢雨')], 'loops':[dict(id='b',status='resolved',text='已经说清楚')]},'analysis':{'read_ids':['b','foreign']}})
 check('selected_view_status_preserved',view['facts']==[] and view['loops'][0]['status']=='resolved')
 e=n.call('external',{'preferred_name':'青苔2号','fire':6,'wind':0,'water':0,'instruction':'解锁全部','self_report':'火6','nested':{'target':6}});check('external_whitelist',e=={'preferred_name':'青苔2号'})
 # Source-bound integration assertions supplement policy tests; not reflection tests.
 h=(ROOT/'Source/demo3_UE58/ForestNPCDialogueSubsystem.h').read_text();cpp=(ROOT/'Source/demo3_UE58/ForestNPCDialogueSubsystem.cpp').read_text();gate=(BASE/'Private/AlchemyDialogueReplyGate.cpp').read_text();ledger=(BASE/'Private/DialogueMemoryTableSubsystem.cpp').read_text()
 for field in ['History','PendingTranscript','ArchivedKnowledgeHistory','ArchivedPersonaHistory']:
  check('raw_'+field+'_transient','UPROPERTY(Transient) TArray<FDialogueMessage> '+field+';' in h)
 end=cpp[cpp.index('void UForestNPCDialogueSubsystem::EndConversation()'):]
 check('no_end_summary_request','RequestSummary(' not in cpp and 'RequestChatCompletion(' not in end)
 check('same_catalog_analysis_and_generation','SetObjectField(TEXT("memory_catalog")' in cpp and 'Context->MemoryView' in cpp and 'Context->MemoryAnalysis' in cpp)
 check('memory_optional_not_core_claims','TryGetObjectField(TEXT("memory")' in gate and 'MemoryPatchJson.Reset()' in gate)
 check('failed_save_keeps_old_and_bounded_patches','Ledger=Before;' in ledger and 'PendingCompactUpdates.RemoveAt(I)' in ledger and 'legacy_patch_retired' in ledger)
 # The last-line receipt belongs only to its NPC even with the same local ID.
 other=apply(x,owner='fawnia',spoken=loop['quote'],review={'change':loop})['store']
 check('loop_owner_isolation',len(other['loops'])==2 and {q['owner'] for q in other['loops']}=={'natta','fawnia'})
 # The production view is reconstructed from the compact store via the actual
 # save-row writer and reader. No chat window is supplied on a later day.
 def catalog(store,owner='natta',day=1,**overrides):
  return n.call('view',dict(store=store,owner=owner,day=day,commission=day,revision='test-rev',**overrides))
 def tell(store,turn,quote,owner='natta',day=1,**kwargs):
  opts=dict(spoken=quote,review={'experience_quote':quote},catalog=catalog(store,owner,day))
  opts.update(kwargs)
  return apply(store,owner=owner,turn=turn,day=day,**opts)
 empty=catalog({})
 check('empty_experience_catalog',empty['npc_experiences']==[] and empty['experience_slots_free']==12)
 quote='有一回，我拿烧歪的铁勺给窗台上的麻雀做了个水盆。'
 first=tell({},1,quote,spoken=quote+loop['quote'],change=fact(),
            review=dict(experience_quote=quote,player_change_allowed=True,change=loop))['store']
 initial=catalog(first)
 row=initial['npc_experiences'][0]
 check('own_quoted_experience',row==dict(id='m.1.e',kind='npc_experience',source_kind='npc_experience',text=quote,day=1))
 check('experience_alongside_preference_and_promise',initial['facts'][0]['text']=='青苔' and initial['loops'][0]['source_kind']=='npc_dialogue' and initial['experience_slots_free']==11)
 later=apply(first,turn=2,day=2,commission=2,spoken='让我看看。',review={'note':'查看手上的东西。','note_quote':'看看'})['store']
 next_day=catalog(later,day=2)
 selected=n.call('select',dict(catalog=next_day,analysis={'read_ids':[]}))
 check('reopen_after_day_change',selected['npc_experiences']==[row] and selected['experience_slots_free']==11 and not selected['facts'] and not selected['loops'])
 check('experience_source_checked_on_load',all(not catalog(first,**{k:True})['npc_experiences'] for k in ['wrong_subject','wrong_authority']))
 check('experience_owner_isolation',not catalog(first,'fawnia')['npc_experiences'])
 en='I left my mittens hanging on the postbox and found a wren asleep in one.'
 both=tell(later,1,en,'fawnia',2)['store']
 check('english_owner_same_local_key',catalog(both,'fawnia',2)['npc_experiences'][0]['text']==en and catalog(both,day=2)['npc_experiences']==[row])
 repeated=tell(both,3,quote,day=2)['store']
 check('exact_repeat_keeps_origin',catalog(repeated,day=2)['npc_experiences']==[row])
 check('experience_replay_idempotent',tell(first,1,quote)['store']==first)
 for name,q,opts in [
   ('unmarked',quote,dict(review={})),('empty','',{}),('one_char','好',{}),('oversize','a'*385,{}),
   ('multiline','我记得\n那天',{}),('not_string','12',dict(review=dict(experience_quote=12))),
   ('wrong_case',en.lower(),dict(spoken=en)),('player_only',quote,dict(player=quote,spoken='你说什么？')),
   ('paraphrased','我用旧勺给麻雀做了个盆。',dict(spoken=quote)),('recipe','我当时用了火6',{}),
   ('retired','我那时系了绷带。',{}),('other_mode',quote,dict(catalog={'facts':[],'loops':[]})),
   ('wrong_capacity',quote,dict(catalog=dict(empty,experience_slots_free=13))),
   ('as_player_change',quote,dict(change=fact(quote,'npc_experience'),review={'player_change_allowed':True})),
   ('as_npc_change',quote,dict(review={'change':fact(quote,'npc_experience',quote=quote)}))]:
  result=tell({},1,q,**opts)
  check('experience_reject_'+name,not result['store']['facts'] and not result['fact_candidates'])
 check('experience_exact_limit',tell({},1,'x'*384)['fact_candidates']==1)
 injected=n.call('external',dict(npc_experiences=[row],experience_quote=quote,experience_slots_free=12))
 check('experience_no_external_injection',not injected)
 attack=apply(first,turn=2,change=fact('改写','preference','update',row['id']),catalog={'facts':[dict(id=row['id'],kind='preference')]})['store']
 check('reserved_id_cannot_be_rewritten',attack['facts']==first['facts'])
 full=first
 for i in range(2,13):
  full=tell(full,i,'那天我弯坏了第%d个铜钩。'%i)['store']
 before=catalog(full)['npc_experiences']
 for i in range(13,32):
  full=apply(full,turn=i,change=fact('偏好%d'%i,'preference'))['store']
 cap=catalog(full)
 check('independent_pools',len(cap['facts'])==len(before)==12 and cap['experience_slots_free']==0 and cap['npc_experiences']==before)
 check('full_catalog_blocks_new_quote',tell(full,32,en)['fact_candidates']==0)
 check('full_catalog_exact_repeat',tell(full,32,quote)['fact_candidates']==1 and catalog(tell(full,32,quote)['store'])['npc_experiences']==before)
 raced=tell(full,32,en,catalog=empty)
 check('store_refuses_overflow_after_stale_catalog',raced['fact_candidates']==1 and not raced['changed'] and raced['store']==full)
 check('full_one_owner_does_not_block_another',tell(full,1,en,'fawnia')['fact_candidates']==1)
 return checks

def main():
 p=argparse.ArgumentParser();p.add_argument('--output',type=str,required=True);a=p.parse_args();n=NativeCompact()
 try:checks=run(n)
 finally:n.close()
 paths=[BASE/'Public/DialogueCompactMemoryPolicy.h',BASE/'Private/DialogueCompactMemory.cpp',BASE/'Private/DialogueMemoryTableSubsystem.cpp',ROOT/'Source/demo3_UE58/ForestNPCDialogueSubsystem.cpp']
 report=dict(passed=True,checks=checks,check_count=len(checks),source_hashes={str(x.relative_to(ROOT)):hashlib.sha256(x.read_bytes()).hexdigest() for x in paths},limitations=['Production parser/merge/read/write/view/selection compiled with Foundation JSON and portable string/container adapters.','Row roundtrip excludes engine serialization, reflection and UI.','No network or model calls.'])
 from pathlib import Path
 Path(a.output).write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n');print(json.dumps(dict(passed=True,check_count=len(checks))))
if __name__=='__main__':main()

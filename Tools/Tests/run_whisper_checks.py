"""Offline checks. Does not start Unreal, read credentials or make HTTP requests."""
from pathlib import Path
import json,re,tempfile,subprocess
root=Path(__file__).resolve().parents[2]
src=root/'Source/demo3_UE58'
def code(name):
    return (src/(name+'.cpp')).read_text()
ui=code('ForestWhisperWidget')
h=code('ForestHarvestMagic')
region=code('ForestElementRegions')
for suffix in ['', '.en']:
    rows=json.loads((root/'Config'/('ForestElementCodex'+suffix+'.json')).read_text())['entries']
    assert {(x['element'],x['strength']) for x in rows}=={(e,n) for e in ('fire','wind','water') for n in range(1,11)}
    assert len(set(x['whisper'] for x in rows))==30
    for row in rows:
        for field in ('sensation','anchor','change'):
            assert row[field] and all(w.strip() for w in row[field].split('/'))
            assert not re.search(r'\d',row[field])
            assert bool(re.search('[\u4e00-\u9fff]',row[field]))==bool(not suffix)
    assert len({(x['element'],x['anchor'],x['change']) for x in rows})==30
    for row in rows:
        line=row['whisper']
        assert bool(re.search('[\u4e00-\u9fff]',line))==bool(not suffix)
        assert not re.search(r'\d|点数|均分|平分|奇数|偶数|倍数|points|divisible|divide|multiple of',line)
payload=ui.split('void UForestWhisperWidget::Send()')[1].split('void UForestWhisperTurn::Complete')[0]
assert 'RequestScopedCompletion(' in payload
assert 'ForestLanguage::IsEnglish()?EnglishVoice:ChineseVoice' in payload
assert 'Resource->PipValue=DailyRow.PipValue' in region
assert 'DailyRow.PipValue!=Resource->PipValue' in region
assert 'GrantRegionalMaterial(DailyRow.Element,DailyRow.PipValue' in region
assert 'E.Element==Element(Target->Element) && E.Strength==Target->PipValue' in payload
assert 'SetNumberField(TEXT("strength"),Row->Strength)' in payload
assert 'SetObjectField(TEXT("self"),Profile)' in payload
assert 'SetStringField(TEXT("last_answer"),History.Answers.IsEmpty()?FString():History.Answers.Last())' in payload
for key in ('Sensation','Anchor','Change'):
    assert f'TryGetStringField(TEXT("{key.lower()}"),E.{key})' in code('ForestElementCodex')
    assert f'SetStringField(TEXT("{key.lower()}"),Row->{key})' in payload
assert not any(key in payload.split('int32 UForestWhisperWidget::ShownPower()')[0] for key in ('I.PipValue','ResourceId','Commission','E.Whisper','Adjust('))
classifier=payload.split('if(!Scope)')[1].split('else')[0]
assert 'UTF8_TO_TCHAR(Classifier)' in classifier and 'PipValue' not in classifier
assert 'Data->SetObjectField(TEXT("handbook"),Page)' in classifier
assert 'Data->SetStringField(TEXT("job"),E.Description)' in payload
assert 'Scope->MaxCalls=3' in payload and 'RequestTurn(true)' in ui
assert 'MatchesTerm(Voice,E.Anchor) && MatchesTerm(Voice,E.Change)' in ui
assert 'MentionsPower(Voice,E)' in ui and 'UsableVoice(Voice)' in ui
assert 'OutcomeKey==UTF8_TO_TCHAR(Outcome(Verdict.What))' in ui
assert '!History.Answers.Contains(Voice)' in ui and 'if(Accept)Fact=Voice;' in ui
assert 'Row->Whisper' not in ui and '使劲了……还是不够' not in ui
assert '((Intent==Kind::Ability)!=(N>0))' in ui
assert 'Resolve(History.Answers.Num(),Target->PipValue,Intent,Operand,ShownPower())' in ui
policy=(src/'ForestWhisperPolicy.h').read_text()
assert 'self.strength' in policy and 'NEVER receive' not in policy
assert 'Scope->Cancel()' in ui and 'Owner->Pending==this' in ui
assert 'Target->ResourceId!=Resource' in ui and 'Target->ValueDay!=Day' in ui
assert 'Ledger->WhisperDay!=R->ValueDay' in ui and 'Whispers.FindOrAdd(Resource)' in ui
assert 'Log().Answers.Num()>=Limit' in ui and 'else if(Verdict.Spends)' in ui and 'Bag->Persist()' in ui
assert 'I.Element==Target->Element' in ui and 'Bag->ReadBag().FindRef(ChoiceKey)>0' in ui
assert 'Adjust(' not in ui and 'BeginGather(R)' in ui and 'GrantRegionalMaterial(' not in ui
assert 'EKeys::Q' in h and 'Q Talk' in region and 'Q 交谈' in region
assert 'EKeys::LeftMouseButton' in code('ForestIsometricPlayer')
assert '!Bag->HasBagSpace()' in code('ForestPlayerActions') and '!HasBagSpace()' in h
assert 'CurrentDay<=1?BagCapacityDay1:CurrentDay==2?BagCapacityDay2:BagCapacityDay3' in (src/'ForestElementRegions.h').read_text()
assert 'CanSpeakToResource()' in ui and 'View->RefreshGameplayInput()' in ui
assert 'EStep::Questions' in code('ForestNPCDialogueSubsystem') and '不能建议玩家这么问' in code('ForestNPCDialogueSubsystem')
assert 'PipValue' not in region.split('::GetHarvestHint(')[1].split('\n}')[0]
assert 'Entry->SetEnabled(!Scope && Left>0 && !bSelecting)' in ui
assert ui.count('History.Answers.Add(Fact)')==1
assert 'Fact=Voice+' not in ui and 'const bool Sound=' not in ui
assert 'HasWhisperSound' not in ui
assert 'not a generic verdict' in policy and 'self_weaker' in policy
assert 'Puff!' not in policy and '呼——' not in policy
assert 'Greetings and refusals count too.' in ui
lesson=code('ForestNPCDialogueSubsystem')
assert '打招呼和被拒答也算' in lesson and '所有回复都计次' in lesson
assert "maths don't count" not in lesson and '都不计次' not in lesson
assert 'Kind::Divide' not in ui and 'Kind::Odd' not in ui
print("PASS 60 codex clues, static checks of request contents, session keys, cancellation, costs, inputs and harvest path")
with tempfile.TemporaryDirectory() as tmp:
    for test in ('ForestWhisperTests','ForestMessengerLessonTests'):
        exe=Path(tmp)/test
        subprocess.run(['clang++','-std=c++17','-I',str(src),'-I',str(root/'Plugins/DialogueMemoryTable/Source/DialogueMemoryTable/Public'),str(root/'Tools/Tests'/(test+'.cpp')),'-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True)

# Exercise real prompt texts and codex entries without making network requests.
import whisper_prompt_bridge as bridge
assert 'SetStringField(TEXT("job_uses"),E.Reference)' in payload
def sent(request):
    assert request['max_tokens']==380 and request['response_format']=={'type':'json_object'}
    return json.loads(request['messages'][1]['content'])

pairs=0
for en in (False,True):
    for element in ('fire','wind','water'):
        shell=element=='water'
        q='How strong are you?' if en else '你的力气怎么样？'
        question='And this time?' if en else '那这回呢？'
        answer='Have a look!' if en else '仔细瞧呀！'
        classify=sent(bridge.classify(element,en,question,q,answer))
        assert 'self' not in classify and len(classify['handbook'])==10
        for power in range(1,11):
            first=sent(bridge.build(element,power,shell,en,q))
            assert first['self']['strength']==power and first['last_answer']==''
            assert ('shell' in first['creature'])==shell
            for level in range(1,11):
                ability=sent(bridge.build(element,power,shell,en,question,q,answer,kind='ability',n=level))
                compare=sent(bridge.build(element,power,shell,en,question,q,answer,kind='compare',shown='M',item_power=level))
                assert ability['last_answer']==compare['last_answer']==answer and ability['previous']==q
                assert ability['outcome']==('fits' if power==level else 'insufficient' if power<level else 'excessive')
                assert ability['gap']==abs(power-level)
                assert classify['handbook'][str(level)].endswith(ability['job_uses'])
                assert compare['outcome']==('equal' if power==level else 'self_weaker' if power<level else 'self_stronger')
                assert 'item_power' not in compare and 'gap' not in compare and 'job_uses' not in compare
                pairs+=1
    q='How strong are you?' if en else '火大吗？'
    good='I dry damp bricks to their core!' if en else '砖心里的湿气也能烘干呀！'
    nature=bridge.build('fire',6,False,en,q)
    ok=lambda voice:bridge.valid(dict(voice=voice,outcome='none'),en,nature)
    assert ok(good)
    assert not ok('Still sleeping.' if en else '还在打盹呀。')
    assert not ok('I dry six bricks.' if en else '能烘干六块砖。')
    assert not ok('I dry 6 bricks.' if en else '能烘干６块砖。')
    assert not ok('能把砖烘干。' if en else 'I dry bricks.')
    assert not bridge.valid(dict(voice=good,outcome='none'),en,bridge.build('fire',6,False,en,q,q,good))
    assert not bridge.valid(dict(voice=good,outcome='fits'),en,nature)
    # Optional sounds must pass on either turn, with the same factual checks.
    voiced='Hiss! I dry those damp bricks right through.' if en else '潮砖滋滋冒气，砖心也能烘干。'
    sound_only='Hiss!' if en else '滋滋！'
    numbered='Hiss! I dry six bricks.' if en else '滋滋，能烘干六块砖。'
    assert ok(voiced)
    for rewrite in (False,True):
        follow=bridge.build('fire',6,False,en,q,q,good,rewrite=rewrite)
        system=follow['messages'][0]['content']
        assert 'Use sound effects sparingly' in system
        assert 'Omit sound effects' not in system and '不要拟声' not in system
        if rewrite:
            instruction=sent(follow)['rewrite']
            assert '不用拟声词' not in instruction and 'sounds' not in instruction
        assert bridge.valid(dict(voice=voiced,outcome='none'),en,follow)
        for invalid in (sound_only,numbered):
            assert not bridge.valid(dict(voice=invalid,outcome='none'),en,follow)
    repeated=bridge.build('fire',6,False,en,q,q,voiced)
    assert not bridge.valid(dict(voice=voiced,outcome='none'),en,repeated)
print('PASS',pairs,'bilingual ability/comparison payload pairs, two-turn context, language, optional sounds, numeric and duplicate checks (offline)')

"""Offline harness for ForestWhisperWidget. Builds API payloads but never sends them.

Use classify first for natural questions, then build with returned kind and n.
For fixed-intent tests build defaults to nature. Call valid on the model's JSON
content with the same request. This mirrors the UE filters, not human judgment.
"""
import json
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'Source/demo3_UE58'
POLICY = (SRC / 'ForestWhisperPolicy.h').read_text()
WIDGET = (SRC / 'ForestWhisperWidget.cpp').read_text()
PROMPTS = dict(re.findall(r'constexpr char (\w+)\[\]=R"FOREST\((.*?)\)FOREST";', POLICY, re.S))
BOOK = {en: json.loads((ROOT / 'Config' / ('ForestElementCodex.en.json' if en else 'ForestElementCodex.json')).read_text())['entries'] for en in (False, True)}


def _data(english, question, previous_question, previous_answer, shown):
    return dict(language='English' if english else 'Chinese', question=question.strip(), shown=shown,
                previous=previous_question, last_answer=previous_answer)


def _payload(system, data, temperature):
    return dict(model='deepseek-chat', messages=[dict(role='system', content=system),
                dict(role='user', content=json.dumps(data, ensure_ascii=False, separators=(',', ':')))],
                temperature=temperature, max_tokens=380, response_format={'type':'json_object'})


def classify(element, english, question, previous_question='', previous_answer='', shown=''):
    data = _data(english, question, previous_question, previous_answer, shown)
    data['handbook'] = {str(e['strength']): ' '.join(e[k] for k in ('title','description','reference'))
                        for e in BOOK[english] if e['element']==element}
    if len(data['handbook']) != 10:
        raise ValueError('Bad element')
    return _payload(PROMPTS['Classifier'], data, 0)


def build(element, power, is_shell, english, question, previous_question='', previous_answer='',
          *, kind='nature', n=0, shown='', item_power=0, rewrite=False, shy=False):
    data = _data(english, question, previous_question, previous_answer, shown)
    rows = {e['strength']:e for e in BOOK[english] if e['element']==element}
    row = rows[power]
    species = ('little floating shell, a sleepy ripple' if is_shell else
               'little fire mushroom, cosy sparks' if element=='fire' else 'little wind mushroom, fluttering leaves')
    data['creature'] = species + (', a little shy' if shy else ', a little bouncy')
    data['self'] = {k:row[k] for k in ('strength','sensation','description','anchor','change')}
    data.update(kind=kind, outcome='none')
    if kind=='ability':
        data.update(job=rows[n]['description'], job_uses=rows[n]['reference'], gap=abs(power-n),
                    outcome='insufficient' if power<n else 'excessive' if power>n else 'fits')
    elif kind=='compare':
        data['outcome'] = ('nothing_shown' if not shown or not 1<=item_power<=10 else
                           'self_weaker' if power<item_power else 'self_stronger' if power>item_power else 'equal')
    elif kind not in ('nature','chat','mixed'):
        raise ValueError('Invalid intent or local refusal')
    if rewrite:
        snippet = WIDGET.split('if(bRewrite)Data->SetStringField')[1].split('System.Content=')[0]
        data['rewrite'] = _terms(snippet)[2 if english else 1]
    return _payload(PROMPTS['Prompt']+PROMPTS['EnglishVoice' if english else 'ChineseVoice'],data,.35)


def _terms(s):
    return [json.loads(v) for v in re.findall(r'TEXT\(("(?:[^"\\]|\\.)*")\)',s)]


def _group(function):
    return _terms(WIDGET.split('static bool '+function+'(')[1].split('\n}')[0])


def _any(text, terms):
    return any(t.lower() in text.lower() for t in terms)


def valid(text, english, request=None):
    try:
        obj = json.loads(text) if isinstance(text,str) else text
    except ValueError:
        return False
    if not isinstance(obj,dict) or set(obj)!={'outcome','voice'} or not all(isinstance(v,str) for v in obj.values()):
        return False
    v = obj['voice'].strip()
    if not v or len(v.encode('utf-16le'))//2 > (100 if english else 28):
        return False
    if bool(re.search('[a-zA-Z]',v))!=english or bool(re.search('[\u3400-\u9fff]',v))==english:
        return False
    if re.search(r'\d',v) or _any(v,_group('Arithmetic')+_group('Direct')):
        return False
    blocked = _terms(WIDGET.split('if(Any(S,{TEXT("\\n")')[1].split('}))return false;')[0])
    labels = _terms(WIDGET.split('!Any(Voice,{TEXT("self_")')[1].split('});')[0])
    if _any(v,blocked+labels+['\n','self_']):
        return False
    actions = re.search(r'const FString Actions=TEXT\("([^"]+)"',WIDGET).group(1)
    if re.search('一(?!['+actions+'样锅层截])',v) or re.search(r'\b(one|two|three|four|five|six|seven|eight|nine|ten|zero)\b',v,re.I):
        return False
    if request is None:
        return True
    data = json.loads(request['messages'][1]['content'])
    if obj['outcome']!=data['outcome'] or v==data['last_answer']:
        return False
    def grounded(e):
        return _any(v,e['anchor'].split('/')) and _any(v,e['change'].split('/'))
    if data['kind']=='nature':
        return grounded(data['self'])
    if data['kind']=='chat':
        if _any(v,_group('MentionsPower')):
            return False
        element = next(e['element'] for e in BOOK[english] if e['anchor']==data['self']['anchor'] and e['strength']==data['self']['strength'])
        return not any((grounded(e) or _any(v,[e['sensation']])) for e in BOOK[english] if e['element']==element)
    return True

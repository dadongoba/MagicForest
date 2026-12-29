#!/usr/bin/env python3
"""Offline checks of the native dialogue builder and disclosure ledger.

The host supplies the same JSON-backed facts as UE. No model, game save or
network is used. These checks cannot measure the quality of generated speech.
"""
import json
import subprocess
from pathlib import Path

from dialogue_fact_host import FactHost
from dialogue_policy_bridge import BASE, NativePolicy, extract


def compile_guidance(native):
    """Run the real renderer against an intentionally mixed fact catalog."""
    source = (BASE / 'Private/AlchemyDialogueKnowledge.cpp').read_text()
    function = extract(source, 'FactGuidance') + '\n' + extract(source, 'Rules')
    stub = r'''
#include <algorithm>
#include <iostream>
#include <string>
#include <vector>
#define TEXT(s) s
using int32=int;
using FString=std::string;
struct FName : FString {
 using FString::FString;
 FString ToString()const{return *this;}
};
template <typename T> struct TArray : std::vector<T> {
 using std::vector<T>::vector;
 bool Contains(const T& id)const{return std::find(this->begin(),this->end(),id)!=this->end();}
};
struct FAlchemyCommissionDefinition {};
struct Fact { FName Id; FString Topic, Text; bool bCharacter; };
TArray<Fact> Facts(const FAlchemyCommissionDefinition&,int) {
 return {{"task.purpose","purpose","TASK_SENTINEL",false},
         {"task.limit","constraint","LIMIT_SENTINEL",false},
         {"person.work","backstory","WORK_SENTINEL",true},
         {"person.habit","backstory","HABIT_SENTINEL",true}};
}
'''
    driver = r'''
int main(int argc,char**) {
 if(argc>3){std::cout<<Rules();return 0;}
 TArray<FName> allowed={"task.purpose","person.work","person.habit"};
 TArray<FName> known={"task.purpose"};
 if(argc>2)known.push_back("person.work");
 std::cout<<FactGuidance({},2,allowed,known,argc>1);
}
'''
    exe = Path(native.tmp.name) / 'personal-guidance'
    subprocess.run(['c++', '-std=c++17', '-x', 'c++', '-', '-o', str(exe)],
                   input=stub + function + driver, text=True, check=True)
    return lambda *args: subprocess.check_output([str(exe), *args], text=True)


def fact_lines(prompt):
    return {line.split(' ', 1)[0]: line for line in prompt.splitlines()
            if line.startswith('person.')}


def check_renderer(native):
    render = compile_guidance(native)
    ordinary, first, second = render(), render('personal'), render('personal', 'heard')
    for marker in ('TASK_SENTINEL', 'LIMIT_SENTINEL'):
        assert marker in ordinary and marker not in first and marker not in second
    before, after = fact_lines(first), fact_lines(second)
    assert set(before) == set(after) == {'person.work', 'person.habit'}
    assert before['person.work'] != after['person.work']
    assert before['person.habit'] == after['person.habit']
    # The shared task instructions include broad restrictions on use and
    # delivery. Test the assembled result, not any particular Chinese phrase.
    task_rules = render('read', 'task', 'rules')
    assert task_rules and task_rules in native.call('prompt', 'operator', 1, 4, '{}')
    assert task_rules not in native.call('prompt', 'operator', 1, -1, '{}')
    print('PASS native personal guidance omits tasks and constraints, marks only disclosed facts')


def check_persona(host, who):
    commissions = sorted(i for i, e in host.entries.items() if e['persona'] == who)
    assert len(commissions) == 3
    facts = host.personas[who]
    known = []
    # Simulate a successful disclosure at each layer. The same known facts
    # must survive all three requests without making the next layer visible.
    for layer in (1, 2, 3):
        ids = [f['id'] for f in facts if f['minimum_layer'] <= layer]
        new_id = next(f['id'] for f in facts if f['minimum_layer'] == layer)
        assert set(known) < set(ids)
        selected = ['task.purpose', 'task.wind.a']
        snapshots = []
        for idx in commissions:
            previous = known + selected
            allowed = host.allowed(idx, layer, selected, previous, personal_only=True)
            assert allowed == ids, (idx, layer, allowed)
            memory = {'nickname': 'Birch', 'target': [9, 8, 7], 'recipe': 'fire=9'}
            prompt = host.prompt(idx, layer, allowed, previous, memory, personal_only=True)
            snapshots.append(prompt)
            assert 'Birch' in prompt and 'fire=9' not in prompt and '[9, 8, 7]' not in prompt
            assert 'task.' not in prompt and host.native.call('rules', 'state') not in prompt
            authority = json.loads(prompt[prompt.rindex('{'):])
            assert authority == dict(visibility='internal_only',
                                     commission_state='not_accepted', action_receipt='none')
            assert all(e['purpose'] not in prompt and e['private_brief'] not in prompt
                       for e in host.entries.values())
            fields = fact_lines(prompt)
            assert set(fields) == set(ids)
            for fact in facts:
                if fact['id'] in fields:
                    assert fact['text'] in fields[fact['id']]
            fresh = fact_lines(host.guidance(idx, layer, allowed, [], personal_only=True))
            assert {k for k in fields if fields[k] != fresh[k]} == set(known)
            # Switching back to an actual commission restores its own purpose.
            work = host.allowed(idx, layer, [], known)
            normal = host.prompt(idx, layer, work, known)
            assert 'task.purpose' in normal and host.entries[idx]['purpose'] in normal
        assert snapshots[0] == snapshots[1] == snapshots[2], (who, layer)
        assert host.commit(ids, [new_id], known, False) == known
        assert host.commit(ids, [new_id, 'task.purpose'], known) == known
        if layer < 3:
            locked = next(f['id'] for f in facts if f['minimum_layer'] == layer + 1)
            assert host.commit(ids, [locked], known) == known
            assert host.native.call('promote', layer, layer + 1, 1, 1, 0)
            assert not host.native.call('promote', layer, layer + 1, 0, 1, 0)
            assert not host.native.call('promote', layer, layer + 1, 1, 1, 1)
        known = host.commit(ids, [new_id], known)
        assert known[-1] == new_id and len(known) == layer
    print('PASS', who, 'three layers across three commissions, private facts and disclosure history')


def check_forest_chains(native, host):
    # Replays reviewed fact ids and an explicit planner reference. Does not
    # pretend to infer the meaning of a player message without the model.
    cases = [
        (1, 'person.arrival', 'person.moving', 'person.office'),
        (1, 'person.school', 'person.return', 'person.teacher'),
        (4, 'person.arrival', 'person.moving', 'person.surveillance'),
        (4, 'person.woods', 'person.recognition', 'person.call'),
        (7, 'person.arrival', 'person.moving', 'person.banned'),
        (7, 'person.woods', 'person.revision', 'person.copy'),
    ]
    for idx, first, second, secret in cases:
        known = []
        for layer, anchor, locked in [(1, first, second), (2, second, secret)]:
            ids = host.allowed(idx, layer, [], known, personal_only=True)
            assert anchor in ids and locked not in ids and secret not in ids
            assert anchor not in host.leads(idx, layer, known)
            known = host.commit(ids, [anchor], known)
            assert anchor in host.leads(idx+1, layer, known)
            assert native.call('followup', layer, layer, layer, 1, 1, 1, 0) == layer+1
            for args in [(0,1,1,0),(1,0,1,0),(1,1,0,0),(1,1,1,1)]:
                assert native.call('followup', layer, layer, layer, *args) == layer
            assert anchor not in host.leads(idx, layer+1, known)
            assert locked in host.allowed(idx+1, layer+1, [], known, personal_only=True)
    print('PASS six forest / personal follow-up chains, no off-topic, unseen or presentation promotion')


def main():
    native = NativePolicy()
    try:
        check_renderer(native)
        host = FactHost(native)
        assert set(host.personas) == {'blacksmith', 'operator', 'novelist'}
        check_forest_chains(native, host)
        for who in host.personas:
            check_persona(host, who)
    finally:
        native.close()


if __name__ == '__main__':
    main()

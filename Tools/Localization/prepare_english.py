#!/usr/bin/env python3
"""Read-only candidate extraction, not a runtime translator or complete UE text gather.
Usage: python3 Tools/Localization/prepare_english.py [--root PROJECT] [--output DIR]
Blueprint/UMG assets and assembled strings require a later UE gather/manual audit.
"""
import argparse, hashlib, json, re
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('--root',type=Path,default=Path(__file__).resolve().parents[2]);p.add_argument('--output',type=Path);a=p.parse_args()
root=a.root.resolve();out=a.output or root/'Docs/Localization';out.mkdir(parents=True,exist_ok=True)
han=re.compile(r'[\u3400-\u9fff]');literal=re.compile(r'TEXT\s*\(\s*"((?:\\.|[^"\\])*)"\s*\)')
rows=[];sources={}
def add(path,location,text,kind,line=None):
 rel=path.relative_to(root).as_posix();key=hashlib.sha256((rel+'\0'+location+'\0'+text).encode()).hexdigest()[:20]
 rows.append(dict(key=key,source=rel,location=location,line=line,kind=kind,zh=text,en=None,status='untranslated_candidate',format_tokens=re.findall(r'%(?:\d+\$)?[-+0 #]*\d*(?:\.\d+)?[diuoxXfFeEgGaAcsp%]|\{[^{}]+\}',text)))
 sources[rel]=hashlib.sha256(path.read_bytes()).hexdigest()
for folder in ['Source/demo3_UE58','Plugins/DialogueMemoryTable/Source']:
 for path in sorted((root/folder).rglob('*')):
  if path.suffix not in {'.cpp','.h'}:continue
  text=path.read_text(encoding='utf-8-sig')
  for m in literal.finditer(text):
   if han.search(m.group(1)):
    line=text.count('\n',0,m.start())+1
    add(path,'TEXT@'+str(line)+':'+str(m.start()-text.rfind('\n',0,m.start())),m.group(1),'cpp_literal_requires_context_review',line)
for path in sorted((root/'Config').glob('*.json')):
 def walk(x,pointer=''):
  if isinstance(x,dict):
   for k,v in x.items():walk(v,pointer+'/'+str(k).replace('~','~0').replace('/','~1'))
  elif isinstance(x,list):
   for i,v in enumerate(x):walk(v,pointer+'/'+str(i))
  elif isinstance(x,str) and han.search(x):add(path,pointer,x,'json_string_requires_field_review')
 walk(json.loads(path.read_text(encoding='utf-8-sig')))
rows.sort(key=lambda r:(r['source'],r['line'] or 0,r['location']))
result={'schema_version':1,'status':'preparation_only_not_loaded_by_game','coverage':'CJK TEXT literals and CJK JSON string leaves; not a complete localization gather','exclusions':['Blueprint/UMG assets','non-TEXT literals','runtime concatenation and formatting context','image-embedded text','previously generated save content'],'summary':{'candidate_count':len(rows),'source_file_count':len(sources),'cpp_candidates':sum(r['kind'].startswith('cpp') for r in rows),'json_candidates':sum(r['kind'].startswith('json') for r in rows)},'source_sha256':sources,'entries':rows}
(out/'English_Source_Inventory.json').write_text(json.dumps(result,ensure_ascii=False,indent=2)+'\n')
print(json.dumps(result['summary']))

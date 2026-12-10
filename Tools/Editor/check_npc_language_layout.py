import unreal as u,json
from pathlib import Path
r=json.loads(u.ForestLanguageChecks.capture_npc_layout_checks())
(Path(u.Paths.project_saved_dir())/'NpcLanguageLayoutChecks.json').write_text(json.dumps(r,ensure_ascii=False,indent=2))
assert r.get('passed'),r
print('NPC_LANGUAGE_LAYOUT_CHECKS_PASSED')

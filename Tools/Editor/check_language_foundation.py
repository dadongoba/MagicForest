"""Run compiled UE checks with a disposable preference file; no player save writes."""
import json
from pathlib import Path
import unreal as u
r=json.loads(u.ForestLanguageChecks.run_checks())
p=Path(u.Paths.project_saved_dir())/'LanguageFoundationChecks.json'
p.write_text(json.dumps(r,ensure_ascii=False,indent=2))
assert r.get('passed'),r
print('FOREST_LANGUAGE_FOUNDATION_CHECKS_PASSED')

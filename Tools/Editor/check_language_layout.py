import unreal as u,json
from pathlib import Path
foundation=json.loads(u.ForestLanguageChecks.run_checks())
assert foundation.get("passed"),foundation
(Path(u.Paths.project_saved_dir())/"LanguageFoundationChecks.json").write_text(json.dumps(foundation,ensure_ascii=False,indent=2))
r=json.loads(u.ForestLanguageChecks.capture_layout_checks())
(Path(u.Paths.project_saved_dir())/'LanguageLayoutChecks.json').write_text(json.dumps(r,ensure_ascii=False,indent=2))
assert r.get('passed'),r
print('FOREST_LANGUAGE_LAYOUT_RENDERED')

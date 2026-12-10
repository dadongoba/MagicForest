import unreal as u,json
from pathlib import Path
r=json.loads(u.ForestLanguageChecks.export_consequence_fixtures())
assert len(r.get('cases',[]))==27,r
(Path(u.Paths.project_saved_dir())/'EnglishConsequenceFixtures.json').write_text(json.dumps(r,ensure_ascii=False,indent=2))

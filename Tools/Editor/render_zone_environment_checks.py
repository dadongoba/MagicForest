"""Real-RHI isolated rendering; no editor window and no project map/save changes."""
from pathlib import Path
import json
import runpy
import unreal as u
root = Path(u.Paths.project_dir()).resolve()
runpy.run_path(str(root/'Tools/Editor/check_zone_material_coverage.py'))
result = json.loads(u.ForestEnvironmentValidation.render_checks())
(root/'Saved/ForestEnvironmentRenderChecks.json').write_text(json.dumps(result,ensure_ascii=False,indent=2))
if not result.get('passed'):
    raise RuntimeError('Render checks failed; see Saved/ForestEnvironmentRenderChecks.json')
print('FOREST_ENVIRONMENT_RENDER_CHECKS_PASSED')

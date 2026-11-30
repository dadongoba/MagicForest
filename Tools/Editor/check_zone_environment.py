"""Execute installed native checks in an isolated in-memory world, no map or save writes."""
from pathlib import Path
import json
import unreal as u
root = Path(u.Paths.project_dir()).resolve()
result = json.loads(u.ForestEnvironmentValidation.run_checks())
(root/'Saved/ForestEnvironmentNativeChecks.json').write_text(json.dumps(result,ensure_ascii=False,indent=2))
if not result.get('passed'):
    raise RuntimeError('Native environment checks failed; see Saved/ForestEnvironmentNativeChecks.json')
print('FOREST_ENVIRONMENT_NATIVE_CHECKS_PASSED')

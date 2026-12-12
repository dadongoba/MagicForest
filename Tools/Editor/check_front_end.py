"""Exercise production session storage, archive gate, gateway and actual Slate widgets."""
import json
from pathlib import Path
import unreal as u
root = Path(u.Paths.project_dir())
for name, result in [('FrontEndNativeChecks', u.ForestFrontEnd.run_checks()), ('FrontEndLayoutChecks', u.ForestFrontEnd.capture_checks())]:
    data = json.loads(result)
    out = root / 'Saved' / (name + '.json')
    out.write_text(json.dumps(data, ensure_ascii=False, indent=2))
    assert data.get('passed'), str(out)
print('FRONT_END_CHECKS_COMPLETE')

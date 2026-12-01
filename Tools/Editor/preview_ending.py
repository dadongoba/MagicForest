import unreal as u
import json
from pathlib import Path
r=json.loads(u.ForestNPCPortraitCapture.capture_ending_ui_preview())
(Path(u.Paths.project_saved_dir())/'EndingUIReport.json').write_text(json.dumps(r))
assert r.get('passed'),r

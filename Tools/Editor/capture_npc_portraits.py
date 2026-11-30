"""Capture the three actual NPC Blueprints in an isolated, non-playing world."""
from pathlib import Path
import json
import unreal as u
root=Path(u.Paths.project_dir()).resolve()
report=json.loads(u.ForestNPCPortraitCapture.capture_portraits())
(root/'Saved/NPCPortraitCapture.json').write_text(json.dumps(report,ensure_ascii=False,indent=2))
if not report.get('passed'):
    raise RuntimeError('Portrait capture failed; inspect Saved/NPCPortraitCapture.json')
print('NPC_PORTRAIT_CAPTURE_PASSED')

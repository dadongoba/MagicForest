"""Render the actual finder Slate UI, including dynamic portrait binding, without a window."""
from pathlib import Path
import json
import unreal as u
root=Path(u.Paths.project_dir()).resolve()
report=json.loads(u.ForestNPCPortraitCapture.capture_ui_preview())
(root/'Saved/NPCPortraitUI.json').write_text(json.dumps(report,ensure_ascii=False,indent=2))
if not report.get('passed'):
    raise RuntimeError('Portrait Slate preview failed')
print('NPC_PORTRAIT_UI_PREVIEW_PASSED')

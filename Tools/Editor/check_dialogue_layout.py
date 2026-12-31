import json
from pathlib import Path

import unreal

result = json.loads(unreal.ForestLanguageChecks.capture_dialogue_layout_checks())
dest = Path(unreal.Paths.project_saved_dir()) / 'DialogueLayoutChecks.json'
dest.write_text(json.dumps(result, ensure_ascii=False, indent=2), encoding='utf-8')
assert result.get('passed'), result
assert len(result.get('frames', [])) == 24, result
print('DIALOGUE_LAYOUT_CHECKS_PASSED')

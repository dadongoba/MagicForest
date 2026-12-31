"""Run the native offline journey check. No editor map or game session is opened."""
import json
from pathlib import Path
import unreal as u

report = json.loads(u.ForestJourneyValidation.run_checks())
out = Path(u.Paths.project_saved_dir()) / "ForestJourneyNativeChecks.json"
out.write_text(json.dumps(report, ensure_ascii=False, indent=2))
if not report.get("passed"):
    raise RuntimeError("Native journey check failed. See " + str(out))
print("FOREST_JOURNEY_NATIVE_CHECKS_PASSED")

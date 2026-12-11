import unreal as u,json
from pathlib import Path
checks=json.loads(u.ForestNPCPerformance.check_performance());(Path(u.Paths.project_saved_dir())/'NpcPerformanceChecks.json').write_text(json.dumps(checks,indent=2));assert checks.get('passed')
result=json.loads(u.ForestNPCPerformance.render_performance());p=Path(u.Paths.project_saved_dir())/'NpcPerformanceRender.json';p.write_text(json.dumps(result,indent=2));assert result.get('passed'),str(p)

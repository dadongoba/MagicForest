import unreal as u,json
from pathlib import Path
result=json.loads(u.ForestNPCPerformance.check_performance())
p=Path(u.Paths.project_saved_dir())/'NpcPerformanceChecks.json';p.write_text(json.dumps(result,indent=2))
assert result.get('passed'),str(p)
print('NPC_PERFORMANCE_CHECKS_PASSED',len(result['checks']))

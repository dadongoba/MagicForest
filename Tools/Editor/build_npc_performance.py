import unreal as u,json
from pathlib import Path
result=json.loads(u.ForestNPCPerformance.build_performance_assets())
p=Path(u.Paths.project_saved_dir())/'NpcPerformanceAssets.json';p.write_text(json.dumps(result,indent=2))
assert result.get('passed'),str(p)
print('NPC_PERFORMANCE_ASSETS_CREATED',len(result['checks']))

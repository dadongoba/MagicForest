import unreal as u,json,runpy
from pathlib import Path
root=Path(u.Paths.project_dir())
for name,result in [('OpeningTutorialNative',u.ForestTutorial.run_checks()),('OpeningTutorialLayout',u.ForestTutorial.capture_checks())]:
 data=json.loads(result);p=root/'Saved'/(name+'.json');p.write_text(json.dumps(data,ensure_ascii=False,indent=2));assert data.get('passed'),str(p)
runpy.run_path(str(root/'Tools/Editor/check_npc_language_layout.py'),run_name='__main__')
print('OPENING_TUTORIAL_CHECKS_COMPLETE')

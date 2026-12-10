import runpy
from pathlib import Path
import unreal as u
root=Path(u.Paths.project_dir())
for name in ['check_language_foundation.py','check_language_layout.py','check_npc_language_layout.py','export_english_consequence_fixtures.py']:
 runpy.run_path(str(root/'Tools/Editor'/name),run_name='__main__')
print('FULL_LOCALIZATION_NATIVE_VERIFICATION_COMPLETE')

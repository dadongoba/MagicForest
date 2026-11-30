"""Explicit asset-install entry point. Run only after headless-UE authorization.
Backs up the allowlisted files, invokes UE Python without a UI, checks the report/log,
and restores disk originals on failure after the child process has exited.
"""
import argparse
import json
from pathlib import Path
import shutil
import subprocess
import time

parser = argparse.ArgumentParser()
parser.add_argument('--project', type=Path, required=True)
parser.add_argument('--ue-cmd', type=Path, required=True)
a = parser.parse_args()
project = a.project.resolve()
root = project.parent
stamp = time.strftime('%Y%m%d-%H%M%S')
backup = root / 'Saved/ForestZoneInstallTransaction' / stamp
backup.mkdir(parents=True)
materials = [
 'Foliage/M_Tree_GlobalWind_Master', 'Foliage/M_Plants_Master',
 'Foliage/M_Grass_Master', 'Foliage/M_FoliageBillboard_Master',
 'Water/M_RiverMaster', 'Water/M_Water_Base',
]
files = [root / 'Content/DreamscapeSeries/SharedResources/Materials' / (s + '.uasset') for s in materials]
for f in files:
    if not f.is_file():
        raise SystemExit('Missing source material: ' + str(f))
    dest = backup / f.relative_to(root)
    dest.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(f, dest)
report = root / 'Saved/ForestZoneMaterialInstall.json'
if report.exists():
    shutil.copy2(report, backup / 'previous_report.json')
    report.unlink()
log = backup / 'headless.log'
script = root / 'Tools/Editor/install_zone_environment_materials.py'
cmd = [str(a.ue_cmd), str(project), '-run=pythonscript', '-script=' + str(script),
       '-unattended', '-nop4', '-nosplash', '-nullrhi', '-nosound', '-NoLiveCoding',
       '-stdout', '-FullStdOutLogOutput', '-MaxParallelActions=2',
       '-ini:Engine:[DevOptions.Shaders]:NumUnusedShaderCompilingThreads=9',
       '-ini:Engine:[DevOptions.Shaders]:PercentageUnusedShaderCompilingThreads=90']
success = False
try:
    with log.open('w') as out:
        completed = subprocess.run(cmd, stdout=out, stderr=subprocess.STDOUT, timeout=1800)
    text = log.read_text(errors='replace')
    rows = json.loads(report.read_text()) if report.exists() else []
    statuses = [row.get('status') for row in rows]
    success = (completed.returncode == 0 and len(statuses) == len(files)
               and all(s in ('saved_needs_shader_validation', 'already_installed') for s in statuses)
               and 'LogPython: Error:' not in text and 'Failed to compile Material' not in text)
    if not success:
        raise RuntimeError('Asset processing did not pass: ' + str(log))
finally:
    if not success:
        for f in files:
            shutil.copy2(backup / f.relative_to(root), f)
        print('Restored material files. See diagnostic log:', log)
if success:
    print('Material graph installation completed. NullRHI is not shader/render validation.')
    print('Backup:', backup)
    print('Report:', report)

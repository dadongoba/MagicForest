"""Repeatable headless checks; validates fresh reports rather than process exit alone."""
import argparse
import json
import os
from pathlib import Path
import signal
import subprocess
import time

p=argparse.ArgumentParser()
p.add_argument('--project',type=Path,required=True)
p.add_argument('--ue-cmd',type=Path,required=True)
p.add_argument('--native-only',action='store_true')
a=p.parse_args();project=a.project.resolve();root=project.parent
for name,script,render in [('Native','check_zone_environment.py',False)]+([] if a.native_only else [('Render','render_zone_environment_checks.py',True)]):
    report=root/('Saved/ForestEnvironment'+name+'Checks.json')
    if report.exists():
        report.rename(report.with_suffix('.previous.json'))
    log=root/('Saved/ForestEnvironment'+name+'Checks.log')
    command=[str(a.ue_cmd.resolve()),str(project),'-run=pythonscript',
             '-script='+str(root/'Tools/Editor'/script),'-unattended','-nop4','-nosplash',
             '-nosound','-NoLiveCoding','-stdout','-FullStdOutLogOutput',
             '-ini:Engine:[DevOptions.Shaders]:NumUnusedShaderCompilingThreads=9',
             '-ini:Engine:[DevOptions.Shaders]:PercentageUnusedShaderCompilingThreads=90']
    command+=['-RenderOffscreen','-AllowCommandletRendering'] if render else ['-nullrhi']
    with log.open('w') as output:
        child=subprocess.Popen(command,stdout=output,stderr=subprocess.STDOUT,start_new_session=True)
        try:
            code=child.wait(timeout=1800)
        except BaseException:
            os.killpg(child.pid,signal.SIGTERM)
            try:
                child.wait(timeout=15)
            except subprocess.TimeoutExpired:
                os.killpg(child.pid,signal.SIGKILL);child.wait()
            raise
    result=json.loads(report.read_text()) if report.exists() else {}
    if code!=0 or not result.get('passed'):
        raise SystemExit(name+' checks failed; inspect '+str(log)+' and '+str(report))
    print(name,'checks passed:',len(result.get('checks',[])))

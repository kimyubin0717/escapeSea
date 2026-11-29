"""Run the requested gameplay review checks sequentially, keeping full logs."""
from pathlib import Path
import json
import re
import subprocess

project=Path(__file__).resolve().parents[2]
record=Path.home()/'SeaQA20261127'
engine='C:/Program Files/Epic Games/UE_5.7/Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
results=[]
for label,flag in [('input','AbyssInputCheck'),('exploration','AbyssExplorationCheck'),
                   ('balance','AbyssBalanceCheck'),('audit','AbyssAuditCheck'),('progression','')]:
    log=record/(label+'-final.log')
    args=[engine,str(project/'mama.uproject'),'-game','-AbyssSmokeTest','-nullrhi',
          '-unattended','-nosound','-ExecCmds=t.MaxFPS 60','-abslog='+str(log)]
    if flag:args.append('-'+flag)
    with (record/(label+'-console.log')).open('w',encoding='utf8') as out:
        p=subprocess.run(args,stdout=out,stderr=subprocess.STDOUT,creationflags=subprocess.BELOW_NORMAL_PRIORITY_CLASS)
    text=log.read_text(encoding='utf8',errors='replace')
    lines=[line for line in text.splitlines() if ('TEST' in line or 'CHECK' in line) and ('PASS' in line or 'FAIL' in line)]
    failures=[line for line in lines if re.search(r'\bFAIL(?:ED)?\b',line)]
    row={'suite':label,'exit':p.returncode,'passes':sum('PASS' in line for line in lines),'failures':failures}
    results.append(row)
    (record/'engine-checks.json').write_text(json.dumps(results,indent=2))
    print(json.dumps(row),flush=True)
    if p.returncode or failures:break

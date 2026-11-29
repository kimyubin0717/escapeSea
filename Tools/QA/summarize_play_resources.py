"""Join actual game phases with guarded CPU samples; report desktop GPU separately."""
import json
import re
import sys
from datetime import datetime, timezone
from pathlib import Path
from statistics import mean

folder=Path(__file__).resolve().parents[2]/'Saved/Automation/Review'
label=sys.argv[1]
assert re.fullmatch(r'[A-Za-z0-9_-]+',label)
result=json.loads((folder/(label+'-result.json')).read_text(encoding='utf-8'))
frames=[json.loads(s) for s in Path(result['frame_metrics']).read_text(encoding='utf-8-sig').splitlines()]
cpu=json.loads((folder/(label+'-cpu.json')).read_text())
resources=json.loads((folder/(label+'-resources.json')).read_text())['samples']
log=Path(result['log']).read_text(encoding='utf-8',errors='replace')
stamp=re.search(r'\[([\d.]+-[\d.:]+)\].*ABYSS_PERF',log)
assert stamp and frames
origin=datetime.strptime(stamp[1],'%Y.%m.%d-%H.%M.%S:%f').replace(tzinfo=timezone.utc).timestamp()-frames[0]['seconds']
started=result.get('started_unix',resources[0]['time'])
report={'label':label,'cpu_budget':result['cpu_budget'],'cpu_start_is_approximate':'started_unix' not in result,
        'gpu_scope':'Entire desktop including browser and Blender','phases':{}}
for phase in sorted({r['phase'] for r in frames}):
    rows=[r for r in frames if r['phase']==phase]
    intervals=[];previous=0
    for row in frames:
        if row['phase']==phase:intervals.append((origin+previous,origin+row['seconds']))
        previous=row['seconds']
    def inside(t):return any(a<=t<=b for a,b in intervals)
    cc=[r['unreal_cpu_percent_of_machine'] for r in cpu if inside(started+r['seconds'])]
    rr=[r for r in resources if inside(r['time'])]
    count=sum(r['frames'] for r in rows)
    row={'sample_windows':len(rows),'observed_seconds':sum(b-a for a,b in intervals),
         'fps_from_frame_intervals':1000*count/sum(r['frame_interval_mean_ms']*r['frames'] for r in rows),
         'frames_over_50ms_percent':100*sum(r['frames_over_50ms'] for r in rows)/count,
         'working_set_mib_mean':mean(r['process_working_set_mb'] for r in rows),
         'working_set_mib_max':max(r['process_working_set_mb'] for r in rows),
         'working_set_mib_first':rows[0]['process_working_set_mb'],'working_set_mib_last':rows[-1]['process_working_set_mb']}
    if cc:row.update(cpu_percent_mean=mean(cc),cpu_percent_peak=max(cc),cpu_samples=len(cc))
    for key in ('system_ram_used_percent','system_ram_used_mib','gpu_percent','gpu_used_mib'):
        values=[r[key] for r in rr if key in r]
        if values:row[key+'_mean']=mean(values);row[key+'_max']=max(values)
    report['phases'][phase]=row
assert report['phases'] and all(x['working_set_mib_max']>0 for x in report['phases'].values())
path=folder/(label+'-summary.json');path.write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print(json.dumps(report,ensure_ascii=False))

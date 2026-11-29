"""Measure original-habitat motion and articulated poses from profiling; never move a creature."""
import json
import math
import sys
from collections import defaultdict
from pathlib import Path
import torch

torch.set_num_threads(2)
assert torch.cuda.is_available()
path=Path(sys.argv[1])
frames=[json.loads(s) for s in path.read_text(encoding='utf-8-sig').splitlines()]
actors=defaultdict(list)
close=[]
for frame in frames:
    if frame['phase']!='play':continue
    hunters=frame.get('hunters',[])
    for hunter in hunters:actors[hunter['actor']].append(dict(hunter,seconds=frame['seconds']))
    for i,a in enumerate(hunters):
        for b in hunters[:i]:
            gap=math.dist(a['position'][:2],b['position'][:2])
            if gap<300 and abs(a['position'][2]-b['position'][2])<300:close.append(dict(seconds=frame['seconds'],a=a['actor'],b=b['actor'],gap_cm=gap))
assert actors,'No fresh creature telemetry'
results=[];failures=[];warnings=[]
for actor,rows in sorted(actors.items()):
    if len(rows)<3:
        warnings.append(dict(actor=actor,reason='insufficient observations'));continue
    pose=torch.tensor([r['pose'] for r in rows],device='cuda',dtype=torch.float32)
    finite=bool(torch.isfinite(pose).all())
    distances=torch.cdist(pose,pose)
    changes=(distances[1:]-distances[:-1]).abs().amax(dim=(1,2))
    travel=sum(math.dist(a['position'][:2],b['position'][:2]) for a,b in zip(rows,rows[1:]))
    moving=[i for i in range(len(rows)-1) if rows[i].get('recently_rendered',False) and rows[i+1].get('recently_rendered',False) and rows[i]['locomotion'] and rows[i+1]['locomotion'] and rows[i]['clip']==rows[i+1]['clip']]
    frozen=sum(float(changes[i])<.005 for i in moving)
    visible=all(r['visible'] for r in rows)
    issues=[]
    if not finite or not visible:issues.append('invalid or hidden body')
    if len(moving)>=3 and frozen>len(moving)*.7:issues.append('mostly frozen locomotion articulation')
    duration=rows[-1]['seconds']-rows[0]['seconds']
    active=any(r.get('nearby_simulation',False) for r in rows)
    if duration>=30 and travel<25 and active and not rows[0]['stationary_species']:warnings.append(dict(actor=actor,reason='stationary nearby non-ambush creature; inspect original habitat clearance'))
    row=dict(actor=actor,mesh=rows[0]['mesh'],samples=len(rows),seconds=duration,travel_m=travel/100,
             locomotion_pairs=len(moving),frozen_locomotion_pairs=frozen,largest_articulation_change_cm=float(changes.max()),
             clips=sorted({r['clip'] for r in rows}),first_position=rows[0]['position'],last_position=rows[-1]['position'],issues=issues)
    results.append(row)
    if issues:failures.append(row)
report=dict(ok=not failures and not close,actors=len(actors),results=results,failures=failures,
            close_pairs_under_3m=close,warnings=warnings,scope='Original habitats, normal AI, five-second snapshots; not continuous collision proof')
out=path.with_name(path.stem+'-patrol.json');out.write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print(json.dumps(dict(ok=report['ok'],actors=len(actors),failures=failures,warnings=warnings,close_pairs=len(close)),ensure_ascii=False))
raise SystemExit(0 if report['ok'] else 1)

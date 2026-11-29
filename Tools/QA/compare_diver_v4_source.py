"""Compare source and reloaded engine articulation on CUDA; world axes cancel in distances."""
import json
from pathlib import Path
import torch

torch.set_num_threads(2)
folder=Path(__file__).resolve().parents[2]/'Saved/Automation/Review/DiverV4'
source=json.loads((folder/'blender-source-poses.json').read_text())
engine=json.loads((folder/'unreal-poses.json').read_text())
assert torch.cuda.is_available() and len(engine)==8
rows=[]
for name,clip in engine.items():
    original=source[name]
    assert set(clip['bones'])==set(original['bones']) and len(clip['frames'])==len(original['frames']),name
    indices=[original['bones'].index(b) for b in clip['bones']]
    a=torch.tensor(original['frames'],device='cuda',dtype=torch.float32)[:,indices]
    b=torch.tensor(clip['frames'],device='cuda',dtype=torch.float32)
    da,db=torch.cdist(a,a),torch.cdist(b,b)
    ratio=float(db.sum()/da.sum())
    error=float((da-db).abs().max())
    rows.append(dict(clip=name,frames=len(a),bones=len(indices),scale=ratio,maximum_error_cm=error,
                     ok=abs(ratio-1)<.02 and error<2))
result=dict(ok=all(r['ok'] for r in rows),device=torch.cuda.get_device_name(0),clips=rows)
(folder/'source-comparison.json').write_text(json.dumps(result,indent=2),encoding='utf-8')
print(json.dumps(result))
assert result['ok'], 'Source/engine articulation mismatch'

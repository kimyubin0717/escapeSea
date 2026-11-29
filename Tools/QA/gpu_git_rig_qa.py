"""GitHub 원본 리깅 FBX 검사(CUDA). 입력: ~/SeaQA20261128_Resume/GitRigQA/{git,rev}_SK_*.npz/json (블렌더 헤드리스 덤프)
액션별 변형: 간선 길이 늘어남/줄어듦, 정점 튐(프레임 간 이동), 반복 동작 이음매. 원본 vs _Reviewed 휴식 형상 크기 비교.
실행: C:/Users/pkt10/venvs/cuda/Scripts/python.exe Tools/QA/gpu_git_rig_qa.py
"""
import json, numpy as np, torch
from pathlib import Path
d = Path.home() / 'SeaQA20261128_Resume' / 'GitRigQA'
dev = 'cuda'
report = {}
for js in sorted(d.glob('git_*.json')):
    info = json.loads(js.read_text(encoding='utf-8')); name = js.stem[4:]
    z = np.load(js.with_suffix('.npz'))
    rest = torch.tensor(z['rest'], device=dev); e = torch.tensor(z['edges'], device=dev).long()
    L0 = (rest[e[:, 0]] - rest[e[:, 1]]).norm(dim=1).clamp_min(1e-6)
    size = (rest.max(0).values - rest.min(0).values).max().item()
    acts = {}
    for k in z.files:
        if not k.startswith('A_'): continue
        F = torch.tensor(z[k], device=dev)  # frames x V x 3
        L = (F[:, e[:, 0]] - F[:, e[:, 1]]).norm(dim=2) / L0
        stretch = L.max().item(); squash = L.min().item()
        bad = ((L > 2) | (L < .4)).any(0).float().mean().item()  # 간선 비율
        step = (F[1:] - F[:-1]).norm(dim=2).max().item() / size if len(F) > 1 else 0
        seam = (F[-1] - F[0]).norm(dim=1).max().item() / size
        acts[k[2:]] = {'stretch': round(stretch, 2), 'squash': round(squash, 2), 'bad_edge_pct': round(bad * 100, 3),
                       'max_step_rel': round(step, 3), 'seam_rel': round(seam, 4)}
    row = {'extent_m': [round(x, 3) for x in info['world_extent_m']], 'arm_scale': info['arm_scale'], 'bones': info['bones'],
           'root': info['root'], 'verts': info['verts'], 'unweighted': info['unweighted'], 'over4': info['over4'],
           'bad_weight_sum': info['bad_sum'], 'actions': acts}
    rv = d / ('rev_' + name + '_Reviewed.json')
    if rv.exists():
        ri = json.loads(rv.read_text(encoding='utf-8')); rz = np.load(rv.with_suffix('.npz'))
        r = torch.tensor(rz['rest'], device=dev)
        row['reviewed'] = {'extent_m': [round(x, 3) for x in ri['world_extent_m']], 'verts': ri['verts'], 'bones': ri['bones'],
                           'unweighted': ri['unweighted'], 'over4': ri['over4'],
                           'extent_ratio': round(((r.max(0).values - r.min(0).values).max() / size).item(), 4)}
    report[name] = row
    flags = [a for a, v in acts.items() if v['stretch'] > 2 or v['squash'] < .4 or v['bad_edge_pct'] > .5]
    print(f"{name}: 크기 {row['extent_m']}m 뼈 {row['bones']} 무가중 {row['unweighted']} 4초과 {row['over4']} 이상동작 {flags}",
          ('| Reviewed 크기비 %s 정점 %d' % (row['reviewed']['extent_ratio'], row['reviewed']['verts'])) if 'reviewed' in row else '')
(d / 'gpu_git_rig_qa.json').write_text(json.dumps(report, ensure_ascii=False, indent=1), encoding='utf-8')
print('GPU', torch.cuda.get_device_name(0))

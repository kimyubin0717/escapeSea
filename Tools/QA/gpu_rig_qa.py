"""GPU(CUDA) 리깅·애니메이션 검사: export_anim_poses.py가 내보낸 모든 프레임·뼈 위치를 GPU에서 한 번에 검사한다.
실행: C:/Users/pkt10/venvs/cuda/Scripts/python.exe Tools/QA/gpu_rig_qa.py
항목(크기 = 기준 자세 경계 대각선 대비 비율):
- stretch: 부모-자식 뼈 길이가 기준 자세에서 몇 % 늘고 줄었는가 (정상 리그는 거의 0)
- offset: 전체 뼈 평균 위치가 기준 자세에서 얼마나 떨어졌는가 (클립 전체가 땅속·공중으로 밀림)
- sink: 가장 낮은 뼈가 기준 자세 최저점보다 얼마나 아래로 내려가는가
- pop: 한 프레임 사이 최대 이동이 그 클립의 보통(중앙값) 이동의 몇 배인가 (튐)
- seam: 반복 클립의 마지막·첫 프레임 차이 (반복 이음매 끊김)
"""
import json
from pathlib import Path
import torch

d = Path.home() / 'SeaQA20261128_Resume' / 'RigQA'
data = json.loads((d / 'anim_poses.json').read_text())
dev = torch.device('cuda')
LOOP_WORDS = ('Swim', 'Idle', 'Search', 'Walk', 'Hidden', 'Loop', 'StandIdle')
rows = []
for path, c in data.items():
    X = torch.tensor(c['frames'], device=dev, dtype=torch.float32)          # F×B×3
    R = torch.tensor(c['ref'], device=dev, dtype=torch.float32)             # B×3
    size = float((R.max(0).values - R.min(0).values).norm().clamp(min=1e-3))
    idx = {b: i for i, b in enumerate(c['bones'])}
    pairs = [(i, idx[p]) for i, p in enumerate(c['parents']) if p in idx and p != c['bones'][i]]
    stretch = 0.0
    if pairs:
        ci = torch.tensor([a for a, _ in pairs], device=dev); pi = torch.tensor([b for _, b in pairs], device=dev)
        ref_len = (R[ci] - R[pi]).norm(dim=1); ok = ref_len > size * .01
        if ok.any():
            cur = (X[:, ci] - X[:, pi]).norm(dim=2)
            stretch = float(((cur[:, ok] / ref_len[ok]) - 1).abs().max())
    offset = float((X.mean((0, 1)) - R.mean(0)).norm() / size)
    sink = float(((R[:, 2].min() - X[:, :, 2].min()) / size).clamp(min=0))
    step = (X[1:] - X[:-1]).norm(dim=2).max(1).values if X.shape[0] > 1 else torch.zeros(1, device=dev)
    pop = float(step.max() / step.median().clamp(min=size * 1e-4)) if step.numel() > 2 else 0.0
    name = path.rsplit('.', 1)[-1]
    loop = any(w in name for w in LOOP_WORDS)
    seam = float((X[-1] - X[0]).norm(dim=1).max() / size) if loop else 0.0
    bad = []
    if stretch > .05: bad.append(f'뼈 길이 {stretch*100:.0f}% 변형')
    if offset > .25: bad.append(f'전체 위치 {offset*100:.0f}% 이탈')
    if sink > .15: bad.append(f'바닥 아래로 {sink*100:.0f}% 내려감')
    if pop > 8: bad.append(f'프레임 튐 ×{pop:.0f}')
    if seam > .05: bad.append(f'반복 이음매 {seam*100:.0f}% 끊김')
    rows.append({'kind': c['kind'], 'clip': name, 'frames': int(X.shape[0]), 'bones': int(X.shape[1]), 'size_cm': round(size, 2),
                 'stretch': round(stretch, 4), 'offset': round(offset, 4), 'sink': round(sink, 4), 'pop': round(pop, 1), 'seam': round(seam, 4),
                 'parents_known': len(pairs), 'problems': bad})
rows.sort(key=lambda r: (-len(r['problems']), r['kind'], r['clip']))
report = {'device': torch.cuda.get_device_name(0), 'clips': len(rows), 'with_problems': sum(1 for r in rows if r['problems']), 'rows': rows}
(d / 'gpu_rig_qa.json').write_text(json.dumps(report, ensure_ascii=False, indent=1), encoding='utf-8')
for r in rows:
    print(f"{r['kind']:11s} {r['clip'][-28:]:28s} 크기{r['size_cm']:>8.1f}cm 뼈{r['bones']:>3d}(부모{r['parents_known']:>2d}) 늘음{r['stretch']*100:6.1f}% 이탈{r['offset']*100:6.1f}% 침하{r['sink']*100:5.1f}% 튐×{r['pop']:5.1f} 이음매{r['seam']*100:5.1f}%  {' / '.join(r['problems'])}")
print(json.dumps({k: report[k] for k in ('device', 'clips', 'with_problems')}, ensure_ascii=False))

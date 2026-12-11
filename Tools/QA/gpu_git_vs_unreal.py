"""GitHub 원본(블렌더 덤프) vs 언리얼 적용 애니메이션 비교(CUDA).
축 변환과 무관하게 뼈 사이 거리 행렬(cm)을 프레임마다 비교: 단위 오류, 다른 버전 클립, 깨진 뼈를 잡는다.
입력: GitRigQA/bones_SK_*.json, RigQA/anim_poses.json  출력: GitRigQA/git_vs_unreal.json
"""
import json, re, sys, torch
from pathlib import Path
root = Path.home() / 'SeaQA20261128_Resume'
ue = json.loads((root / 'RigQA/anim_poses.json').read_text())
def D(x):  # frames x B x 3 → frames x B x B
    return torch.cdist(x, x)
out = {}
src = Path(sys.argv[1]) if len(sys.argv) > 1 else root / 'GitRigQA'  # 원본 뼈 덤프 폴더
for f in sorted(src.glob('bones_SK_*.json')):
    g = json.loads(f.read_text()); sp = f.stem[9:]
    for name, rows in g['actions'].items():
        hits = [(p, c) for p, c in ue.items() if re.search(r'_' + re.escape(name) + r'$', p.split('.')[-1])]
        for path, c in hits:
            common = [b for b in g['bones'] if b in c['bones']]
            gi = [g['bones'].index(b) for b in common]; ui = [c['bones'].index(b) for b in common]
            G = torch.tensor(rows, device='cuda')[:, gi]; U = torch.tensor(c['frames'], device='cuda')[:, ui]
            # 같은 정규화 시간으로 언리얼 프레임 맞추기
            t = torch.linspace(0, len(U) - 1, len(G), device='cuda').round().long()
            dg, du = D(G), D(U[t])
            size = dg.max().item()
            scale = (du.sum() / dg.sum()).item()
            err = (dg - du / scale).abs()  # 크기 차이를 뺀 동작 자체 오차(cm, 원본 기준)
            refg, refu = D(torch.tensor(g['ref'], device='cuda')[gi][None]), D(torch.tensor(c['ref'], device='cuda')[ui][None])
            out['/'.join(path.split('.')[0].split('/')[-2:])] = {
                'species': sp, 'clip': name, 'git_frames': len(G), 'ue_frames': len(U), 'bones_common': len(common),
                'size_cm': round(size, 1), 'scale_ue_over_git': round(scale, 4),
                'ref_scale': round((refu.sum() / refg.sum()).item(), 4),
                'max_err_cm': round(err.max().item(), 2), 'mean_err_pct': round((err.mean() / size * 100).item(), 3)}
for k, v in out.items():
    flag = '' if abs(v['scale_ue_over_git'] - 1) < .02 and v['mean_err_pct'] < 1 and v['git_frames'] == v['ue_frames'] else '  <<< 불일치'
    print(f"{k[-40:]:40} 프레임 git {v['git_frames']:3} ue {v['ue_frames']:3}  크기비 {v['scale_ue_over_git']:8}  기준자세비 {v['ref_scale']:8}  평균오차 {v['mean_err_pct']:7}%  최대 {v['max_err_cm']}cm{flag}")
(src / 'git_vs_unreal.json').write_text(json.dumps(out, indent=1))

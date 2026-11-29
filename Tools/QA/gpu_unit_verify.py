"""GPU(CUDA) 단위 수정 검증: fix_monster_units.py가 남긴 before/after 뼈 포즈를 비교한다.
통과 조건(종·애니메이션·뼈·프레임 전부): 이동값 after = before × 100 (상대 오차 < 1e-3, 1cm 미만 값은 절대 오차 < 0.05),
회전 쿼터니언 동일(|dot| > 0.9999), 메시 경계 ×100(±1%).
실행: C:/Users/pkt10/venvs/cuda/Scripts/python.exe Tools/QA/gpu_unit_verify.py
"""
import json
from pathlib import Path
import torch

d = Path.home() / 'SeaQA20261128_Resume' / 'MonsterUnits'
before, after = (json.loads((d / f).read_text()) for f in ('pose_before.json', 'pose_after.json'))

# [AI: ChatGPT] 시작 - 모든 축의 계층 합성으로 실제 뼈 위치 비교
def world_pose(clip,dev):
    bones=len(clip['bones']);local=torch.tensor(clip['rows'],device=dev,dtype=torch.float64).reshape(-1,bones,10)
    pos=[];rot=[];scale=[]
    for i,parent in enumerate(clip['parents']):
        p,q,s=local[:,i,:3],local[:,i,3:7],local[:,i,7:10]
        if parent>=0:
            assert parent<i,'Bone hierarchy is not parent-first'
            pq=rot[parent];v=scale[parent]*p
            uv=torch.linalg.cross(pq[:,:3],v,dim=1)
            p=pos[parent]+v+2*(pq[:,3:4]*uv+torch.linalg.cross(pq[:,:3],uv,dim=1))
            q=torch.cat([pq[:,3:4]*q[:,:3]+q[:,3:4]*pq[:,:3]+torch.linalg.cross(pq[:,:3],q[:,:3],dim=1),pq[:,3:4]*q[:,3:4]-(pq[:,:3]*q[:,:3]).sum(1,keepdim=True)],1)
            s=scale[parent]*s
        pos.append(p);rot.append(q);scale.append(s)
    return torch.stack(pos,1).reshape(-1,3),torch.stack(rot,1).reshape(-1,4)
# [AI] 끝
dev = torch.device('cuda'); report = {'device': torch.cuda.get_device_name(0), 'species': {}}
ok_all = True
for s, b in before.items():
    a = after[s]; res = {'extent_ratio': [round(x / max(y, 1e-6), 3) for x, y in zip(a['extent'], b['extent'])], 'anims': {}}
    ok = all(abs(r - 100) < 1 for r in res['extent_ratio'])
    for name, pb in b['anims'].items():
        pa = a['anims'].get(name)
        if not pa or pa['bones'] != pb['bones'] or pa['frames'] != pb['frames'] or pa['parents']!=pb['parents']:
            res['anims'][name] = 'missing or track mismatch'; ok = False; continue
        bp,bq=world_pose(pb,dev);ap,aq=world_pose(pa,dev)
        exp = bp * 100; err = (ap - exp).abs()
        trans_ok = torch.where(exp.abs() > 1, err / exp.abs() < 1e-3, err < .05).all()
        dot = (torch.nn.functional.normalize(aq,dim=1)*torch.nn.functional.normalize(bq,dim=1)).sum(1).abs()
        rot_ok = (dot > .9999).all()
        res['anims'][name] = {'samples': int(bp.shape[0]), 'max_trans_rel_err': float((err / exp.abs().clamp(min=1)).max()),
                              'min_rot_dot': float(dot.min()), 'ok': bool(trans_ok and rot_ok)}
        ok = ok and bool(trans_ok and rot_ok)
    res['ok'] = ok; ok_all = ok_all and ok; report['species'][s] = res
report['ok'] = ok_all
(d / 'gpu_unit_verify.json').write_text(json.dumps(report, ensure_ascii=False, indent=1), encoding='utf-8')
print(json.dumps(report, ensure_ascii=False))
raise SystemExit(0 if ok_all else 1)

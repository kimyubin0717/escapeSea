# [AI: ChatGPT] 시작 - 실제 줍기·몬스터 뼈 기록 CUDA 재검수
import json,sys
from pathlib import Path
import torch

torch.set_num_threads(2)
folder=Path(sys.argv[1]) if len(sys.argv)>1 else Path(__file__).resolve().parents[2]/'Saved/Automation/Review/RigRecheck'
data=json.loads((folder/'runtime.json').read_text(encoding='utf-8'))
assert torch.cuda.is_available()
results=[];failures=[]
for stage in sorted({s['stage'] for s in data['samples']}):
    samples=[s for s in data['samples'] if s['stage']==stage]
    is_diver=samples[0].get('diver',stage<2)
    assert len(samples)>=10,(stage,len(samples))
    world=torch.tensor([s['bones'] for s in samples],device='cuda',dtype=torch.float32)
    pose=torch.tensor([s['pose'] for s in samples],device='cuda',dtype=torch.float32)
    actors=torch.tensor([s['actor'] for s in samples],device='cuda',dtype=torch.float32)
    times=torch.tensor([s.get('sample_time',s['t']) for s in samples],device='cuda',dtype=torch.float32)
    names=samples[0]['names'];parents=samples[0]['parents'];lookup={b:i for i,b in enumerate(names)}
    finite=bool(torch.isfinite(world).all() and torch.isfinite(pose).all())
    visible=all(s['visible'] for s in samples)
    size=float((pose[0].max(0).values-pose[0].min(0).values).norm().clamp(min=1e-6))
    pairs=[(i,lookup[p]) for i,p in enumerate(parents) if p in lookup and parents[lookup[p]] in lookup]
    stretch=0.
    if pairs:
        child,parent=zip(*pairs)
        lengths=(pose[:,list(child)]-pose[:,list(parent)]).norm(dim=2)
        median=lengths.median(0).values;valid=median>size*.002
        if valid.any():stretch=float((lengths[:,valid]/median[valid]-1).abs().max())
    speed=float(((actors[1:]-actors[:-1]).norm(dim=1)/(times[1:]-times[:-1]).clamp(min=.001)).max())
    jump=float((pose[1:]-pose[:-1]).norm(dim=2).max()/size)
    row={'stage':stage,'mesh':samples[0]['mesh'],'samples':len(samples),'finite':finite,'visible':visible,'bone_length_max_change':round(stretch,4),'max_actor_speed_cm_s':round(speed,1),'max_pose_step_body_ratio':round(jump,4),'clips':sorted({s['clip'] for s in samples})}
    flags=[]
    if 'expected_clip' in samples[0]:
        settled=[s for s in samples if s['t']>.7]
        def expected(s):
            allowed={s['expected_clip']}
            if s.get('allow_turns'):
                prefix=s['expected_clip'].split('_DV_')[0]+'_DV_'
                if stage in (1,2):
                    key='SwimFastTurn' if stage==2 else 'SwimTurn'
                    allowed.update(prefix+key+side for side in ('L','R'))
                if stage>=4:allowed.update(prefix+key for key in ('SwimIdle','TurnL','TurnR'))
            return s['clip'] in allowed and s['rig_matches']
        if not settled or any(not expected(s) for s in settled):flags.append('wrong locomotion clip or skeleton')
        if stage in (1,2) and speed<20:flags.append('diver swim fixture did not move')
    # Pairwise bone distances remove whole-body translation and rotation: the body must articulate.
    locomotion=[i for i in range(len(samples)-1) if samples[i].get('locomotion') and samples[i+1].get('locomotion') and samples[i]['clip']==samples[i+1]['clip']]
    if locomotion:
        distances=torch.cdist(pose,pose)
        shape_delta=(distances[1:]-distances[:-1]).abs().amax(dim=(1,2))/size
        progress=sum(abs(samples[i+1].get('anim_time',0)-samples[i].get('anim_time',0))>1e-5 for i in locomotion)
        frozen=sum(float(shape_delta[i])<1e-4 for i in locomotion)
        row.update(locomotion_pairs=len(locomotion),animation_advancing_pairs=progress,frozen_shape_pairs=frozen,max_articulation_ratio=round(float(shape_delta[locomotion].max()),6))
        if len(locomotion)>=5 and (progress<len(locomotion)*.5 or frozen>len(locomotion)*.7):flags.append('locomotion clock or articulated pose is mostly frozen')
    if not finite:flags.append('nonfinite bones')
    if row['mesh']=='SK_GiantIsopod' and speed<5:flags.append('road walk fixture did not move')
    if not is_diver and row['mesh']!='SK_BobbitWorm' and len(locomotion)<5:flags.append('insufficient locomotion coverage')
    if not visible:flags.append('hidden mesh or actor')
    if any(s.get('body_overlaps_world',False) for s in samples):flags.append('body overlaps cave geometry')
    if stretch>.2:flags.append('bone length changes over 20%')
    if not is_diver and speed>2000:flags.append('actor position jump over 20m/s')
    if is_diver:
        pelvis=world[:,lookup['pelvis'],2]-torch.tensor([s['floor'] for s in samples],device='cuda',dtype=torch.float32)
        torso=(world[:,lookup['head']]-world[:,lookup['pelvis']]).norm(dim=1)
        row['pelvis_floor_cm']=[round(float(pelvis.min()),2),round(float(pelvis.max()),2)]
        row['torso_cm']=[round(float(torso.min()),2),round(float(torso.max()),2)]
        feet=world[:,[lookup[n] for n in ('foot_l','foot_r','ball_l','ball_r')],2]-torch.tensor([s['floor'] for s in samples],device='cuda',dtype=torch.float32)[:,None]
        row['lowest_foot_cm']=round(float(feet.min()),3)
        if data.get('expected_pickups')==3 and feet.min()<-1:flags.append('feet penetrate the floor')
        if pelvis.min()<-20 or pelvis.max()>(600 if 'expected_clip' in samples[0] and stage>=4 else 300):flags.append('diver sinks or leaves body height range')
        if torso.min()<30 or torso.max()>250:flags.append('diver torso loses visible body scale')
    row['flags']=flags
    if flags:failures.append({'stage':stage,'flags':flags})
    results.append(row)
if any(s.get('allow_turns') for s in data['samples']):
    seen={s['clip'].split('_DV_')[-1] for s in data['samples']}
    missing=set(('TurnL','TurnR','SwimTurnL','SwimTurnR','SwimFastTurnL','SwimFastTurnR','Pickup'))-seen
    if missing:failures.append({'missing_v4_clips':sorted(missing)})
report={'device':torch.cuda.get_device_name(0),'runtime_failures':data['failures'],'pickups':data['pickups'],'monster_meshes':data['monster_meshes'],'results':results,'failures':failures}
report['ok']=not failures and data['failures']==0 and data['pickups']==data.get('expected_pickups',2)
(folder/'cuda_report.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print(json.dumps(report,ensure_ascii=False))
raise SystemExit(0 if report['ok'] else 1)
# [AI] 끝


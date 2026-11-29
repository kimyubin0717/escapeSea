# [AI: ChatGPT] 시작 - 기존 잠수부 서기·줍기 애니메이션 복구
"""Repair only two flat imported animation assets on the existing Unreal skeleton."""
import math
import shutil
from pathlib import Path
import unreal as u

project=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
backup=project/'Saved/Automation/Review/ActionsBefore';backup.mkdir(parents=True,exist_ok=True)
folder='/Game/IntegratedCity/Player/Actions/'
skeleton=u.load_asset('/Game/IntegratedCity/Player/Meshes/SK_Diver_Skeleton')
pose=u.AnimPoseExtensions.get_reference_pose(skeleton)
names=u.AnimPoseExtensions.get_bone_names(pose)
local={str(n):u.AnimPoseExtensions.get_bone_pose(pose,n,u.AnimPoseSpaces.LOCAL) for n in names}
world={str(n):u.AnimPoseExtensions.get_bone_pose(pose,n,u.AnimPoseSpaces.WORLD) for n in names}
def quat(q):return (q.x,q.y,q.z,q.w)
def mul(a,b):
    x,y,z,w=a;X,Y,Z,W=b
    return (w*X+x*W+y*Z-z*Y,w*Y-x*Z+y*W+z*X,w*Z+x*Y-y*X+z*W,w*W-x*X-y*Y-z*Z)
def inv(q):return (-q[0],-q[1],-q[2],q[3])
def axis(v,angle):
    size=math.sqrt(sum(x*x for x in v))
    if size<1e-8:return (0,0,0,1)
    s=math.sin(angle/2)/size
    return (v[0]*s,v[1]*s,v[2]*s,math.cos(angle/2))
def vec(v):return (v.x,v.y,v.z)
def rotate(q,v):return mul(mul(q,(*v,0)),inv(q))[:3]
def down_arm(bone):
    child=bone.replace('upperarm','lowerarm');a=vec(world[bone].translation);b=vec(world[child].translation)
    d=tuple(B-A for A,B in zip(a,b));size=math.sqrt(sum(x*x for x in d));d=tuple(x/size for x in d)
    return axis((-d[1],d[0],0),min(math.acos(max(-1,min(1,-d[2]))),math.radians(77)))
for name,frames in [('DV_StandIdle',90),('DV_GroundPickup',47)]:
    file=project/'Content/IntegratedCity/Player/Actions'/(name+'.uasset')
    if not (backup/file.name).exists():shutil.copy2(file,backup/file.name)
    anim=u.load_asset(folder+name);controller=anim.get_editor_property('controller')
    controller.open_bracket('Restore ground action on existing skeleton',False)
    controller.set_frame_rate(u.FrameRate(30,1),False)
    controller.set_number_of_frames(u.FrameNumber(frames),False)
    for bone,rest in local.items():
        positions=[];rotations=[];scales=[]
        for f in range(frames+1):
            t=f/30;q=0
            if name=='DV_GroundPickup':
                keys=[(0,0),(.17,.15),(.57,1),(.77,1),(1.17,.4),(47/30,0)]
                for (a,x),(b,y) in zip(keys,keys[1:]):
                    if a<=t<=b:
                        s=(t-a)/(b-a);q=x+(y-x)*s*s*(3-2*s);break
            delta=(0,0,0,1)
            if bone.startswith('upperarm_'):delta=mul(axis((0,1,0),math.radians(-25*q)),down_arm(bone))
            elif bone.startswith('lowerarm_'):delta=axis((0,1,0),math.radians(-12-20*q))
            elif bone=='spine_01':delta=axis((0,1,0),math.radians(30*q+math.sin(f*math.tau/frames)*.8))
            elif bone=='spine_02':delta=axis((0,1,0),math.radians(8*q))
            elif bone.startswith('thigh_'):delta=axis((1,0,0),math.radians(45*q))
            elif bone.startswith('calf_'):delta=axis((1,0,0),math.radians(-90*q))
            elif bone.startswith('foot_'):delta=axis((1,0,0),math.radians(45*q))
            wr=quat(world[bone].rotation);r=mul(quat(rest.rotation),mul(mul(inv(wr),delta),wr))
            p=vec(rest.translation)
            if bone=='pelvis':
                # 블렌더 원본과 같은 0.41m. 스켈레톤 단위(미터 0.95 / cm 95)를 골반 높이로 판별해 맞춘다.
                drop=.41*math.sqrt(sum(x*x for x in p))/.95  # 0.41m를 골반 로컬 단위로(로컬 길이 0.95→0.41, 95→41)
                parent=mul(wr,inv(quat(rest.rotation)));offset=rotate(inv(parent),(0,0,-drop*q));p=tuple(a+b for a,b in zip(p,offset))
            positions.append(u.Vector(*p));rotations.append(u.Quat(*r));scales.append(rest.scale3d)
        controller.add_bone_curve(bone,False)
        if not controller.set_bone_track_keys(bone,positions,rotations,scales,False):raise RuntimeError('Track write failed: '+bone)
    controller.close_bracket(False)
    if not u.EditorAssetLibrary.save_loaded_asset(anim,False):raise RuntimeError('Asset save failed: '+name)
    u.log('GROUND_ACTION_REPAIRED '+name)
# [AI] 끝

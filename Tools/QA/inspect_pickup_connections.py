"""Read the three active diver clips without modifying or saving any asset."""
import hashlib
import json
import math
from pathlib import Path
import unreal as u

root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
folder=root/'Saved/Automation/Review/PickupConnections'
folder.mkdir(parents=True,exist_ok=True)
mesh=u.load_asset('/Game/IntegratedCity/Player/Meshes/SK_Diver')
assert mesh
paths={
    'ground':'/Game/IntegratedCity/Player/Actions/DV_GroundPickup',
    'swimming':'/Game/IntegratedCity/Player/Meshes/SK_Diver_Anim_Armature_DV_Pickup',
    'standing':'/Game/IntegratedCity/Player/Actions/DV_StandIdle',
}
P=u.AnimPoseExtensions
options=u.AnimPoseEvaluationOptions()
options.evaluation_type=u.AnimDataEvalType.RAW
options.incorporate_root_motion_into_pose=False
options.optional_skeletal_mesh=mesh
def xyz(v):return [v.x,v.y,v.z]
def dot(a,b):return sum(x*y for x,y in zip(a,b))
def sub(a,b):return [x-y for x,y in zip(a,b)]
def norm(v):
    size=math.sqrt(dot(v,v))
    assert size>1e-8,v
    return [x/size for x in v]
report={'mesh':mesh.get_path_name(),'clips':{}}
for label,path in paths.items():
    clip=u.load_asset(path)
    assert clip,path
    skeleton=clip.get_editor_property('skeleton')
    assert skeleton==mesh.get_editor_property('skeleton'),path
    reference=P.get_reference_pose(skeleton)
    names=list(map(str,P.get_bone_names(reference)))
    def positions(pose):
        return {b:xyz(P.get_bone_pose(pose,b,u.AnimPoseSpaces.WORLD).translation) for b in names}
    rest=positions(reference)
    lateral=norm(sub(rest['thigh_l'],rest['thigh_r']))
    forward=norm(sub(rest['ball_l'],rest['foot_l']))
    count=u.AnimationLibrary.get_num_frames(clip)+1
    frames=[]
    for frame in range(count):
        pose=P.get_anim_pose_at_frame(clip,frame,options)
        world=positions(pose)
        knees={}
        for side in ('l','r'):
            hip,knee,ankle=(world[n+'_'+side] for n in ('thigh','calf','foot'))
            upper=norm(sub(knee,hip));lower=norm(sub(ankle,knee))
            flex=math.degrees(math.acos(max(-1,min(1,dot(upper,lower)))))
            leg=norm(sub(ankle,hip));offset=sub(knee,hip)
            bend=[v-dot(offset,leg)*d for v,d in zip(offset,leg)]
            knees[side]={'flex_degrees':flex,'bend_forward':dot(bend,forward),'bend_sideways':dot(bend,lateral)}
        frames.append({'frame':frame,'positions':world,'knees':knees})
    peak=max(frames,key=lambda f:sum(k['flex_degrees'] for k in f['knees'].values()))
    file=root/'Content'/(path.removeprefix('/Game/')+'.uasset')
    report['clips'][label]={'path':path,'skeleton':skeleton.get_path_name(),'sha256':hashlib.sha256(file.read_bytes()).hexdigest(),
        'frames':count,'length_seconds':clip.get_play_length(),'force_root_lock':clip.get_editor_property('force_root_lock'),
        'root_motion_root_lock':str(clip.get_editor_property('root_motion_root_lock')),'rest_positions':rest,
        'peak_knee_bend':{'frame':peak['frame'],'knees':peak['knees']},'poses':frames}
    u.log('PICKUP_CONNECTION '+label+' '+json.dumps(report['clips'][label]['peak_knee_bend']))
(folder/'current-clips.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
u.log('PICKUP_CONNECTION_CHECK PASS three clips use the active mesh skeleton; assets unchanged')

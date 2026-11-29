"""Correct only the six leg rotation tracks in the active ground pickup clip."""
import hashlib
import json
import math
import shutil
from pathlib import Path
import unreal as u

root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
folder=root/'Saved/Automation/Review/PickupConnections'
baseline=json.loads((folder/'current-clips.json').read_text(encoding='utf-8'))
entry=baseline['clips']['ground']
asset=root/'Content'/(entry['path'].removeprefix('/Game/')+'.uasset')
marker=folder/'knee-axis-applied.json'
assert not marker.exists(),'Already applied: inspect the saved result instead'
assert hashlib.sha256(asset.read_bytes()).hexdigest()==entry['sha256'],'Clip changed since inspection'
backup=folder/'DV_GroundPickup.before-knee-axis.uasset'
assert not backup.exists(),'Preserve the existing backup'
shutil.copy2(asset,backup)
clip=u.load_asset(entry['path'])
A=u.AnimationLibrary;P=u.AnimPoseExtensions
reference=P.get_reference_pose(clip.get_editor_property('skeleton'))
def quat(q):return (q.x,q.y,q.z,q.w)
def mul(a,b):
    x,y,z,w=a;X,Y,Z,W=b
    return (w*X+x*W+y*Z-z*Y,w*Y-x*Z+y*W+z*X,w*Z+x*Y-y*X+z*W,w*W-x*X-y*Y-z*Z)
def inv(q):return (-q[0],-q[1],-q[2],q[3])
count=A.get_num_frames(clip)+1
assert count==48
changed=[]
ctrl=clip.get_editor_property('controller')
ctrl.open_bracket(u.Text('Correct ground pickup sagittal knee bending'),True)
for side in ('l','r'):
    for part,degrees in (('thigh',45),('calf',-90),('foot',45)):
        bone=part+'_'+side
        rest=P.get_bone_pose(reference,bone,u.AnimPoseSpaces.LOCAL)
        world=P.get_bone_pose(reference,bone,u.AnimPoseSpaces.WORLD)
        keys=[A.get_bone_pose_for_frame(clip,bone,f,False) for f in range(count)]
        rotations=[]
        for f in range(count):
            time=f/30;q=0
            stops=[(0,0),(.17,.15),(.57,1),(.77,1),(1.17,.4),(47/30,0)]
            for (a,x),(b,y) in zip(stops,stops[1:]):
                if a<=time<=b:
                    t=(time-a)/(b-a);q=x+(y-x)*t*t*(3-2*t);break
            angle=math.radians(degrees*q)
            # Mesh forward is +Y; +X pitches the thighs forward rather than sideways.
            delta=(math.sin(angle/2),0,0,math.cos(angle/2))
            wr=quat(world.rotation)
            rotation=mul(quat(rest.rotation),mul(mul(inv(wr),delta),wr))
            rotations.append(u.Quat(*rotation))
        assert ctrl.set_bone_track_keys(bone,[k.translation for k in keys],rotations,[k.scale3d for k in keys],True),bone
        changed.append(bone)
ctrl.close_bracket(True)
options=u.AnimPoseEvaluationOptions()
options.evaluation_type=u.AnimDataEvalType.RAW
options.incorporate_root_motion_into_pose=False
options.optional_skeletal_mesh=u.load_asset(baseline['mesh'])
for frame in range(count):
    pose=P.get_anim_pose_at_frame(clip,frame,options)
    for side in ('l','r'):
        points=[P.get_bone_pose(pose,part+'_'+side,u.AnimPoseSpaces.WORLD).translation for part in ('thigh','calf','foot')]
        # The corrected leg stays in its forward plane at every sample.
        assert max(p.x for p in points)-min(p.x for p in points)<3.,(frame,side,points)
assert u.EditorAssetLibrary.save_loaded_asset(clip,False)
marker.write_text(json.dumps({'asset':entry['path'],'changed_tracks':changed,'frames':count,
    'before_sha256':entry['sha256'],'after_sha256':hashlib.sha256(asset.read_bytes()).hexdigest(),
    'backup':str(backup),'mesh_and_skeleton_unchanged':True},indent=2),encoding='utf-8')
u.log('PICKUP_AXIS_CHECK PASS six leg rotation tracks corrected; translations, scale and other clips preserved')

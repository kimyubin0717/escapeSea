import json
from pathlib import Path
import unreal as u

report={}
for name in ['AnimPoseExtensions','AnimPoseEvaluationOptions','AnimationLibrary','AnimationBlueprintLibrary']:
    cls=getattr(u,name,None)
    report[name]=str(cls.__doc__)[:600] if cls else None
    if cls:
        for member in dir(cls):
            if any(s in member for s in ['bone_pose','anim_pose','bone_names','bone_track','root_motion']):
                report[name+'.'+member]=str(getattr(cls,member).__doc__)[:1700]
root='/Game/IntegratedCity/Player/Meshes/SK_Diver_Anim_Armature_DV_'
for name in ['SwimIdle','Pickup','Hit','Repair_Start','Death']:
    clip=u.load_asset(root+name)
    report[name]={key:str(clip.get_editor_property(key)) for key in ['enable_root_motion','force_root_lock','root_motion_root_lock']}
    pose=u.AnimPoseExtensions.get_anim_pose_at_time(clip,0.4,u.AnimPoseEvaluationOptions())
    names=u.AnimPoseExtensions.get_bone_names(pose)
    report[name]['poses']={str(bone):str(u.AnimPoseExtensions.get_bone_pose(pose,bone)) for bone in names[:3]}
    report[name]['reference']={str(bone):str(u.AnimPoseExtensions.get_ref_bone_pose(pose,bone)) for bone in names[:3]}
(Path.home()/'SeaQA20261127/pose-api.json').write_text(json.dumps(report,indent=2))
u.SystemLibrary.quit_editor()

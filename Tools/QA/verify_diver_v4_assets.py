"""Reload and export only today's eight changed animation takes for source comparison."""
import json
from pathlib import Path
import unreal as u

folder=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'Automation/Review/DiverV4'
plan=json.loads((folder/'import-plan.json').read_text())
P=u.AnimPoseExtensions
options=u.AnimPoseEvaluationOptions()
# Preserve the clip's REF_POSE root lock, as the game's animation proxy does.
options.evaluation_type=u.AnimDataEvalType.RAW
options.incorporate_root_motion_into_pose=False
options.optional_skeletal_mesh=u.load_asset('/Game/IntegratedCity/Player/Meshes/SK_Diver')
assert options.optional_skeletal_mesh
out={}
for name,entry in plan['clips'].items():
    clip=u.load_asset(entry['target'])
    assert clip and clip.get_editor_property('skeleton').get_path_name()==plan['skeleton']
    frames=u.AnimationLibrary.get_num_frames(clip)+1
    assert frames==entry['frames']+1,(name,frames)
    ref=P.get_reference_pose(clip.get_editor_property('skeleton'))
    bones=list(map(str,P.get_bone_names(ref)))
    rows=[]
    for frame in range(frames):
        pose=P.get_anim_pose_at_frame(clip,frame,options)
        positions=[P.get_bone_pose(pose,bone,u.AnimPoseSpaces.WORLD).translation for bone in bones]
        rows.append([[v.x,v.y,v.z] for v in positions])
    out[name]=dict(bones=bones,frames=rows,path=entry['target'],evaluation_mesh=options.optional_skeletal_mesh.get_path_name(),
                   force_root_lock=clip.get_editor_property('force_root_lock'),root_motion_root_lock=str(clip.get_editor_property('root_motion_root_lock')))
(folder/'unreal-poses.json').write_text(json.dumps(out),encoding='utf-8')
u.log('DIVER_V4_CHECK PASS reloaded clips=%d' % len(out))

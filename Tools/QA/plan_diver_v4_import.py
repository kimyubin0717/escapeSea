"""Preview today's animation takes on the existing skeleton, without saving imported packages."""
import hashlib
import json
import re
import statistics
from pathlib import Path
import unreal as u

project=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
folder=project/'Saved/Automation/Review/DiverV4'
source=folder/'Incoming/SK_Diver.fbx'
lib=u.EditorAssetLibrary
skeleton=lib.load_asset('/Game/IntegratedCity/Player/Meshes/SK_Diver_Skeleton')
prefix='/Game/IntegratedCity/Player/Meshes/SK_Diver_Anim_Armature_'
reference=lib.load_asset(prefix+'DV_Swim')
assert skeleton and reference
u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0')
options=u.FbxImportUI();options.automated_import_should_detect_type=False
options.mesh_type_to_import=u.FBXImportType.FBXIT_ANIMATION
options.import_as_skeletal=True;options.import_mesh=False;options.import_animations=True
options.import_materials=False;options.import_textures=False;options.skeleton=skeleton
options.anim_sequence_import_data.set_editor_property('convert_scene',True)
options.anim_sequence_import_data.set_editor_property('convert_scene_unit',True)
options.anim_sequence_import_data.set_editor_property('import_uniform_scale',1.0)
task=u.AssetImportTask();task.filename=str(source);task.destination_path='/Game/IntegratedCity/_DiverV4Preview'
task.destination_name='SK_Diver';task.automated=True;task.replace_existing=False
task.factory=u.FbxFactory();task.options=options;task.save=False
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
clips={}
for path in lib.list_assets(task.destination_path,recursive=True,include_folder=False):
    asset=lib.load_asset(path)
    if isinstance(asset,u.AnimSequence):
        match=re.search(r'DV_[A-Za-z_]+$',asset.get_name())
        if match:clips[match.group(0)]=asset
assert len(clips)==21, list(clips)
A=u.AnimationLibrary
names=list(map(str,A.get_animation_track_names(reference)))
fresh=clips['DV_Swim']
ratios=[];scale_ratio={};rotation_error=[]
for bone in names:
    old=A.get_bone_pose_for_frame(reference,bone,0,False)
    new=A.get_bone_pose_for_frame(fresh,bone,0,False)
    if old.translation.length()>.0001 and new.translation.length()>.0001:
        ratios.append(old.translation.length()/new.translation.length())
    scale_ratio[bone]=[getattr(old.scale3d,k)/getattr(new.scale3d,k) for k in ('x','y','z')]
    rotation_error.append(1-abs(sum(getattr(old.rotation,k)*getattr(new.rotation,k) for k in ('x','y','z','w'))))
factor=statistics.median(ratios)
assert min(abs(factor-x) for x in (.01,1,100))<.001, factor
assert max(rotation_error)<.002, max(rotation_error)
changed=('DV_SwimIdle','DV_Pickup','DV_TurnL','DV_TurnR','DV_SwimTurnL','DV_SwimTurnR','DV_SwimFastTurnL','DV_SwimFastTurnR')
data={}
for name in changed:
    clip=clips[name]
    tracks=list(map(str,A.get_animation_track_names(clip)))
    assert set(tracks)==set(names), name
    frames=A.get_num_frames(clip)
    rows={}
    for bone in tracks:
        poses=[A.get_bone_pose_for_frame(clip,bone,f,False) for f in range(frames+1)]
        rows[bone]=dict(positions=[[getattr(t.translation,k)*factor for k in ('x','y','z')] for t in poses],
                        rotations=[[getattr(t.rotation,k) for k in ('x','y','z','w')] for t in poses],
                        scales=[[getattr(t.scale3d,k)*scale_ratio[bone][i] for i,k in enumerate(('x','y','z'))] for t in poses])
    file=project/'Content'/((prefix+name).removeprefix('/Game/')+'.uasset')
    data[name]=dict(frames=frames,tracks=rows,target=prefix+name,
                    before_sha256=hashlib.sha256(file.read_bytes()).hexdigest() if file.exists() else None)
report=dict(commit='1d2b00cc6ee7c05730e25bb08fdb52b7cb6651ce',translation_factor=factor,
            maximum_reference_rotation_error=max(rotation_error),source_sha256=hashlib.sha256(source.read_bytes()).hexdigest(),
            skeleton=skeleton.get_path_name(),clips=data)
(folder/'import-plan.json').write_text(json.dumps(report),encoding='utf-8')
u.log('DIVER_V4_CHECK PASS preview clips=%d changed=%d translation_factor=%g' % (len(clips),len(data),factor))

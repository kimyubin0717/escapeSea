"""Apply only the eight reviewed takes, preserving the player's geometry and existing asset identities."""
import hashlib
import json
import shutil
from pathlib import Path
import unreal as u

project=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
folder=project/'Saved/Automation/Review/DiverV4'
assert not (folder/'applied.json').exists(),'Already applied; verify instead'
plan=json.loads((folder/'import-plan.json').read_text())
incoming=folder/'Incoming/SK_Diver.fbx'
assert hashlib.sha256(incoming.read_bytes()).hexdigest()==plan['source_sha256']
source=project/'Source/SourceArt/IntegratedCity/Player/Updates20261128'
source.mkdir(parents=True,exist_ok=True)
for name in ('SK_Diver.fbx','Diver.blend'):shutil.copy2(folder/'Incoming'/name,source/name)
lib=u.EditorAssetLibrary
backup=folder/'Before'
written=[]
for name,entry in plan['clips'].items():
    path=entry['target'];file=project/'Content'/(path.removeprefix('/Game/')+'.uasset')
    if entry['before_sha256']:
        assert hashlib.sha256(file.read_bytes()).hexdigest()==entry['before_sha256'],name
        target=backup/file.relative_to(project)
        target.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(file,target)
        clip=lib.load_asset(path)
    else:
        assert not lib.does_asset_exist(path),path
        clip=lib.duplicate_asset('/Game/IntegratedCity/Player/Meshes/SK_Diver_Anim_Armature_DV_Swim',path)
    assert clip and clip.get_editor_property('skeleton').get_path_name()==plan['skeleton']
    ctrl=clip.get_editor_property('controller')
    ctrl.open_bracket('Apply reviewed GitHub diver v4 take',False)
    ctrl.set_frame_rate(u.FrameRate(24,1),False)
    ctrl.set_number_of_frames(u.FrameNumber(entry['frames']),False)
    for bone,track in entry['tracks'].items():
        ctrl.add_bone_curve(bone,False)
        assert ctrl.set_bone_track_keys(bone,[u.Vector(*v) for v in track['positions']],
                    [u.Quat(*v) for v in track['rotations']],[u.Vector(*v) for v in track['scales']],False),(name,bone)
    ctrl.close_bracket(False)
    info=clip.get_editor_property('asset_import_data')
    if hasattr(info,'scripted_add_filename'):info.scripted_add_filename(str(source/'SK_Diver.fbx'),0,'GitHub diver v4')
    assert lib.save_loaded_asset(clip,False),name
    written.append(dict(name=name,path=path,frames=entry['frames']+1))
(folder/'applied.json').write_text(json.dumps(dict(commit=plan['commit'],translation_factor=plan['translation_factor'],clips=written),indent=2),encoding='utf-8')
u.log('DIVER_V4_CHECK PASS applied animation takes=%d; mesh and skeleton preserved' % len(written))

"""Match action root locking to the working swimming clips; preserve animation keys."""
import json
from pathlib import Path
import shutil
import unreal as u

project=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
record=Path.home()/'SeaQA20261127/BeforeActionScaleFix'
record.mkdir(exist_ok=True)
root='/Game/IntegratedCity/Player/Meshes/SK_Diver_Anim_Armature_DV_'
reference=u.load_asset(root+'SwimIdle')
assert reference.get_editor_property('force_root_lock')
rows=[]
for name in ['Pickup','Install','Hit','Death','Hide_Enter','Hide_Idle','Hide_Exit','Repair_Start','Repair_LoopA','Repair_LoopB','Repair_LoopC','Repair_End']:
    clip=u.load_asset(root+name)
    source=project/'Content/IntegratedCity/Player/Meshes'/(clip.get_name()+'.uasset')
    if not (record/source.name).exists():shutil.copy2(source,record/source.name)
    clip.set_editor_property('force_root_lock',True)
    clip.set_editor_property('root_motion_root_lock',reference.get_editor_property('root_motion_root_lock'))
    assert u.EditorAssetLibrary.save_loaded_asset(clip,False)
    rows.append(name)
(record/'changed.json').write_text(json.dumps(rows))
u.log('DIVER_ACTION_ROOT_LOCK_FIXED '+str(len(rows)))
u.SystemLibrary.quit_editor()

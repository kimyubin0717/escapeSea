"""Reimport only SK_KrakenGrip and save its Skeleton/PhysicsAsset, which the 11-27 import left unsaved."""
from pathlib import Path
import unreal as u

project=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
src=project/'Source/SourceArt/IntegratedCity/RepairBay/SK_KrakenGrip.fbx'
dest='/Game/IntegratedCity/RepairBay';lib=u.EditorAssetLibrary
u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0')
old=lib.load_asset(dest+'/SK_KrakenGrip')
slots={str(s.get_editor_property('material_slot_name')):s.material_interface for s in old.get_editor_property('materials')} if old else {}
opt=u.FbxImportUI();opt.automated_import_should_detect_type=False
opt.mesh_type_to_import=u.FBXImportType.FBXIT_SKELETAL_MESH;opt.import_as_skeletal=True
opt.import_mesh=True;opt.import_animations=False;opt.import_materials=False;opt.import_textures=False;opt.create_physics_asset=True
opt.skeletal_mesh_import_data.convert_scene_unit=True
opt.skeletal_mesh_import_data.set_editor_property('import_morph_targets',True)
task=u.AssetImportTask();task.filename=str(src);task.destination_path=dest;task.destination_name='SK_KrakenGrip'
task.automated=True;task.replace_existing=True;task.replace_existing_settings=True;task.save=True;task.options=opt;task.factory=u.FbxFactory()
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
mesh=lib.load_asset(dest+'/SK_KrakenGrip')
mats=mesh.get_editor_property('materials')
for i,s in enumerate(mats):
    m=slots.get(str(s.get_editor_property('material_slot_name')))
    if m:s.material_interface=m;mats[i]=s
mesh.set_editor_property('materials',mats)
skel=mesh.get_editor_property('skeleton');phys=mesh.get_editor_property('physics_asset')
for a in (mesh,skel,phys):
    if a and not lib.save_loaded_asset(a,False):raise RuntimeError('Save failed: '+a.get_path_name())
morphs=mesh.get_all_morph_target_names() if hasattr(mesh,'get_all_morph_target_names') else []
u.log('KRAKEN_GRIP_FIXED skeleton=%s physics=%s morphs=%s materials=%s'%(skel and skel.get_path_name(),phys and phys.get_path_name(),list(morphs),[str(s.material_interface and s.material_interface.get_name()) for s in mats]))

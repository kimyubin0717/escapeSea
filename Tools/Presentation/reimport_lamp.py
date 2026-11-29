from pathlib import Path
import unreal as u
project=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0')
lib=u.EditorAssetLibrary
path='/Game/IntegratedCity/Presentation'
options=u.FbxImportUI();options.automated_import_should_detect_type=False
options.mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH
options.import_materials=False;options.import_textures=False
options.static_mesh_import_data.combine_meshes=True
options.static_mesh_import_data.convert_scene_unit=True
options.static_mesh_import_data.auto_generate_collision=False
options.static_mesh_import_data.generate_lightmap_u_vs=False
task=u.AssetImportTask()
task.filename=str(project/'Source/SourceArt/IntegratedCity/StreetLighting/SM_EscapeSea_StreetLamp.fbx')
task.destination_path=path;task.destination_name='SM_EscapeSea_StreetLamp'
task.automated=True;task.replace_existing=True;task.replace_existing_settings=True
task.factory=u.FbxFactory();task.options=options;task.save=True
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
mesh=lib.load_asset(path+'/SM_EscapeSea_StreetLamp')
for i,slot in enumerate(mesh.get_editor_property('static_materials')):
    mesh.set_material(i,lib.load_asset(path+'/'+str(slot.get_editor_property('imported_material_slot_name'))))
if not lib.save_loaded_asset(mesh,False):raise RuntimeError('Lamp save failed')
u.log('QA_LAMP_REIMPORTED')

"""Replace only repaired skeletal geometry; keep existing skeletons, clips and materials."""
import json
import shutil
from pathlib import Path
import unreal as u

project=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
record=Path.home()/'SeaQA20261127/ModelFixes/BeforeImport';record.mkdir(exist_ok=True)
lib=u.EditorAssetLibrary
u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0')
rows=[]
for species in ['DeepSeaEel','Gigantura','GiantIsopod','Kraken','BobbitWorm','Diver']:
    folder='/Game/IntegratedCity/'+('Player/Meshes' if species=='Diver' else 'Monsters/'+species)
    name='SK_'+species
    path=folder+'/'+name
    mesh=lib.load_asset(path)
    assert isinstance(mesh,u.SkeletalMesh),path
    skeleton=mesh.get_editor_property('skeleton')
    materials=mesh.get_editor_property('materials')
    old=mesh.get_bounds().box_extent
    source=project/'Source/SourceArt/IntegratedCity'/('Player' if species=='Diver' else 'Monsters/'+species)/(name+'_Reviewed.fbx')
    assert source.is_file(),source
    package=project/'Content'/Path(folder.removeprefix('/Game/'))/(name+'.uasset')
    backup=record/(species+'.uasset')
    if not backup.exists():shutil.copy2(package,backup)
    options=u.FbxImportUI();options.automated_import_should_detect_type=False
    options.mesh_type_to_import=u.FBXImportType.FBXIT_SKELETAL_MESH
    options.import_as_skeletal=True;options.import_mesh=True;options.import_animations=False
    options.import_materials=False;options.import_textures=False;options.create_physics_asset=False
    options.skeleton=skeleton
    data=options.skeletal_mesh_import_data
    previous=mesh.get_editor_property('asset_import_data')
    for key in ['convert_scene_unit','convert_scene','import_uniform_scale','import_translation','import_rotation']:
        data.set_editor_property(key,previous.get_editor_property(key))
    u.log('REVIEWED_IMPORT_SETTINGS '+species+' '+str(previous.get_editor_property('import_uniform_scale'))+' '+str(previous.get_editor_property('convert_scene_unit')))
    data.set_editor_property('update_skeleton_reference_pose',False)
    data.set_editor_property('use_t0_as_ref_pose',False)
    task=u.AssetImportTask();task.filename=str(source);task.destination_path=folder;task.destination_name=name
    task.automated=True;task.replace_existing=True;task.replace_existing_settings=True
    task.options=options;task.factory=u.FbxFactory();task.save=False
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    mesh=lib.load_asset(path)
    assert mesh.get_editor_property('skeleton')==skeleton,'Skeleton replaced '+species
    mesh.set_editor_property('materials',materials)
    extent=mesh.get_bounds().box_extent
    ratios=[new/max(prev,.0001) for new,prev in zip([extent.x,extent.y,extent.z],[old.x,old.y,old.z])]
    assert all(.5<ratio<2 for ratio in ratios),'Mesh units changed '+species+str(ratios)
    assert lib.save_loaded_asset(mesh,False)
    rows.append({'species':species,'path':path,'extent_ratio':ratios,'skeleton':skeleton.get_path_name(),'materials_preserved':len(materials)})
    u.log('REVIEWED_MODEL_IMPORTED '+json.dumps(rows[-1]))
(record.parent/'imported.json').write_text(json.dumps(rows,indent=2))
u.SystemLibrary.quit_editor()

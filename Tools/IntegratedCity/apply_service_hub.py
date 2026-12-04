import unreal as u,json,shutil,re
from pathlib import Path
r=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()));d=r/'Saved/Automation/Review/ServiceHub20261202';out=r/'Source/SourceArt/IntegratedCity/ServiceHub20261202'
assert not (d/'applied.json').exists(),'Already applied; verify instead'
level='/Game/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2'
u.load_module('StaticMeshEditor')
world=u.EditorLoadingAndSavingUtils.load_map(level);actors=u.get_editor_subsystem(u.EditorActorSubsystem);meshes=u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
assert meshes is not None,'Static mesh editor subsystem required'
u.SystemLibrary.execute_console_command(world,'Interchange.FeatureFlags.Import.FBX 0')
exports=json.loads((d/'exports.json').read_text(encoding='utf-8'));assets={}
for name in exports:
 folder='/Game/IntegratedCity/ServiceHubFinal'
 file=r/'Content'/folder.removeprefix('/Game/')/(name+'.uasset')
 if file.exists():
  dest=d/'Before/Content'/file.relative_to(r/'Content');dest.parent.mkdir(parents=True,exist_ok=True);
  if not dest.exists():shutil.copy2(file,dest)
 task=u.AssetImportTask();task.filename=str(out/(name+'.fbx'));task.destination_path=folder;task.destination_name=name;task.automated=True;task.replace_existing=True;task.replace_existing_settings=True;task.save=False;task.factory=u.FbxFactory()
 opts=u.FbxImportUI();opts.import_mesh=True;opts.import_as_skeletal=False;opts.import_materials=False;opts.import_textures=False;opts.automated_import_should_detect_type=False;opts.mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH
 opts.static_mesh_import_data.import_uniform_scale=100.0;opts.static_mesh_import_data.convert_scene_unit=False;opts.static_mesh_import_data.combine_meshes=True;opts.static_mesh_import_data.auto_generate_collision=False;opts.static_mesh_import_data.generate_lightmap_u_vs=True
 task.options=opts;u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task]);mesh=u.load_asset(folder+'/'+name);assert mesh,name
 materials=mesh.get_editor_property('static_materials')
 for i,slot in enumerate(materials):
  matname=re.sub(r'_[0-9]+$','',str(slot.material_slot_name).split('.')[0]);mat=u.load_asset('/Game/IntegratedCity/RepairBay/Materials/'+matname)
  assert mat,(name,matname);mesh.set_material(i,mat)
 setup=mesh.get_editor_property('body_setup');setup.set_editor_property('collision_trace_flag',u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE);setup.set_editor_property('double_sided_geometry',True)
 u.EditorAssetLibrary.save_loaded_asset(mesh);assets[name]=mesh
by={a.get_actor_label():a for a in actors.get_all_level_actors()}
for a in by.values():
 if isinstance(a,u.StaticMeshActor):
  old=a.static_mesh_component.static_mesh
  if old and old.get_name() in assets:a.static_mesh_component.set_static_mesh(assets[old.get_name()])
def put(label,mesh,at,tags,rotation=0):
 if label in by:
  a=by[label];a.static_mesh_component.set_static_mesh(assets[mesh]);return a
 a=actors.spawn_actor_from_class(u.StaticMeshActor,u.Vector(*at),u.Rotator(pitch=0,yaw=rotation,roll=0));a.set_actor_label(label);a.static_mesh_component.set_static_mesh(assets[mesh]);a.tags=[*tags]
 if 'Portal' in label:a.static_mesh_component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
 return a
put('ES_ServiceHub_SaveBeacon','SM_ServiceHub_SaveBeacon',(-4450,19200,18),['EscapeSeaCheckpointStation'],180)
a=by.get('ES_ServiceHub_SaveAnchor') or actors.spawn_actor_from_class(u.TargetPoint,u.Vector(-4450,19020,18));a.set_actor_label('ES_ServiceHub_SaveAnchor');a.tags=['EscapeSeaCheckpointAnchor']
put('ES_ServiceHub_DroneBench','SM_ServiceHub_DroneBench',(-2300,19200,18),['EscapeSeaDroneBench'],180)
put('ES_ServiceHub_EntryPortal','SM_ServiceHub_EntryPortal',(-3320,17900,18),['EscapeSeaServiceHubPortal'],180)
for label,at in {'ES_Bay_Prop_0':(-4460,20200,18),'ES_Bay_Prop_1':(-2180,20400,18),'ES_Bay_Prop_2':(-3800,20640,18),'ES_Bay_Prop_3':(-4100,20640,18),'ES_DroneWreck_Recovery':(-2300,19200,120)}.items():
 assert label in by,label;by[label].set_actor_location(u.Vector(*at),False,False)
by['ES_Bay_BayDoor'].set_actor_location(u.Vector(-3320,17994.3,1294),False,False)
for label in ('ES_Bay_Gate_Left','ES_Bay_Gate_Right'):
 p=by[label].get_actor_location();by[label].set_actor_location(u.Vector(p.x,p.y,354),False,False)
assert u.EditorLoadingAndSavingUtils.save_map(world,level)
checks={}
for name,mesh in assets.items():
 e=mesh.get_bounds().box_extent;expected=exports[name]['dimensions'];size=[e.x*2,e.y*2,e.z*2];assert max(abs(a-b*100) for a,b in zip(size,expected))<2,(name,size,expected)
 checks[name]={'path':mesh.get_path_name(),'size_cm':size,'materials':len(mesh.get_editor_property('static_materials'))}
(d/'applied.json').write_text(json.dumps({'assets':checks,'level':level,'new_actors':4,'source':'Blender MCP'},indent=2),encoding='utf-8')
u.log('SERVICE_HUB_APPLY_CHECK PASS six meshes imported, positions and canonical map saved')

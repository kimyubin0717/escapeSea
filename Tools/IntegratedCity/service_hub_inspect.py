import unreal as u,json
from pathlib import Path
r=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()));u.EditorLoadingAndSavingUtils.load_map('/Game/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2')
rows=[{'rotator_args':str(u.Rotator(0,180,180)),'rotator_named':str(u.Rotator(pitch=0,yaw=0,roll=180))}]
for a in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors():
 if a.get_name()=='StaticMeshActor_288' or 'ServiceHub' in a.get_actor_label() or 'ES_Bay_' in a.get_actor_label():
  c=a.get_component_by_class(u.StaticMeshComponent);center,extent=a.get_actor_bounds(False)
  row=dict(name=a.get_name(),label=a.get_actor_label(),position=str(a.get_actor_location()),rotation=str(a.get_actor_rotation()),scale=str(a.get_actor_scale3d()),bounds=[str(center),str(extent)])
  if c:
   mesh=c.static_mesh;row.update(component_rotation=str(c.get_editor_property('relative_rotation')),import_rotation=str(mesh.get_editor_property('asset_import_data').get_editor_property('import_rotation')) if mesh and isinstance(mesh.get_editor_property('asset_import_data'),u.FbxStaticMeshImportData) else '',mesh=mesh.get_path_name() if mesh else '',collision=str(c.get_collision_enabled()),profile=str(c.get_collision_profile_name()),trace=str(mesh.get_editor_property('body_setup').get_editor_property('collision_trace_flag')) if mesh else '')
  rows.append(row)
(r/'Saved/Automation/Review/ServiceHub20261202/layout-inspect.json').write_text(json.dumps(rows,indent=2),encoding='utf-8')
u.log('SERVICE_HUB_INSPECT_CHECK PASS')

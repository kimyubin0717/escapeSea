import unreal as u,json
from pathlib import Path
r=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()));d=r/'Saved/Automation/Review/UserLayout20261202';d.mkdir(exist_ok=True,parents=True)
w=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world();assert w and not w.get_name().startswith('UEDPIE_')
e=u.get_editor_subsystem(u.EditorActorSubsystem)
vec=lambda v:[float(v.x),float(v.y),float(v.z)]
rows=[]
for a in e.get_all_level_actors():
 c=a.get_component_by_class(u.StaticMeshComponent);center,extent=a.get_actor_bounds(False);rot=a.get_actor_rotation();parent=a.get_attach_parent_actor()
 rows.append(dict(name=a.get_name(),label=a.get_actor_label(),cls=a.get_class().get_name(),loc=vec(a.get_actor_location()),rot=[rot.pitch,rot.yaw,rot.roll],scale=vec(a.get_actor_scale3d()),center=vec(center),extent=vec(extent),tags=[str(t) for t in a.tags],mesh=c.static_mesh.get_path_name() if c and c.static_mesh else '',parent=parent.get_name() if parent else None))
(d/'live-before.json').write_text(json.dumps({'world':w.get_path_name(),'actors':rows,'selected':[a.get_name() for a in e.get_selected_level_actors()]},ensure_ascii=False,indent=2),encoding='utf-8')
u.log('USER_LAYOUT_SNAPSHOT_CHECK PASS '+str(len(rows))+' live actors; no reload or changes')

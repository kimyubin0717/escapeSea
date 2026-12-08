import json
from pathlib import Path
import unreal as u
level='/Game/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2'
assert u.get_editor_subsystem(u.LevelEditorSubsystem).load_level(level)
world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
actors=u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
hull=next(a for a in actors if a.actor_has_tag('AbyssMk2Hull'))
roof=next(a for a in actors if a.actor_has_tag('AbyssInterior_RepairBay') and a.actor_has_tag('AbyssInteriorRoof'))
def v(p):return [round(p.x,2),round(p.y,2),round(p.z,2)]
rows=[]
for a in actors:
 c,e=a.get_actor_bounds(False)
 if (c-roof.get_actor_location()).length()>4500:continue
 components=[]
 for m in a.get_components_by_class(u.MeshComponent):
  mesh=m.static_mesh if isinstance(m,u.StaticMeshComponent) else m.get_editor_property('skeletal_mesh_asset') if isinstance(m,u.SkeletalMeshComponent) else None
  components.append(dict(mesh=mesh.get_path_name() if mesh else None,collision=str(m.get_collision_enabled())))
 rows.append(dict(name=a.get_name(),label=a.get_actor_label(),location=v(a.get_actor_location()),center=v(c),extent=v(e),rotation=str(a.get_actor_rotation()),scale=v(a.get_actor_scale3d()),tags=list(map(str,a.tags)),components=components))
folder=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'Automation/Review/FinaleUpdate';folder.mkdir(parents=True,exist_ok=True)
(folder/'bay-inspection.json').write_text(json.dumps(rows,ensure_ascii=False,indent=2),encoding='utf-8')
u.log('FINAL_BAY_CHECK PASS nearby=%d hull=%s roof=%s'%(len(rows),v(hull.get_actor_location()),v(roof.get_actor_location())))

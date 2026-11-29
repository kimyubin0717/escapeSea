"""Read-only inventory of material assignments on the actual city map."""
import json
from pathlib import Path
import unreal as u

u.get_editor_subsystem(u.LevelEditorSubsystem).load_level('/Game/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2')
actors=u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
rows=[]
for actor in actors:
    if actor.actor_has_tag('EscapeSeaDisabledDecor'):
        continue
    for component in actor.get_components_by_class(u.MeshComponent):
        mesh=component.get_editor_property('static_mesh') if isinstance(component,u.StaticMeshComponent) else component.get_editor_property('skeletal_mesh_asset') if isinstance(component,u.SkeletalMeshComponent) else None
        if not mesh:
            continue
        missing=[i for i in range(component.get_num_materials()) if component.get_material(i) is None]
        rows.append({'actor':actor.get_actor_label(),'mesh':mesh.get_path_name(),'materials':component.get_num_materials(),'missing_slots':missing})
report={'components':len(rows),'unique_meshes':len({r['mesh'] for r in rows}),'missing_materials':[r for r in rows if r['missing_slots'] or not r['materials']],'rows':rows}
(Path.home()/'SeaQA20261127/visible-models.json').write_text(json.dumps(report,indent=2),encoding='utf8')
u.log('VISIBLE_MODEL_AUDIT '+json.dumps({k:v for k,v in report.items() if k!='rows'}))
u.SystemLibrary.quit_editor()

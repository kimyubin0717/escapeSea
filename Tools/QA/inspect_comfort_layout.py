"""Read only: current bay, roads, neighbouring buildings and breakwaters."""
import json
from pathlib import Path
import unreal as u

level = '/Game/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2'
assert u.get_editor_subsystem(u.LevelEditorSubsystem).load_level(level)
def vec(v): return [v.x, v.y, v.z]
rows = []
for a in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors():
    c, e = a.get_actor_bounds(False)
    meshes = [m.static_mesh.get_path_name() for m in a.get_components_by_class(u.StaticMeshComponent) if m.static_mesh]
    label = a.get_actor_label()
    # Include nearby harbour geometry plus named road/breakwater actors anywhere.
    if (abs(c.x) < 6500 and c.y > 15500) or any(t in (label+' '.join(meshes)).lower() for t in ('road', 'breakwater', 'tetrapod', 'barricade')):
        rows.append(dict(label=label, name=a.get_name(), location=vec(a.get_actor_location()), center=vec(c), extent=vec(e), tags=list(map(str,a.tags)), meshes=meshes))
folder=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'Automation/Review/ComfortUpdate'
folder.mkdir(parents=True, exist_ok=True)
(folder/'layout-before.json').write_text(json.dumps(rows,ensure_ascii=False,indent=2),encoding='utf-8')
u.log('COMFORT_LAYOUT_CHECK PASS actors=%d'%len(rows))

"""Remove replaced disabled lamp/pod actors and two superseded harbor lights from this map."""
import json
import shutil
from datetime import datetime
from pathlib import Path
import unreal as u

level='/Game/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2'
editor=u.get_editor_subsystem(u.LevelEditorSubsystem)
assert editor.load_level(level)
system=u.get_editor_subsystem(u.EditorActorSubsystem)
project=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
folder=project/'Saved/Automation/Review/StreetLayout'
current=project/'Content'/(level.removeprefix('/Game/')+'.umap')
backup=folder/('BeforeInactiveLightRemoval_'+datetime.now().strftime('%Y%m%d_%H%M%S'))/current.name
backup.parent.mkdir(parents=True,exist_ok=False)
shutil.copy2(current,backup)
removed=[]
for actor in list(system.get_all_level_actors()):
    label=actor.get_actor_label()
    if not actor.actor_has_tag('EscapeSeaDisabledDecor'):
        continue
    assert not any(str(t).startswith(('AbyssSite','AbyssCache','AbyssInterior','AbyssMk2')) for t in actor.tags), label
    lights=actor.get_components_by_class(u.LightComponent)
    if not lights or actor.get_components_by_class(u.StaticMeshComponent):
        continue
    assert all(c.get_editor_property('intensity')==0 for c in lights), label
    removed.append(dict(label=label,name=actor.get_name(),light_components=len(lights),tags=list(map(str,actor.tags))))
    assert system.destroy_actor(actor), label
assert editor.save_current_level()
folder=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'Automation/Review/StreetLayout'
(folder/'removed-obsolete-lights.json').write_text(json.dumps(removed,ensure_ascii=False,indent=2),encoding='utf-8')
u.log('LAYOUT_CHECK PASS removed obsolete actors=%d light components=%d' % (len(removed),sum(r['light_components'] for r in removed)))

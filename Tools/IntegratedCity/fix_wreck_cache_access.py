"""Move only the two unreachable wreck caches to collision-checked nearby seabed."""
import json
import shutil
from datetime import datetime
from pathlib import Path
import unreal as u

level='/Game/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2'
editor=u.get_editor_subsystem(u.LevelEditorSubsystem)
assert editor.load_level(level)
actors={a.get_name():a for a in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()}
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
folder=root/'Saved/Automation/Review/CacheAccess'
applied=folder/'applied.json'
xyz=lambda v:[v.x,v.y,v.z]
if applied.exists():
    plan=json.loads(applied.read_text(encoding='utf-8'))
    for row in plan['changes']:
        for name in (row['actor'],row['opened']):
            if name=='None':continue
            assert max(abs(a-b) for a,b in zip(xyz(actors[name].get_actor_location()),row['after']))<.02
else:
    plan=json.loads((folder/'plan.json').read_text(encoding='utf-8'))
    assert {r['site'] for r in plan['changes']}=={69,70}
    for row in plan['changes']:
        actor=actors[row['actor']]
        assert actor.actor_has_tag('AbyssExplorationCache')
        assert max(abs(a-b) for a,b in zip(xyz(actor.get_actor_location()),row['before']))<.02
    current=root/'Content'/(level.removeprefix('/Game/')+'.umap')
    backup=folder/('Before_'+datetime.now().strftime('%Y%m%d_%H%M%S'))/current.name
    backup.parent.mkdir();shutil.copy2(current,backup)
    assert backup.read_bytes()==current.read_bytes()
    for row in plan['changes']:
        for name in (row['actor'],row['opened']):
            if name=='None':continue
            actors[name].set_actor_location(u.Vector(*row['after']),False,False)
    assert editor.save_current_level()
    plan['backup']=str(backup)
    applied.write_text(json.dumps(plan,indent=2),encoding='utf-8')
u.log('WRECK_ACCESS_CHECK PASS two cache identities preserved; positions saved/verified')

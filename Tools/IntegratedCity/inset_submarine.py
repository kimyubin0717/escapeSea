"""Move the existing submarine/service markers 3.5m north within the repair bay."""
import json,shutil
from pathlib import Path
import unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
folder=root/'Saved/Automation/Review/SavePointSelection';folder.mkdir(parents=True,exist_ok=True)
assert not (folder/'submarine-inset.json').exists(),'Already moved; do not repeat'
level='/Game/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2'
editor=u.get_editor_subsystem(u.LevelEditorSubsystem);assert editor.load_level(level)
actors=u.get_editor_subsystem(u.EditorActorSubsystem);all_actors=actors.get_all_level_actors()
roof=next(a for a in all_actors if a.actor_has_tag('AbyssInterior_RepairBay') and a.actor_has_tag('AbyssInteriorRoof'))
hull=next(a for a in all_actors if a.actor_has_tag('AbyssMk2Hull'))
bay_c,bay_e=roof.get_actor_bounds(False);old_c,hull_e=hull.get_actor_bounds(False)
new_c=old_c+u.Vector(0,350,0)
assert abs(new_c.x-bay_c.x)+hull_e.x<bay_e.x-100
assert abs(new_c.y-bay_c.y)+hull_e.y<bay_e.y-100
group=[a for a in all_actors if (a.get_actor_label().startswith('Nautilus -') and not a.actor_has_tag('AbyssPlayerSpawn')) or
       any(a.actor_has_tag('AbyssSite_%d'%k) for k in (5,6,7,8)) or
       a.get_actor_label().startswith(('Berth - 01','Berth - 02','Berth - 03','Berth - HATCH'))]
assert hull in group and len(group)>10
def vec(v):return [v.x,v.y,v.z]
before={a.get_name():dict(location=vec(a.get_actor_location()),label=a.get_actor_label(),tags=list(map(str,a.tags))) for a in group}
source=root/'Content'/(level.removeprefix('/Game/')+'.umap');backup=folder/'Before'/source.relative_to(root)
backup.parent.mkdir(parents=True,exist_ok=True);assert not backup.exists();shutil.copy2(source,backup)
def depth(a):
    n=0
    while a.get_attach_parent_actor():n+=1;a=a.get_attach_parent_actor()
    return n
for a in sorted(group,key=depth):
    target=u.Vector(*before[a.get_name()]['location'])+u.Vector(0,350,0)
    a.set_actor_location(target,False,False)
    assert max(abs(x-y) for x,y in zip(vec(a.get_actor_location()),vec(target)))<.02
changes=[dict(name=a.get_name(),**before[a.get_name()],after=vec(a.get_actor_location())) for a in group]
assert editor.save_current_level();assert editor.load_level(level)
reloaded={a.get_name():a for a in actors.get_all_level_actors()}
for row in changes:
    a=reloaded[row['name']];assert list(map(str,a.tags))==row['tags']
    assert max(abs(x-y) for x,y in zip(vec(a.get_actor_location()),row['after']))<.02
(folder/'submarine-inset.json').write_text(json.dumps(dict(delta_cm=[0,350,0],moved=changes,entry_clearance_gain_cm=350,reloaded=True),ensure_ascii=False,indent=2),encoding='utf-8')
u.log('SUBMARINE_INSET_CHECK PASS moved=%d entry_gain_cm=350 inside_bay=True'%len(group))

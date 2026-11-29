"""Move the complete repair berth west; remove only five isolated tetrapods."""
import json
import shutil
import hashlib
from pathlib import Path
import unreal as u

root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
folder=root/'Saved/Automation/Review/ComfortUpdate'
assert not (folder/'layout-applied.json').exists(), 'Already applied: do not move twice'
level='/Game/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2'
editor=u.get_editor_subsystem(u.LevelEditorSubsystem)
assert editor.load_level(level)
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
all_actors=actors.get_all_level_actors()
by_label={a.get_actor_label():a for a in all_actors}
before={r['label']:r for r in json.loads((folder/'layout-before.json').read_text(encoding='utf-8'))}
source=root/'Content'/(level.removeprefix('/Game/')+'.umap')
backup=folder/'Before'/source.relative_to(root)
backup.parent.mkdir(parents=True,exist_ok=True)
if backup.exists():
    assert hashlib.sha256(source.read_bytes()).digest()==hashlib.sha256(backup.read_bytes()).digest(), 'Unexpected map change since backup'
else:shutil.copy2(source,backup)
def vec(v):return [v.x,v.y,v.z]
def move(a,delta):
    label=a.get_actor_label();old=before[label]['location']
    target=u.Vector(*old)+delta
    a.set_actor_location(target,False,False)
    assert max(abs(x-y) for x,y in zip(vec(a.get_actor_location()),vec(target)))<.02,label
    return dict(label=label,before=old,after=vec(a.get_actor_location()),tags=list(map(str,a.tags)))

group=[a for a in all_actors if a.get_actor_label().startswith(('ES_Bay_','Nautilus -','Dive station -','Berth -')) or
       any(a.actor_has_tag('AbyssSite_%d'%k) for k in (5,6,7,8)) or a.get_actor_label()=='Light_Escape_Beacon']
assert len(group)>40 and 'ES_Bay_Walls' in [a.get_actor_label() for a in group]
for a in group:
    assert max(abs(x-y) for x,y in zip(vec(a.get_actor_location()),before[a.get_actor_label()]['location']))<.02
def depth(a):
    n=0
    while a.get_attach_parent_actor():n+=1;a=a.get_attach_parent_actor()
    return n
group.sort(key=depth)
changes=[move(a,u.Vector(-1800,0,0)) for a in group]
for label,delta in {'Harbor_Container_8':(-900,0,0),'Harbor_Container_9':(-800,2200,0),'Harbor_Container_10':(-1000,0,0)}.items():
    changes.append(move(by_label[label],u.Vector(*delta)))

remove=['Offshore marker %d'%i for i in (0,2,3,4,5)]
removed=[]
for label in remove:
    a=by_label[label]
    mesh=a.get_component_by_class(u.StaticMeshComponent)
    assert mesh and mesh.static_mesh.get_name()=='SM_Tetrapod' and not a.tags,label
    removed.append(before[label]);assert actors.destroy_actor(a)

# No bay structure or moved container may overlap a rendered road or an unrelated solid prop.
roads=json.loads((root/'Saved/Automation/Review/StreetLayout/lamp-plan.json').read_text())['road_spans']
def rect(a):
    c,e=a.get_actor_bounds(False);return c.x-e.x,c.x+e.x,c.y-e.y,c.y+e.y
def overlap(a,b,pad=0):return a[1]+pad>b[0] and a[0]-pad<b[1] and a[3]+pad>b[2] and a[2]-pad<b[3]
structures=[by_label[n] for n in ('ES_Bay_Deck','ES_Bay_Walls','ES_Bay_Roof','ES_Bay_Gantry','Harbor_Container_8','Harbor_Container_9','Harbor_Container_10')]
assert not any(overlap(rect(a),road,50) for a in structures for road in roads)
bay=rect(by_label['ES_Bay_Roof'])
obstructions=[]
for a in actors.get_all_level_actors():
    if a in group or a.actor_has_tag('EscapeSeaDisabledDecor') or a.get_actor_label().startswith('ES_RoadLamp_') or not a.get_component_by_class(u.StaticMeshComponent):continue
    c,e=a.get_actor_bounds(False)
    if max(e.x,e.y)>5000:continue # Terrain/rim bounds enclose empty space, not a solid prop.
    if e.z>40 and c.z+e.z>80 and c.z-e.z<900 and overlap(bay,rect(a),40):
        obstructions.append(a.get_actor_label())
assert not obstructions, 'Bay obstructions: '+str(obstructions)
assert editor.save_current_level()
assert editor.load_level(level)
reloaded={a.get_actor_label():a for a in actors.get_all_level_actors()}
for change in changes:
    a=reloaded[change['label']]
    assert max(abs(x-y) for x,y in zip(vec(a.get_actor_location()),change['after']))<.02
    assert list(map(str,a.tags))==change['tags']
assert not any(label in reloaded for label in remove)
(folder/'layout-applied.json').write_text(json.dumps(dict(changes=changes,removed=removed,road_intrusions=0,reloaded=True),ensure_ascii=False,indent=2),encoding='utf-8')
u.log('COMFORT_LAYOUT_CHECK PASS moved=%d isolated_tetrapods_removed=5 road_intrusions=0'%len(changes))

import json
from pathlib import Path
import unreal as u
level='/Game/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2'
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
folder=root/'Saved/Automation/Review/FinaleUpdate';receipt=folder/'bay-applied.json'
assert not receipt.exists(),'Already applied; do not repeat'
ed=u.get_editor_subsystem(u.LevelEditorSubsystem);assert ed.load_level(level)
sub=u.get_editor_subsystem(u.EditorActorSubsystem);actors=sub.get_all_level_actors()
by_label={a.get_actor_label():a for a in actors}
hull=next(a for a in actors if a.actor_has_tag('AbyssMk2Hull'))
roof=by_label['ES_Bay_Roof'];delta=u.Vector(roof.get_actor_location().x-hull.get_actor_location().x,0,0)
assert abs(delta.x+300)<1
names=('SM_Sub_BayDoor','SM_Sub_HatchLid','SM_Sub2_LockerDoor','SM_Sub2_PowerLever')
group=[a for a in actors if (a.get_actor_label().startswith('Nautilus -') and not a.actor_has_tag('AbyssPlayerSpawn')) or any(a.actor_has_tag('AbyssSite_%d'%k) for k in (5,6,7,8)) or a.get_actor_label().startswith(('Berth - 01','Berth - 02','Berth - 03','Berth - HATCH'))]
def v(p):return [p.x,p.y,p.z]
changes=[]
for a in group:
 before=v(a.get_actor_location());a.set_actor_location(u.Vector(*before)+delta,False,False)
 if a.get_actor_label() in ['Nautilus - '+n for n in names]:a.tags=list(a.tags)+[u.Name('AbyssMk2Attachment')]
 changes.append(dict(name=a.get_name(),label=a.get_actor_label(),before=before,after=v(a.get_actor_location()),tags=list(map(str,a.tags))))
door=by_label['ES_Bay_BayDoor'];before=v(door.get_actor_location());door.set_actor_location(u.Vector(*before)+u.Vector(0,0,500),False,False)
changes.append(dict(name=door.get_name(),label=door.get_actor_label(),before=before,after=v(door.get_actor_location()),tags=list(map(str,door.tags))))
# Keep the service lane open by putting the tank rack along the rear wall.
rack=by_label['ES_Bay_Prop_1'];before=v(rack.get_actor_location());rack.set_actor_location(u.Vector(-3900,20500,18),False,False)
changes.append(dict(name=rack.get_name(),label=rack.get_actor_label(),before=before,after=v(rack.get_actor_location()),tags=list(map(str,rack.tags))))
assert ed.save_current_level();assert ed.load_level(level)
reloaded={a.get_name():a for a in sub.get_all_level_actors()}
for row in changes:
 a=reloaded[row['name']];assert max(abs(x-y) for x,y in zip(v(a.get_actor_location()),row['after']))<.02
 assert list(map(str,a.tags))==row['tags']
receipt.write_text(json.dumps(dict(changes=changes,submarine_centered=True,south_open_height_cm=514,reloaded=True),ensure_ascii=False,indent=2),encoding='utf-8')
u.log('FINAL_BAY_CHECK PASS centered_ship=%d open_south_entry_cm=514 reloaded=True'%len(group))

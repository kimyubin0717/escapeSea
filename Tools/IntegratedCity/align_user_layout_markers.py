import unreal as u,json,shutil,math,re
from pathlib import Path
r=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()));d=r/'Saved/Automation/Review/UserLayout20261202'
before=json.loads((d/'live-before.json').read_text(encoding='utf-8'));w=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world();assert w.get_path_name()==before['world']
e=u.get_editor_subsystem(u.EditorActorSubsystem);actors=e.get_all_level_actors();by={a.get_actor_label():a for a in actors};old={a['name']:a for a in before['actors']}
assert len(actors)==len(old),'User changed the actor list; resnapshot first'
def v(a):return [a.x,a.y,a.z]
def same(a,b):return max(abs(x-y) for x,y in zip(a,b))<.001
marker_labels={'ES_ServiceHub_SaveAnchor','ES_DroneWreck_Recovery',*[f'ES_RoadLamp_{i}_Light' for i in ('002','021','025','040','082')]}
for a in actors:
 if a.get_actor_label() in marker_labels:continue
 b=old[a.get_name()];assert same(v(a.get_actor_location()),b['loc']) and same(v(a.get_actor_scale3d()),b['scale']),'User changed '+a.get_actor_label()
level=w.get_path_name().split('.')[0];file=r/'Content'/(level.removeprefix('/Game/')+'.umap');backup=d/'Before'/file.name;backup.parent.mkdir(exist_ok=True)
if not backup.exists():shutil.copy2(file,backup)
changes=[];allowed=set()
def move_link(child,parent,location,rotation=None):
 allowed.add(child.get_name());start=old[child.get_name()]['loc'];child.modify();child.set_actor_location(location,False,False)
 if rotation:child.set_actor_rotation(rotation,False)
 assert child.attach_to_actor(parent,'None',u.AttachmentRule.KEEP_WORLD,u.AttachmentRule.KEEP_WORLD,u.AttachmentRule.KEEP_WORLD,False)
 assert child.get_attach_parent_actor()==parent
 changes.append({'label':child.get_actor_label(),'parent':parent.get_actor_label(),'before':start,'after':v(child.get_actor_location())})
with u.ScopedEditorTransaction('Align gameplay markers to user layout'):
 station=by['ES_ServiceHub_SaveBeacon'];bench=by['ES_ServiceHub_DroneBench']
 move_link(by['ES_ServiceHub_SaveAnchor'],station,u.MathLibrary.transform_location(station.get_actor_transform(),u.Vector(0,180,0)),u.Rotator(pitch=0,yaw=station.get_actor_rotation().yaw-180,roll=0))
 move_link(by['ES_DroneWreck_Recovery'],bench,u.MathLibrary.transform_location(bench.get_actor_transform(),u.Vector(0,0,102)),u.Rotator(pitch=0,yaw=bench.get_actor_rotation().yaw-180,roll=0))
 ref={a['label']:a for a in json.loads((r/'Saved/Automation/Review/Stabilization/editor-links.json').read_text(encoding='utf-8'))['actors']}
 for label in ('ES_RoadLamp_002','ES_RoadLamp_021','ES_RoadLamp_025','ES_RoadLamp_040','ES_RoadLamp_082'):
  parent=by[label];child=by[label+'_Light'];source=ref[label];source_light=ref[label+'_Light']
  assert same(v(child.get_actor_location()),source_light['location']),'Light already moved; inspect '+label
  fields={k:float(n) for k,n in re.findall(r'(pitch|yaw|roll): ([\-0-9.]+)',source['rotation'])};current=parent.get_actor_rotation()
  t=u.Transform();t.translation=u.Vector(*source['location']);t.rotation=u.Rotator(**fields).quaternion();t.scale3d=u.Vector(*source['scale'])
  relative=u.MathLibrary.inverse_transform_location(t,u.Vector(*source_light['location']))
  lightrot={k:float(n) for k,n in re.findall(r'(pitch|yaw|roll): ([\-0-9.]+)',source_light['rotation'])}
  relative_rot=u.MathLibrary.inverse_transform_rotation(t,u.Rotator(**lightrot))
  move_link(child,parent,u.MathLibrary.transform_location(parent.get_actor_transform(),relative),u.MathLibrary.transform_rotation(parent.get_actor_transform(),relative_rot))
for a in actors:
 if a.get_name() in allowed:continue
 b=old[a.get_name()];rot=a.get_actor_rotation();assert same(v(a.get_actor_location()),b['loc']) and same(v(a.get_actor_scale3d()),b['scale']) and same([rot.pitch,rot.yaw,rot.roll],b['rot']),'Protected visual changed: '+a.get_actor_label()
assert len(allowed)==7
assert u.EditorLoadingAndSavingUtils.save_map(w,level)
(d/'applied.json').write_text(json.dumps({'level':level,'changes':changes,'protected_actors_unchanged':len(actors)-len(allowed),'actor_ids_and_tags_preserved':True,'saved':True},ensure_ascii=False,indent=2),encoding='utf-8')
u.log('USER_LAYOUT_ALIGN_CHECK PASS 2 gameplay markers and 5 paired lights; '+str(len(actors)-7)+' other actor transforms preserved')

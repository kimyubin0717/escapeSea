import unreal as u,json,shutil
from pathlib import Path
r=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()));d=r/'Saved/Automation/Review/Cockpit20261202';d.mkdir(parents=True,exist_ok=True);level='/Game/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2';w=u.EditorLoadingAndSavingUtils.load_map(level);e=u.get_editor_subsystem(u.EditorActorSubsystem);actors=e.get_all_level_actors()
hull=next(a for a in actors if a.actor_has_tag('AbyssMk2Hull'));cabin=next(a for a in actors if a.actor_has_tag('AbyssMk2Cabin'))
vec=lambda v:[v.x,v.y,v.z]
def row(a):
 q=a.get_actor_rotation();return {'name':a.get_name(),'label':a.get_actor_label(),'loc':vec(a.get_actor_location()),'rot':[q.pitch,q.yaw,q.roll],'scale':vec(a.get_actor_scale3d()),'tags':[str(t) for t in a.tags]}
before={a.get_name():row(a) for a in actors};allowed=set()
for a in actors:
 p=a
 while p:
  if p==cabin:allowed.add(a.get_name());break
  p=p.get_attach_parent_actor()
file=r/'Content'/(level.removeprefix('/Game/')+'.umap');backup=d/'Before'/file.name;backup.parent.mkdir(exist_ok=True)
if not backup.exists():shutil.copy2(file,backup)
assert len(allowed)==3,len(allowed)
cabin.set_actor_transform(hull.get_actor_transform(),False,False);assert cabin.attach_to_actor(hull,'None',u.AttachmentRule.KEEP_WORLD,u.AttachmentRule.KEEP_WORLD,u.AttachmentRule.KEEP_WORLD,False)
assert (cabin.get_actor_location()-hull.get_actor_location()).length()<.01
for a in actors:
 if a.get_name() not in allowed:assert row(a)==before[a.get_name()],a.get_actor_label()
assert u.EditorLoadingAndSavingUtils.save_map(w,level)
(d/'assembly.json').write_text(json.dumps({'hull':row(hull),'cabin_before':before[cabin.get_name()],'cabin_after':row(cabin),'moved':[row(a) for a in actors if a.get_name() in allowed],'protected_actors':len(actors)-len(allowed),'mesh_assets_changed':False},ensure_ascii=False,indent=2),encoding='utf-8')
u.log('COCKPIT_ASSEMBLY_CHECK PASS cabin shares hull origin; 3 cabin actors aligned; other user transforms preserved')

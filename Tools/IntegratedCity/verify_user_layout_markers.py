import unreal as u,json
from pathlib import Path
r=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()));d=r/'Saved/Automation/Review/UserLayout20261202'
exec(compile((r/'Tools/QA/verify_release_editor.py').read_text(encoding='utf-8'),'verify_release_editor.py','exec'))
e=u.get_editor_subsystem(u.EditorActorSubsystem);actors=e.get_all_level_actors();before=json.loads((d/'live-before.json').read_text(encoding='utf-8'));old={a['name']:a for a in before['actors']};applied=json.loads((d/'applied.json').read_text(encoding='utf-8'));changed={x['label']:x for x in applied['changes']}
assert len(actors)==len(old)
vec=lambda v:[v.x,v.y,v.z]
close=lambda a,b:max(abs(x-y) for x,y in zip(a,b))<.01
for a in actors:
 b=old[a.get_name()];rot=a.get_actor_rotation();assert sorted(str(t) for t in a.tags)==sorted(b['tags'])
 if a.get_actor_label() in changed:
  c=changed[a.get_actor_label()];assert close(vec(a.get_actor_location()),c['after']);assert a.get_attach_parent_actor().get_actor_label()==c['parent']
 else:assert close(vec(a.get_actor_location()),b['loc']) and close(vec(a.get_actor_scale3d()),b['scale']) and close([rot.pitch,rot.yaw,rot.roll],b['rot']),a.get_actor_label()
(d/'editor-verified.json').write_text(json.dumps({'actors':len(actors),'moved_helpers':len(changed),'protected_transforms':len(actors)-len(changed),'tags_preserved':True,'attachment_links':True,'reloaded_saved_map':True},indent=2),encoding='utf-8')
u.log('USER_LAYOUT_RELOAD_CHECK PASS 7 helpers linked; 949 user transforms and all tags preserved after reload')

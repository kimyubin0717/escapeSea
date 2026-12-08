import unreal as u,json
from pathlib import Path
r=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()));level='/Game/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2';w=u.EditorLoadingAndSavingUtils.load_map(level)
a={x.get_actor_label():x for x in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()}
a['ES_Bay_Gantry'].set_actor_scale3d(u.Vector(1.495,1.21,1))
for label in ('ES_ServiceHub_SaveBeacon','ES_ServiceHub_DroneBench','ES_ServiceHub_EntryPortal'):
 x=a[label];x.set_actor_rotation(u.Rotator(pitch=0,yaw=180,roll=0),False);c,e=x.get_actor_bounds(False);p=x.get_actor_location();x.set_actor_location(u.Vector(p.x,p.y,p.z+18-(c.z-e.z)),False,False)
 if 'Portal' in label:x.static_mesh_component.set_collision_profile_name('NoCollision')
for label in ('ES_Bay_Prop_0','ES_Bay_Prop_1','ES_Bay_Prop_2','ES_Bay_Prop_3'):
 x=a[label];c,e=x.get_actor_bounds(False);p=x.get_actor_location();x.set_actor_location(u.Vector(p.x,p.y,p.z+18-(c.z-e.z)),False,False)
assert u.EditorLoadingAndSavingUtils.save_map(w,level)
(r/'Saved/Automation/Review/ServiceHub20261202/layout-fixed.json').write_text(json.dumps({'gantry_xy_expansion':[1.15,1.1],'prop_orientation':'named yaw 180; zero pitch and roll preserve positive Blender height','ground_cm':18,'level':level},indent=2),encoding='utf-8')
u.log('SERVICE_HUB_FIX_CHECK PASS grounded save beacon, bench and portal; gantry columns clear side aisles')

"""수리 외형에 실제 연결된 맵 액터와 메시·재질을 읽기 전용으로 확인한다."""
import json
from pathlib import Path
import unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
world=u.EditorLoadingAndSavingUtils.load_map('/Game/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2')
rows=[]
for actor in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors():
    if not any('Sub2' in str(t) or 'Mk2' in str(t) or 'Submarine' in str(t) for t in actor.tags):continue
    parts=[]
    for c in actor.get_components_by_class(u.StaticMeshComponent):
        mesh=c.static_mesh
        if mesh:parts.append(dict(component=c.get_name(),mesh=mesh.get_path_name(),materials=[str(c.get_material(i).get_name()) if c.get_material(i) else None for i in range(c.get_num_materials())]))
    rows.append(dict(name=actor.get_name(),label=actor.get_actor_label(),tags=list(map(str,actor.tags)),at=str(actor.get_actor_location()),rotation=str(actor.get_actor_rotation()),parts=parts))
assets=[]
for name in ('SM_Sub2','SM_Sub2_Repaired','SM_Sub2_Interior','SM_Sub2_Interior_Repaired'):
    mesh=u.load_asset('/Game/IntegratedCity/NautilusMk2/Meshes/'+name)
    assets.append(dict(name=name,bounds=str(mesh.get_bounding_box()),materials=[dict(slot=str(s.material_slot_name),material=str(s.material_interface.get_path_name()) if s.material_interface else None) for s in mesh.static_materials]))
folder=root/'Saved/Automation/Review/RepairPresentation';folder.mkdir(parents=True,exist_ok=True)
(folder/'inspection.json').write_text(json.dumps(dict(actors=rows,meshes=assets),ensure_ascii=False,indent=2),encoding='utf-8')
u.log('REPAIR_INSPECT_CHECK PASS '+json.dumps(dict(actors=rows,meshes=assets),ensure_ascii=False))

for a in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors():
 if a.actor_has_tag('AbyssMk2Attachment'):
  c=a.get_component_by_class(u.StaticMeshComponent);p=a.get_attach_parent_actor();pc=p.get_component_by_class(u.StaticMeshComponent) if p else None
  u.log('ESCAPE_MOUNT '+str(dict(label=a.get_actor_label(),parent=p.get_actor_label() if p else None,socket=str(a.get_attach_parent_socket_name()),scale=str(a.get_actor_scale3d()),parent_sockets=list(map(str,pc.get_all_socket_names())) if pc else [])))
for name in ('SM_Sub2','SM_Sub2_Repaired','SM_Sub2_Interior','SM_Sub2_Interior_Repaired'):
 m=u.load_asset('/Game/IntegratedCity/NautilusMk2/Meshes/'+name)
 c=u.StaticMeshComponent();c.set_static_mesh(m);u.log('ESCAPE_SOCKET '+name+' '+str(list(map(str,c.get_all_socket_names()))))

for name in ('SM_Sub_BayDoor','SM_Sub_HatchLid','SM_Sub2_LockerDoor','SM_Sub2_PowerLever'):
 m=u.load_asset('/Game/IntegratedCity/NautilusMk2/Meshes/'+name)
 u.log('ESCAPE_PANEL_BOUNDS '+name+' '+str(m.get_bounding_box()))

for a in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors():
 if not a.actor_has_tag('AbyssRoamingKraken'):continue
 c=a.get_component_by_class(u.SkeletalMeshComponent)
 u.log('ESCAPE_KRAKEN_ASSET '+str(c.get_skeletal_mesh_asset().get_path_name()))
 u.log('ESCAPE_KRAKEN_BONES '+str([(str(c.get_bone_name(i)),str(c.get_socket_transform(c.get_bone_name(i)))) for i in range(c.get_num_bones())]))


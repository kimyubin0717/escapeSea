"""언리얼 에디터가 실제 원본 맵·게임 모드·잠수부를 읽는지 저장 없이 확인한다."""
import json
from pathlib import Path
import unreal as u

root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
plan=json.loads((root/'Saved/Automation/Review/Package/plan.json').read_text(encoding='utf-8'))
assert root.resolve()==Path(plan['project']).resolve()
level='/Game/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2'
world=u.EditorLoadingAndSavingUtils.load_map(level)
assert world,level
game=u.load_class(None,'/Script/mama.AbyssGameMode')
override=world.get_world_settings().get_editor_property('default_game_mode')
assert override is None or override==game,str(override)
pawn=u.get_default_object(game).get_editor_property('default_pawn_class')
assert pawn.get_name()=='AbyssDiver',pawn
mesh=u.load_asset('/Game/IntegratedCity/Player/Meshes/SK_Diver')
clip=u.load_asset('/Game/IntegratedCity/Player/Meshes/SK_Diver_Anim_Armature_DV_Pickup')
assert clip.get_editor_property('skeleton')==mesh.get_editor_property('skeleton')
beacon=u.load_asset('/Game/IntegratedCity/ServiceHubFinal/SM_ServiceHub_SaveBeacon')
assert beacon and beacon.get_bounds().box_extent.z*2>350
assert beacon.get_material(3).get_name()=='M_ServiceHub_Signal'
station=[a for a in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors() if a.actor_has_tag('EscapeSeaCheckpointStation')]
assert len(station)==1
center,extent=station[0].get_actor_bounds(False)
assert center.z-extent.z>=17 and abs(station[0].get_actor_rotation().pitch)<.01 and abs(station[0].get_actor_rotation().roll)<.01
report=dict(project=str(root),map=level,game_mode=game.get_path_name(),map_override=str(override),
    pawn=pawn.get_path_name(),pickup=clip.get_path_name(),saved_assets=False)
(root/'Saved/Automation/Review/Package/editor-verified.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
u.log('EDITOR_RELEASE_CHECK PASS canonical map, game mode, diver and original pickup loaded')

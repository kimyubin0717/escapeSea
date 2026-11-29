# [AI: ChatGPT] 시작 - 탐사 보조 드론 기능 구현
"""Place one non-Sites wreck anchor on the early harbor exploration path."""
from pathlib import Path
import json,shutil,unreal as u
level='/Game/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2'
project=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
record=Path.home()/'SeaDrone20261127';record.mkdir(exist_ok=True)
for name in ['emergency_alarm','hull_strain','steering_turn','tentacle_release','departure_engine','emergency_voice']:
    wave=u.EditorAssetLibrary.load_asset('/Game/Audio/EscapeSea/SFX/'+name)
    if wave:
        wave.set_sound_asset_compression_type(u.SoundAssetCompressionType.PCM)
        u.EditorAssetLibrary.save_loaded_asset(wave,False)
original=project/'Content'/(level.removeprefix('/Game/')+'.umap')
if not (record/'BeforeDrone.umap').exists():shutil.copy2(original,record/'BeforeDrone.umap')
u.get_editor_subsystem(u.LevelEditorSubsystem).load_level(level)
es=u.get_editor_subsystem(u.EditorActorSubsystem);world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world();allactors=list(es.get_all_level_actors())
anchors=[a for a in allactors if a.actor_has_tag('EscapeSeaDroneWreck')]
# Preserve existing site ordering: the new lobby cache follows the older exploration caches.
for a in allactors:
    if a.get_actor_label()=='ZZ_ES_PortAuth_Cache':
        for tag in ['AbyssExplorationCache','AbyssLateCache','AbyssCacheId_ES_PortAuth']:
            a.tags=list(a.tags)+([u.Name(tag)] if not a.actor_has_tag(tag) else [])
    if a.get_actor_label()=='ZZ_ES_PortAuth_Opened':a.tags=list(a.tags)+([u.Name('AbyssCacheId_ES_PortAuth')] if not a.actor_has_tag('AbyssCacheId_ES_PortAuth') else [])
if not anchors:
    avoid=[a for a in allactors if any(str(t).startswith(('AbyssSite_','AbyssPlayerSpawn','AbyssCache','AbyssHunter')) for t in a.tags)]
    position=None
    buildings=json.loads((Path.home()/'SeaHarbor20261127/scene.json').read_text())['buildings']
    for x,y in [(200,18000),(450,17700),(700,17500),(-100,17600)]:
        if any((a.get_actor_location().x-x)**2+(a.get_actor_location().y-y)**2<240**2 for a in avoid):continue
        if any(abs(x-b['center'][0])<b['extent'][0]+80 and abs(y-b['center'][1])<b['extent'][1]+80 for b in buildings):continue
        # Editor commandlet has no initialized physics scene. Runtime probes the floor/clearance.
        position=u.Vector(x,y,4);break
    if position is None:raise RuntimeError('No clear early-path drone position found; map left without new anchor')
    anchor=es.spawn_actor_from_class(u.TargetPoint,position);anchor.set_actor_label('ES_DroneWreck_Recovery');anchor.tags=[u.Name('EscapeSeaDroneWreck')];anchor.set_folder_path('EscapeSea/Drone')
else:position=anchors[0].get_actor_location()
if not u.get_editor_subsystem(u.LevelEditorSubsystem).save_current_level():raise RuntimeError('Map save failed')
(record/'placement.json').write_text(json.dumps({'map':level,'wreck_cm':[position.x,position.y,position.z],'sites_added':0},indent=2))
u.log('DRONE_WRECK_PLACED');u.SystemLibrary.quit_editor()
# [AI] 끝

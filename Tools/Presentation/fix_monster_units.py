"""장어·기간투라·보빗웜 단위 근본 수정: Blender m 원본이 cm로 들어와 100배 작던 메시·스켈레톤·애니메이션을 가져오기 배율 100으로 재임포트.
같은 에셋 경로로 교체(GUID 유지). 전후 뼈 포즈를 JSON으로 남겨 GPU 검증(Tools/QA/gpu_unit_verify.py)에 쓴다.
실행: UnrealEditor-Cmd mama.uproject -run=pythonscript -script=Tools/Presentation/fix_monster_units.py [-- dry]
"""
import json, sys, shutil
from pathlib import Path
import unreal as u

DRY = '-abyssmonsterdry' in u.SystemLibrary.get_command_line().lower() or 'dry' in sys.argv[1:]
RETRY = '-abyssmonsterretry' in u.SystemLibrary.get_command_line().lower()
project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
out = Path.home() / 'SeaQA20261128_Resume' / 'MonsterUnits'; out.mkdir(parents=True, exist_ok=True)
lib, A = u.EditorAssetLibrary, u.AnimationLibrary
u.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.FBX 0')
SPECIES = ['DeepSeaEel', 'Gigantura', 'BobbitWorm']

def anims_of(folder, skeleton):
    return [a for a in (lib.load_asset(p) for p in lib.list_assets(folder, recursive=True))
            if isinstance(a, u.AnimSequence) and a.get_editor_property('skeleton') == skeleton]

def poses(anim):
    names = [str(n) for n in A.get_animation_track_names(anim)]
    frames = max(1, A.get_num_frames(anim))
    picks = sorted({0, frames // 2, frames - 1})
    rows = []
    for f in picks:
        for n in names:
            t = A.get_bone_pose_for_frame(anim, n, f, False)
            q = t.rotation
            rows.append([t.translation.x, t.translation.y, t.translation.z, q.x, q.y, q.z, q.w, t.scale3d.x])
    return {'bones': names, 'frames': picks, 'rows': rows}

def snapshot(tag):
    data = {}
    for s in SPECIES:
        folder = '/Game/IntegratedCity/Monsters/' + s
        mesh = lib.load_asset(folder + '/SK_' + s); skel = mesh.get_editor_property('skeleton')
        b = mesh.get_bounds()
        data[s] = {'extent': [b.box_extent.x, b.box_extent.y, b.box_extent.z],
                   'physics': str(mesh.get_editor_property('physics_asset')),
                   'anims': {a.get_name(): poses(a) for a in anims_of(folder, skel)}}
    (out / (tag + '.json')).write_text(json.dumps(data))
    return data

assert RETRY or not (out/'completed.json').exists(), 'Unit repair already applied; preserve before snapshot'
if RETRY:
    failed=json.loads((out/'gpu_unit_verify.json').read_text())
    assert not failed['ok'] and all(all(abs(r-1)<.001 for r in s['extent_ratio']) for s in failed['species'].values()), 'Retry only the diagnosed unchanged-scale case'
    before=json.loads((out/'before.json').read_text())
else:before = snapshot('before')
# [AI: ChatGPT] 시작 - 단위 보정의 배치·저장 안전성
level='/Game/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2'
assert RETRY or not (out/'completed.json').exists(), 'Unit repair already applied; do not multiply a second time'
editor=u.get_editor_subsystem(u.LevelEditorSubsystem)
assert editor.load_level(level)
actors=u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
wrecks=[a for a in actors if 'ExplorationSwimmer_Wreck' in a.get_actor_label()]
assert len(wrecks)==1, [a.get_actor_label() for a in wrecks]
wreck=wrecks[0];wreck_scale=wreck.get_actor_scale3d()
assert (max(abs(wreck_scale.x),abs(wreck_scale.y),abs(wreck_scale.z))<2 if RETRY else max(abs(wreck_scale.x),abs(wreck_scale.y),abs(wreck_scale.z))>10), 'Unexpected wreck scale; inspect before applying'
# [AI] 끝
plan = []
for s in SPECIES:
    folder = '/Game/IntegratedCity/Monsters/' + s
    mesh = lib.load_asset(folder + '/SK_' + s); skel = mesh.get_editor_property('skeleton')
    src = project / 'Source/SourceArt/IntegratedCity/Monsters' / s / ('SK_' + s + '_Reviewed.fbx')
    anim_map = {}  # 원본 FBX → 애니메이션 에셋 폴더
    for a in anims_of(folder, skel):
        anim_map.setdefault(a.get_editor_property('asset_import_data').get_first_filename(), set()).add(str(a.get_path_name()).rsplit('/', 1)[0])
    plan.append({'species': s, 'mesh_source': str(src), 'anims': {k: sorted(v) for k, v in anim_map.items()}})
u.log('MONSTER_UNIT_PLAN ' + json.dumps(plan))
if DRY:
    u.log('MONSTER_CHECK PASS: dry plan, wreck scale /100 and final skeleton save required'); raise SystemExit

# [AI: ChatGPT] 시작 - 재임포트 전 원본 보존
backup=out/'Backup';backup.mkdir(exist_ok=True)
for species in SPECIES:
    src=project/'Content/IntegratedCity/Monsters'/species
    if RETRY:assert (backup/species).is_dir()
    else:
        assert not (backup/species).exists(), 'Backup exists; inspect partial application before retry'
        shutil.copytree(src,backup/species)
map_file=project/'Content'/Path(level.removeprefix('/Game/')+'.umap')
if not RETRY:shutil.copy2(map_file,backup/map_file.name)
for p in plan:
    assert Path(p['mesh_source']).is_file(),p['mesh_source']
    assert all(Path(a).is_file() for a in p['anims']),p['anims']
# [AI] 끝

tools = u.AssetToolsHelpers.get_asset_tools()
for s, p in zip(SPECIES, plan):
    folder = '/Game/IntegratedCity/Monsters/' + s
    mesh = lib.load_asset(folder + '/SK_' + s); skel = mesh.get_editor_property('skeleton')
    materials = mesh.get_editor_property('materials'); prev = mesh.get_editor_property('asset_import_data')
    desired_scale=prev.get_editor_property('import_uniform_scale')*100
    # Existing-asset FbxFactory reimports before consulting task.options: update its persisted import data.
    prev.set_editor_property('import_uniform_scale',desired_scale)
    for clip in anims_of(folder,skel):clip.get_editor_property('asset_import_data').set_editor_property('import_uniform_scale',desired_scale)
    o = u.FbxImportUI(); o.automated_import_should_detect_type = False
    o.mesh_type_to_import = u.FBXImportType.FBXIT_SKELETAL_MESH; o.import_as_skeletal = True; o.import_mesh = True
    o.import_animations = False; o.import_materials = False; o.import_textures = False; o.create_physics_asset = False; o.skeleton = skel
    d = o.skeletal_mesh_import_data
    for k in ['convert_scene_unit', 'convert_scene', 'import_translation', 'import_rotation']: d.set_editor_property(k, prev.get_editor_property(k))
    d.set_editor_property('import_uniform_scale',desired_scale)
    d.set_editor_property('update_skeleton_reference_pose', True); d.set_editor_property('import_morph_targets', True)
    t = u.AssetImportTask(); t.filename = p['mesh_source']; t.destination_path = folder; t.destination_name = 'SK_' + s
    t.automated = True; t.replace_existing = True; t.replace_existing_settings = True; t.options = o; t.factory = u.FbxFactory(); t.save = False
    tools.import_asset_tasks([t])
    mesh = lib.load_asset(folder + '/SK_' + s)
    assert mesh.get_editor_property('skeleton') == skel, 'skeleton replaced ' + s
    mesh.set_editor_property('materials', materials)
    if mesh.get_editor_property('physics_asset'):  # 충돌은 꺼져 있고, 1/100 크기 물리 에셋이 경계를 작게 만들던 원인
        mesh.set_editor_property('physics_asset', None)
    assert lib.save_loaded_asset(mesh, False) and lib.save_loaded_asset(skel, False)
    for anim_src, folders in p['anims'].items():
        assert len(folders) == 1 and Path(anim_src).is_file(), (s, anim_src, folders); anim_folder = folders[0]
        ao = u.FbxImportUI(); ao.automated_import_should_detect_type = False
        ao.mesh_type_to_import = u.FBXImportType.FBXIT_ANIMATION; ao.import_as_skeletal = True; ao.import_mesh = False
        ao.import_animations = True; ao.import_materials = False; ao.import_textures = False; ao.skeleton = skel
        ad = ao.anim_sequence_import_data
        ad.set_editor_property('convert_scene_unit', prev.get_editor_property('convert_scene_unit'))
        ad.set_editor_property('import_uniform_scale',desired_scale)
        at = u.AssetImportTask(); at.filename = anim_src; at.destination_path = anim_folder
        at.automated = True; at.replace_existing = True; at.replace_existing_settings = True; at.options = ao; at.factory = u.FbxFactory(); at.save = True
        tools.import_asset_tasks([at])
    # [AI: ChatGPT] 시작 - 애니메이션이 갱신한 스켈레톤 저장
    assert lib.save_loaded_asset(skel, False)
    # [AI] 끝

# [AI: ChatGPT] 시작 - 난파선의 중복 배율 보정 제거
if not RETRY:wreck.set_actor_scale3d(u.Vector(wreck_scale.x/100,wreck_scale.y/100,wreck_scale.z/100))
assert editor.save_current_level()
# [AI] 끝
after = snapshot('after')
u.log('MONSTER_UNIT_FIXED ' + json.dumps({s: {'before': before[s]['extent'], 'after': after[s]['extent'], 'anims': len(after[s]['anims'])} for s in SPECIES}))
if not RETRY:(out/'completed.json').write_text(json.dumps({'wreck_scale_before':[wreck_scale.x,wreck_scale.y,wreck_scale.z],'wreck_scale_after':[wreck_scale.x/100,wreck_scale.y/100,wreck_scale.z/100]}))
u.log('MONSTER_CHECK PASS: mesh, animation, final skeleton and compensated wreck placement saved')

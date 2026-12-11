"""GitHub UnderwaterHideSeek_Assets d35ab7c(2026-11-30) 반영: 등각류·기간투라 동작 v5, 크라켄 v6(가중치+11동작), 새 생물 악마불가사리·바다거미, 다이버 B 메시.
- 기존 클립은 경로·이름을 유지하고 뼈 트랙만 원본으로 교체(레벨/코드 참조 유지). 새 테이크는 기존 이름 규칙으로 저장.
- 입력 FBX: ~/SeaQA20261207/cm/SK_*.fbx (bake_cm_fbx_blender.py로 cm 실값 변환, CUDA로 원본과 동일 확인), 다이버 B는 원본 그대로.
- 잠수부 동작은 reimport_git_rigs.py -abyssdiveronly로 따로 반영.
실행: UnrealEditor-Cmd mama.uproject -run=pythonscript -script=Tools/Presentation/apply_github_update_20261207.py
"""
import re
from pathlib import Path
import unreal as u

lib, A = u.EditorAssetLibrary, u.AnimationLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
u.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.FBX 0')
CM = Path.home() / 'SeaQA20261207' / 'cm'
GIT = Path.home() / 'SeaQA20261207' / 'GitAssets'
CLIP = re.compile(r'(IS|GT|KR|SF|SS)_[A-Za-z]+$')
ROOT = '/Game/IntegratedCity/Monsters/'

def opts(skeleton, mesh, anims, materials=False):
    o = u.FbxImportUI(); o.automated_import_should_detect_type = False
    o.mesh_type_to_import = u.FBXImportType.FBXIT_SKELETAL_MESH if mesh else u.FBXImportType.FBXIT_ANIMATION
    o.import_as_skeletal = True; o.import_mesh = mesh; o.import_animations = anims
    o.import_materials = materials; o.import_textures = materials; o.create_physics_asset = False
    if skeleton: o.skeleton = skeleton
    for d in (o.skeletal_mesh_import_data, o.anim_sequence_import_data):
        d.set_editor_property('convert_scene', True); d.set_editor_property('convert_scene_unit', True); d.set_editor_property('import_uniform_scale', 1.0)
    return o

def run(src, dest, name, o):
    t = u.AssetImportTask(); t.filename = str(src); t.destination_path = dest; t.destination_name = name
    t.automated = True; t.replace_existing = True; t.replace_existing_settings = True; t.options = o; t.factory = u.FbxFactory(); t.save = False
    tools.import_asset_tasks([t])

def clips(folder, skel):
    out = [lib.load_asset(p) for p in lib.list_assets(folder, recursive=True, include_folder=False)]
    return {CLIP.search(a.get_name()).group(0): a for a in out
            if isinstance(a, u.AnimSequence) and a.get_editor_property('skeleton') == skel and CLIP.search(a.get_name())}

def copy_tracks(src, dst):
    n = A.get_num_frames(src); c = dst.get_editor_property('controller')
    c.open_bracket(u.Text('GitHub 원본 동작으로 교체'), False)
    c.set_frame_rate(u.FrameRate(24, 1), False); c.set_number_of_frames(u.FrameNumber(n), False)
    for b in [str(x) for x in A.get_animation_track_names(src)]:
        ks = [A.get_bone_pose_for_frame(src, b, f, False) for f in range(n + 1)]
        c.add_bone_curve(b, False)
        assert c.set_bone_track_keys(b, [k.translation for k in ks], [k.rotation for k in ks], [k.scale3d for k in ks], False), (dst.get_name(), b)
    c.close_bracket(False)

# 1) 기존 몬스터: 동작 교체(+크라켄 메시 가중치)
for sp, with_mesh in [('GiantIsopod', False), ('Gigantura', False), ('Kraken', True)]:
    folder = ROOT + sp; mesh = lib.load_asset(folder + '/SK_' + sp); skel = mesh.get_editor_property('skeleton')
    old = clips(folder, skel); prefix = next(iter(old.values())).get_name()
    prefix = prefix[:CLIP.search(prefix).start()]
    if with_mesh:
        materials = mesh.get_editor_property('materials'); physics = mesh.get_editor_property('physics_asset')
        d = mesh.get_editor_property('asset_import_data'); d.set_editor_property('convert_scene_unit', True); d.set_editor_property('import_uniform_scale', 1.0)
        run(CM / ('SK_' + sp + '.fbx'), folder, 'SK_' + sp, opts(skel, True, False))
        mesh = lib.load_asset(folder + '/SK_' + sp); assert mesh.get_editor_property('skeleton') == skel
        mesh.set_editor_property('materials', materials); mesh.set_editor_property('physics_asset', physics)
        lib.save_loaded_asset(mesh, False)
        u.log('GH_MESH %s extent=%s' % (sp, mesh.get_bounds().box_extent))
    tmp = '/Game/IntegratedCity/_GitImport/' + sp
    run(CM / ('SK_' + sp + '.fbx'), tmp, 'SK_' + sp, opts(skel, False, True))
    fresh = clips(tmp, skel)
    for key, n in fresh.items():
        if key in old:
            copy_tracks(n, old[key]); lib.save_loaded_asset(old[key], False); u.log('GH_CLIP_UPDATED %s %d' % (old[key].get_name(), A.get_num_frames(n) + 1))
        else:
            target = folder + '/' + prefix + key
            assert lib.rename_asset(n.get_path_name().split('.')[0], target), target
            lib.save_asset(target, False); u.log('GH_CLIP_ADDED %s' % target)

# 2) 새 생물: 새 스켈레톤·재질·텍스처로 임포트
for sp in ['GiantStarfish', 'SeaSpider']:
    folder = ROOT + sp
    run(CM / ('SK_' + sp + '.fbx'), folder, 'SK_' + sp, opts(None, True, True, materials=True))
    mesh = lib.load_asset(folder + '/SK_' + sp); assert mesh, sp
    for p in lib.list_assets(folder, recursive=True, include_folder=False): lib.save_asset(p, False)
    names = sorted(a.split('.')[-1] for a in lib.list_assets(folder, recursive=True, include_folder=False))
    u.log('GH_NEW %s extent=%s assets=%s' % (sp, mesh.get_bounds().box_extent, names))

# 3) 다이버 B: 메시만, 잠수부 스켈레톤 공유(원본 README 지침)
skel = lib.load_asset('/Game/IntegratedCity/Player/Meshes/SK_Diver_Skeleton')
run(GIT / 'SK_DiverB.fbx', '/Game/IntegratedCity/Player/DiverB', 'SK_DiverB', opts(skel, True, False, materials=True))
mb = lib.load_asset('/Game/IntegratedCity/Player/DiverB/SK_DiverB')
if mb and mb.get_editor_property('skeleton') == skel:
    for p in lib.list_assets('/Game/IntegratedCity/Player/DiverB', recursive=True, include_folder=False): lib.save_asset(p, False)
    u.log('GH_DIVERB extent=%s' % mb.get_bounds().box_extent)
else:
    u.log_warning('GH_DIVERB_FAILED')
u.log('GH_UPDATE_DONE')

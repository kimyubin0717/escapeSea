"""GitHub 원본 리깅 FBX(UnderwaterHideSeek_Assets)로 장어·기간투라·보빗웜 메시+뼈+애니, 잠수부 애니 15개를 같은 경로에 덮어쓴다.
원인: 이 셋은 convert_scene_unit=False로 들어와 1/100 크기, 잠수부 수영 클립도 이동값이 1/100이었다.
방법: 기존 에셋의 저장된 임포트 설정에 convert_scene_unit=True를 넣고 같은 경로로 재임포트(경로·참조·GUID 유지).
(consolidate 방식은 기존 파일 이동 실패로 포기.) 입력 FBX: Source/SourceArt/.../SK_*.fbx(GitHub 원본으로 덮어쓴 파일)
백업: ~/SeaQA20261128_Resume/GitRigQA/ContentBackup, OldFBX
실행: UnrealEditor-Cmd mama.uproject -run=pythonscript -script=Tools/Presentation/reimport_git_rigs.py
"""
import re
from pathlib import Path
import unreal as u

lib = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
art = project / 'Source/SourceArt/IntegratedCity'
u.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.FBX 0')
CLIP = re.compile(r'(EEL|GT|BW|DV)_[A-Za-z_]+$')

def unit_on(data):
    data.set_editor_property('convert_scene', True); data.set_editor_property('convert_scene_unit', True)
    data.set_editor_property('import_uniform_scale', 1.0)

def run(src, dest, name, skeleton, mesh):
    o = u.FbxImportUI(); o.automated_import_should_detect_type = False
    o.mesh_type_to_import = u.FBXImportType.FBXIT_SKELETAL_MESH if mesh else u.FBXImportType.FBXIT_ANIMATION
    o.import_as_skeletal = True; o.import_mesh = mesh; o.import_animations = not mesh
    o.import_materials = False; o.import_textures = False; o.create_physics_asset = False; o.skeleton = skeleton
    unit_on(o.skeletal_mesh_import_data); unit_on(o.anim_sequence_import_data)
    o.skeletal_mesh_import_data.set_editor_property('update_skeleton_reference_pose', True)
    t = u.AssetImportTask(); t.filename = str(src); t.destination_path = dest; t.destination_name = name
    t.automated = True; t.replace_existing = True; t.replace_existing_settings = True; t.options = o; t.factory = u.FbxFactory(); t.save = False
    tools.import_asset_tasks([t])

def anims(folder, skeleton):
    out = [lib.load_asset(p) for p in lib.list_assets(folder, recursive=True, include_folder=False)]
    return [a for a in out if isinstance(a, u.AnimSequence) and a.get_editor_property('skeleton') == skeleton]

DIVER_ONLY = '-abyssdiveronly' in u.SystemLibrary.get_command_line().lower()
jobs = [] if DIVER_ONLY else [(sp,'/Game/IntegratedCity/Monsters/' + sp, art / 'Monsters' / sp / ('SK_' + sp + '.fbx'), True) for sp in ['DeepSeaEel', 'Gigantura', 'BobbitWorm']]
jobs.append(('Diver', '/Game/IntegratedCity/Player/Meshes', art / 'Player/SK_Diver.fbx', False))
for sp, folder, src, with_mesh in jobs:
    mesh = lib.load_asset(folder + '/SK_' + sp); skel = mesh.get_editor_property('skeleton')
    materials = mesh.get_editor_property('materials')
    if with_mesh:
        unit_on(mesh.get_editor_property('asset_import_data'))
        run(src, folder, 'SK_' + sp, skel, True)
        mesh = lib.load_asset(folder + '/SK_' + sp)
        assert mesh.get_editor_property('skeleton') == skel
        mesh.set_editor_property('materials', materials); mesh.set_editor_property('physics_asset', None)
        u.log('GIT_RIG_MESH %s extent=%s' % (sp, mesh.get_bounds().box_extent))
    # 클립은 FBX 테이크마다 기존 이름의 폴더에 같은 이름으로 들어가야 한다: 기존 클립별로 폴더를 묶어 그 폴더에 재임포트.
    clips = anims(folder if with_mesh else '/Game/IntegratedCity/Player', skel)
    clips = [c for c in clips if CLIP.search(c.get_name()) and '/Actions/' not in c.get_path_name()]
    # 새 클립은 임시 폴더에 메모리로만 임포트(저장 안 함) → 뼈 트랙을 기존 클립 에셋에 그대로 복사(경로·이름 유지).
    tmp = '/Game/IntegratedCity/_GitImport/' + sp
    run(src, tmp, 'SK_' + sp, skel, False)
    fresh = {CLIP.search(a.get_name()).group(0): a for a in anims(tmp, skel) if CLIP.search(a.get_name())}
    assert fresh, sp
    A = u.AnimationLibrary
    for c in clips:
        key = CLIP.search(c.get_name()).group(0); n = fresh.get(key)
        if not n: u.log_warning('GIT_RIG_NO_TAKE %s' % c.get_name()); continue
        frames = A.get_num_frames(n); bones = [str(b) for b in A.get_animation_track_names(n)]
        ctrl = c.get_editor_property('controller')
        ctrl.open_bracket(u.Text('GitHub 원본으로 교체'), False)
        ctrl.set_frame_rate(u.FrameRate(24, 1), False)  # 원본 6종 모두 24fps
        ctrl.set_number_of_frames(u.FrameNumber(frames), False)
        for b in bones:
            ks = [A.get_bone_pose_for_frame(n, b, f, False) for f in range(frames + 1)]
            ctrl.add_bone_curve(b, False)
            assert ctrl.set_bone_track_keys(b, [k.translation for k in ks], [k.rotation for k in ks], [k.scale3d for k in ks], False), (c.get_name(), b)
        ctrl.close_bracket(False)
        d = c.get_editor_property('asset_import_data'); unit_on(d)
        u.log('GIT_RIG_CLIP %s frames=%d bones=%d' % (c.get_name(), frames + 1, len(bones)))
    for p in lib.list_assets(folder, recursive=True, include_folder=False): lib.save_asset(p, True)
    if not with_mesh:
        for p in lib.list_assets('/Game/IntegratedCity/Player', recursive=False, include_folder=False): lib.save_asset(p, True)
    u.log('GIT_RIG_REIMPORTED %s clips=%d' % (sp, len(clips)))
u.log('GIT_RIG_REIMPORT_DONE')

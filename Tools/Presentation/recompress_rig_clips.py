"""재임포트한 잠수부·몬스터 클립의 압축 데이터를 다시 만든다. 압축본에 root 배율 100이 남아 게임에서 100배로 보이던 문제.
원본·Raw 평가는 정상이고 압축 평가만 root_s=100이었다. 압축 후 COMPRESSED 평가로 검증하고 저장한다.
실행: UnrealEditor-Cmd mama.uproject -run=pythonscript -script=Tools/Presentation/recompress_rig_clips.py
"""
import unreal as u
lib, P, A = u.EditorAssetLibrary, u.AnimPoseExtensions, u.AnimationLibrary
u.log('RECOMPRESS_API ' + str([x for x in dir(A) if 'compress' in x.lower()] + [x for x in dir(u.AnimSequence) if 'compress' in x.lower()]))
folders = ['/Game/IntegratedCity/Player/Meshes'] + ['/Game/IntegratedCity/Monsters/' + s for s in ['DeepSeaEel', 'Gigantura', 'BobbitWorm', 'GiantIsopod', 'Kraken']] + ['/Game/IntegratedCity/Player/Actions']
def root_scale(a, et):
    o = u.AnimPoseEvaluationOptions(); o.evaluation_type = et
    pose = P.get_anim_pose_at_frame(a, 1, o); names = [str(n) for n in P.get_bone_names(pose)]
    return max(abs(P.get_bone_pose(pose, n, u.AnimPoseSpaces.LOCAL).scale3d.x - P.get_bone_pose(P.get_anim_pose_at_frame(a, 1, u.AnimPoseEvaluationOptions()), n, u.AnimPoseSpaces.LOCAL).scale3d.x) for n in names)
bad = 0
for f in folders:
    for p in lib.list_assets(f, recursive=True, include_folder=False):
        a = lib.load_asset(p)
        if not isinstance(a, u.AnimSequence): continue
        before = root_scale(a, u.AnimDataEvalType.COMPRESSED)
        if before < 1e-3: continue
        settings = a.get_editor_property('bone_compression_settings')
        # 압축 키를 바꿔 DDC의 옛 압축본을 쓰지 않게: 프레임 스트리핑 토글 후 원복
        a.modify(); a.set_editor_property('allow_frame_stripping', not a.get_editor_property('allow_frame_stripping'))
        a.set_editor_property('allow_frame_stripping', not a.get_editor_property('allow_frame_stripping'))
        if hasattr(A, 'request_anim_compression'): A.request_anim_compression(a, u.AnimationCompressionParams() if hasattr(u, 'AnimationCompressionParams') else None)
        elif hasattr(a, 'request_sync_anim_recompression'): a.request_sync_anim_recompression()
        after = root_scale(a, u.AnimDataEvalType.COMPRESSED)
        ok = after < 1e-3
        if ok: lib.save_loaded_asset(a, False)
        else: bad += 1
        u.log('RECOMPRESS %s before=%.3f after=%.3f %s' % (a.get_name(), before, after, 'OK' if ok else 'STILL_BAD'))
u.log('RECOMPRESS_DONE bad=%d' % bad)

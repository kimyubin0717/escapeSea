"""잠수부 수영·행동 클립의 root 트랙을 지우고 배율 1로 다시 쓴다.
예전 미터 클립은 root 배율 100으로 cm처럼 보이게 했고, 원본 교체 후에도 압축본에 그 배율이 남아 게임에서 100배로 보였다.
실행: UnrealEditor-Cmd mama.uproject -run=pythonscript -script=Tools/Presentation/reset_diver_root_track.py
"""
import unreal as u
lib, P, A = u.EditorAssetLibrary, u.AnimPoseExtensions, u.AnimationLibrary
def worst(a):
    o = u.AnimPoseEvaluationOptions(); o.evaluation_type = u.AnimDataEvalType.COMPRESSED
    return max(abs(P.get_bone_pose(P.get_anim_pose_at_frame(a, f, o), 'root', u.AnimPoseSpaces.LOCAL).scale3d.x - 1) for f in range(A.get_num_frames(a)))
bad = 0
for p in lib.list_assets('/Game/IntegratedCity/Player/Meshes', include_folder=False):
    a = lib.load_asset(p)
    if not isinstance(a, u.AnimSequence): continue
    n = A.get_num_frames(a)
    keys = [A.get_bone_pose_for_frame(a, 'root', f, False) for f in range(n + 1)]
    c = a.get_editor_property('controller')
    c.open_bracket(u.Text('root 배율 1로 재설정'), False)
    c.remove_bone_track('root', False)
    c.add_bone_curve('root', False)
    assert c.set_bone_track_keys('root', [k.translation for k in keys], [k.rotation for k in keys], [u.Vector(1, 1, 1)] * (n + 1), False)
    c.close_bracket(False)
    w = worst(a)
    if w < 1e-3: lib.save_loaded_asset(a, False)
    else: bad += 1
    u.log('ROOT_RESET %s frames=%d compressed_root_scale_err=%.3f' % (a.get_name(), n + 1, w))
u.log('ROOT_RESET_DONE bad=%d' % bad)

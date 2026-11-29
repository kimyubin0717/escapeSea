"""DV_GroundPickup 골반 트랙을 블렌더 원본(Diver_GameplayActions.blend의 DV_GroundPickup) 값으로 맞춘다.
원인: repair_ground_actions.py가 미터 단위 스켈레톤에 골반 내림을 -30(cm 가정)으로 넣어 30m 가라앉았다. 원본은 0.41m.
블렌더 골반 로컬 Y(아래가 -) → 언리얼 골반 로컬 Y(아래가 +)로 부호만 바꿔 휴식값에 더한다. 회전·다른 뼈는 그대로.
입력: ~/SeaQA20261128_Resume/RigQA/blender_pickup_pelvis.json (블렌더 MCP로 추출)
실행: UnrealEditor-Cmd mama.uproject -run=pythonscript -script=Tools/Presentation/fix_ground_pickup.py
"""
import json, shutil
from pathlib import Path
import unreal as u

lib, A = u.EditorAssetLibrary, u.AnimationLibrary
path = '/Game/IntegratedCity/Player/Actions/DV_GroundPickup'
project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
rig = Path.home() / 'SeaQA20261128_Resume' / 'RigQA'
backup = rig / 'DV_GroundPickup.before.uasset'
if not backup.exists(): shutil.copy2(project / 'Content/IntegratedCity/Player/Actions/DV_GroundPickup.uasset', backup)
blender = json.loads((rig / 'blender_pickup_pelvis.json').read_text())['pelvis_location']
anim = lib.load_asset(path)
n = A.get_num_frames(anim)
keys = [A.get_bone_pose_for_frame(anim, 'pelvis', f, False) for f in range(n + 1)]
skel = anim.get_editor_property('skeleton')
rest = u.AnimPoseExtensions.get_bone_pose(u.AnimPoseExtensions.get_reference_pose(skel), 'pelvis', u.AnimPoseSpaces.LOCAL).translation
k = rest.length() / 0.95  # 스켈레톤 로컬 단위: 미터면 1, cm면 100
assert len(blender) == n + 1, (len(blender), n + 1)
pos = [u.Vector(rest.x, rest.y - b[1] * k, rest.z) for b in blender]
ctrl = anim.get_editor_property('controller')
ctrl.open_bracket(u.Text('Match pelvis to Blender source'), True)
assert ctrl.set_bone_track_keys('pelvis', pos, [k.rotation for k in keys], [k.scale3d for k in keys], True)
ctrl.close_bracket(True)
assert lib.save_loaded_asset(anim, False)
anim = lib.load_asset(path)
got = [A.get_bone_pose_for_frame(anim, 'pelvis', f, False).translation.y for f in range(n + 1)]
(rig / 'unreal_pickup_pelvis.json').write_text(json.dumps({'pelvis_y': got, 'rest_y': rest.y}))
u.log('GROUND_PICKUP_FIXED frames=%d min_delta=%.4f max_delta=%.4f' % (n + 1, min(g - rest.y for g in got), max(g - rest.y for g in got)))

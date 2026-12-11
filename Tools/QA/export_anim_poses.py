"""잠수부·몬스터 전체 애니메이션의 모든 프레임 뼈 위치(컴포넌트 공간)를 JSON으로 내보낸다. GPU 검사(gpu_rig_qa.py)용.
실행: UnrealEditor-Cmd mama.uproject -run=pythonscript -script=Tools/QA/export_anim_poses.py
"""
import json
from pathlib import Path
import unreal as u

out = Path.home() / 'SeaQA20261128_Resume' / 'RigQA'; out.mkdir(parents=True, exist_ok=True)
lib, P = u.EditorAssetLibrary, u.AnimPoseExtensions
FOLDERS = {'Diver': '/Game/IntegratedCity/Player', 'DeepSeaEel': '/Game/IntegratedCity/Monsters/DeepSeaEel',
           'Gigantura': '/Game/IntegratedCity/Monsters/Gigantura', 'GiantIsopod': '/Game/IntegratedCity/Monsters/GiantIsopod',
           'Kraken': '/Game/IntegratedCity/Monsters/Kraken', 'BobbitWorm': '/Game/IntegratedCity/Monsters/BobbitWorm',
           'GiantStarfish': '/Game/IntegratedCity/Monsters/GiantStarfish', 'SeaSpider': '/Game/IntegratedCity/Monsters/SeaSpider'}
opts = u.AnimPoseEvaluationOptions()
data = {}
for kind, folder in FOLDERS.items():
    clips = [a for a in (lib.load_asset(p) for p in lib.list_assets(folder, recursive=True)) if isinstance(a, u.AnimSequence)]
    for a in clips:
        skel = a.get_editor_property('skeleton')
        frames = u.AnimationLibrary.get_num_frames(a)
        ref = P.get_reference_pose(skel)
        bones = [str(b) for b in P.get_bone_names(ref)]
        parents = [str(P.get_parent_bone_name(ref, b)) if hasattr(P, 'get_parent_bone_name') else '' for b in bones]
        refpos = [[t.translation.x, t.translation.y, t.translation.z] for t in (P.get_bone_pose(ref, b, u.AnimPoseSpaces.WORLD) for b in bones)]
        rows = []
        for f in range(max(1, frames + 1)):
            pose = P.get_anim_pose_at_frame(a, f, opts)
            rows.append([[t.translation.x, t.translation.y, t.translation.z] for t in (P.get_bone_pose(pose, b, u.AnimPoseSpaces.WORLD) for b in bones)])
        data[a.get_path_name()] = {'kind': kind, 'skeleton': skel.get_path_name(), 'fps': float(a.get_editor_property('sampling_frame_rate').numerator) if hasattr(a, 'sampling_frame_rate') else 30.0,
                                   'length': a.get_play_length(), 'bones': bones, 'parents': parents, 'ref': refpos, 'frames': rows}
        u.log('RIG_EXPORT %s frames=%d bones=%d' % (a.get_name(), len(rows), len(bones)))
(out / 'anim_poses.json').write_text(json.dumps(data))
u.log('RIG_EXPORT_DONE clips=%d' % len(data))

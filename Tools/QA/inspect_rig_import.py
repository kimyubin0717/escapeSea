"""리깅 6종의 언리얼 임포트 설정·메시 경계·스켈레톤 크기를 읽기만 한다(저장 없음).
실행: UnrealEditor-Cmd mama.uproject -run=pythonscript -script=Tools/QA/inspect_rig_import.py
"""
import json
from pathlib import Path
import unreal as u
lib, P = u.EditorAssetLibrary, u.AnimPoseExtensions
rows = {}
for sp, path in [('Diver', '/Game/IntegratedCity/Player/Meshes/SK_Diver')] + [(s, '/Game/IntegratedCity/Monsters/%s/SK_%s' % (s, s)) for s in ['DeepSeaEel', 'Gigantura', 'GiantIsopod', 'Kraken', 'BobbitWorm']]:
    m = lib.load_asset(path); sk = m.get_editor_property('skeleton'); d = m.get_editor_property('asset_import_data')
    keys = ['convert_scene', 'convert_scene_unit', 'force_front_x_axis', 'import_uniform_scale', 'import_translation', 'import_rotation']
    ref = P.get_reference_pose(sk); names = [str(n) for n in P.get_bone_names(ref)]
    w = [P.get_bone_pose(ref, n, u.AnimPoseSpaces.WORLD).translation for n in names]
    span = max(max(abs(a.x - b.x), abs(a.y - b.y), abs(a.z - b.z)) for a in w for b in w[:1])
    anims = [lib.load_asset(p) for p in lib.list_assets(path.rsplit('/', 1)[0], recursive=True)]
    anims = [a for a in anims if isinstance(a, u.AnimSequence) and a.get_editor_property('skeleton') == sk]
    ad = anims[0].get_editor_property('asset_import_data') if anims else None
    b = m.get_bounds().box_extent
    rows[sp] = {'source': d.get_first_filename(), 'mesh': {k: str(d.get_editor_property(k)) for k in keys},
                'anim_source': ad.get_first_filename() if ad else None,
                'anim': {k: str(ad.get_editor_property(k)) for k in ['convert_scene', 'convert_scene_unit', 'import_uniform_scale']} if ad else None,
                'mesh_extent_cm': [round(b.x, 2), round(b.y, 2), round(b.z, 2)], 'skeleton': sk.get_path_name(),
                'skeleton_span_from_root_cm': round(span, 3), 'anims': len(anims),
                'anim_sources': sorted({a.get_editor_property('asset_import_data').get_first_filename().split('/')[-1] for a in anims})}
out = Path.home() / 'SeaQA20261128_Resume' / 'GitRigQA' / 'unreal_import.json'
out.write_text(json.dumps(rows, indent=1, ensure_ascii=False))
u.log('RIG_IMPORT_INSPECT_DONE')

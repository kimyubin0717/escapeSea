"""새 바닥 술래(악마불가사리·바다거미)가 AbyssExploration.cpp 경로와 BindCreatureAnimation 접두사 규칙(Idle/Search/Attack)으로 모두 찾아지는지 확인.
실행: UnrealEditor-Cmd mama.uproject -run=pythonscript -script=Tools/QA/check_new_crawlers.py
"""
import unreal as u
lib = u.EditorAssetLibrary
bad = 0
for sp, walk in [('GiantIsopod', 'SK_GiantIsopod_Anim_Armature_IS_Walk'), ('GiantStarfish', 'SK_GiantStarfish_Anim_Armature_Armature_Armature_SF_Walk'),
                 ('SeaSpider', 'SK_SeaSpider_Anim_Armature_Armature_Armature_SS_Walk')]:
    folder = '/Game/IntegratedCity/Monsters/' + sp
    mesh = lib.load_asset(folder + '/SK_' + sp); w = lib.load_asset(folder + '/' + walk)
    prefix = folder + '/' + walk[:walk.rfind('_') + 1]
    found = {k: bool(lib.does_asset_exist(prefix + k)) for k in ['Idle', 'Search', 'Attack']}
    ok = bool(mesh and w and w.get_editor_property('skeleton') == mesh.get_editor_property('skeleton') and all(found.values()))
    mats = [str(m.get_editor_property('material_interface').get_name()) if m.get_editor_property('material_interface') else None for m in mesh.get_editor_property('materials')] if mesh else []
    bad += not ok
    u.log('CRAWLER_CHECK %s ok=%s extent=%s walk_len=%.2f sets=%s materials=%s' % (sp, ok, mesh.get_bounds().box_extent if mesh else None, w.get_play_length() if w else -1, found, mats))
u.log('CRAWLER_CHECK_DONE bad=%d' % bad)

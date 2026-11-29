"""재임포트한 클립에 남은 예전(미터) 리타깃 기준 자세를 현재 메시 기준으로 갱신.
증상: 잠수부 Hit 등 재생 시 몸통 9,400cm(×100). 클립에 저장된 원본 기준 자세가 0.95 단위로 남아 AnimationScaled 뼈 이동이 100배.
실행: UnrealEditor-Cmd mama.uproject -run=pythonscript -script=Tools/Presentation/refresh_retarget_source.py
"""
import unreal as u
lib = u.EditorAssetLibrary
targets = [('/Game/IntegratedCity/Player/Meshes/SK_Diver', '/Game/IntegratedCity/Player')] + \
          [('/Game/IntegratedCity/Monsters/%s/SK_%s' % (s, s), '/Game/IntegratedCity/Monsters/' + s) for s in ['DeepSeaEel', 'Gigantura', 'BobbitWorm']]
for mesh_path, folder in targets:
    mesh = lib.load_asset(mesh_path); skel = mesh.get_editor_property('skeleton')
    for p in lib.list_assets(folder, recursive=True, include_folder=False):
        a = lib.load_asset(p)
        if not isinstance(a, u.AnimSequence) or a.get_editor_property('skeleton') != skel: continue
        before = (str(a.get_editor_property('retarget_source')), str(a.get_editor_property('retarget_source_asset')))
        a.set_editor_property('retarget_source_asset', None)
        a.set_editor_property('retarget_source_asset', mesh)
        lib.save_loaded_asset(a, False)
        u.log('RETARGET_SOURCE %s before=%s' % (a.get_name(), before))
u.log('RETARGET_SOURCE_DONE')

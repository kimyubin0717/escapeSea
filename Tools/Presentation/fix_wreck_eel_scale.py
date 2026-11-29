"""난파선 장어 배치 배율 73.455는 1/100 크기 장어 보정값이었다. reimport_git_rigs.py로 정상 크기가 된 뒤 ÷100.
실행: UnrealEditor-Cmd mama.uproject -run=pythonscript -script=Tools/Presentation/fix_wreck_eel_scale.py
"""
import unreal as u
level = '/Game/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2'
editor = u.get_editor_subsystem(u.LevelEditorSubsystem); assert editor.load_level(level)
n = 0
for a in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors():
    s = a.get_actor_scale3d()
    if 'ExplorationSwimmer_Wreck' in a.get_actor_label() and s.x > 10:
        a.set_actor_scale3d(u.Vector(s.x / 100, s.y / 100, s.z / 100)); n += 1
        u.log('WRECK_SCALE_FIXED %s %.4f' % (a.get_actor_label(), s.x / 100))
assert n == 1, n
assert editor.save_current_level()
u.log('WRECK_SCALE_DONE')

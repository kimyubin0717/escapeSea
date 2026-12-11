"""블렌더 헤드리스: FBX 액션별 모든 프레임 뼈 머리 월드 위치(cm) 덤프. gpu_git_vs_unreal.py 입력.
실행: blender -b --factory-startup -P Tools/QA/fbx_bone_dump_blender.py -- <in.fbx> <out.json>
"""
import bpy, sys, json
from pathlib import Path
a = sys.argv[sys.argv.index('--') + 1:]
src, out = Path(a[0]), Path(a[1])
bpy.ops.wm.read_factory_settings(use_empty=True)
assert bpy.ops.import_scene.fbx(filepath=str(src), use_anim=True) == {'FINISHED'}
arm = next(o for o in bpy.data.objects if o.type == 'ARMATURE')
names = [b.name for b in arm.data.bones]
M = arm.matrix_world
def grab(): return [[c * 100 for c in (M @ arm.pose.bones[n].head)] for n in names]
arm.data.pose_position = 'REST'; bpy.context.view_layer.update(); ref = grab(); arm.data.pose_position = 'POSE'
data = {'bones': names, 'ref': ref, 'fps': bpy.context.scene.render.fps, 'actions': {}}
arm.animation_data_create()
for act in bpy.data.actions:
    arm.animation_data.action = act
    if act.slots: arm.animation_data.action_slot = act.slots[0]
    f0, f1 = map(int, act.frame_range); rows = []
    for f in range(f0, f1 + 1):
        bpy.context.scene.frame_set(f); rows.append(grab())
    data['actions'][act.name.split('|')[-1]] = rows
out.write_text(json.dumps(data))
print('@@JSON@@' + json.dumps({'ok': src.name, 'fps': data['fps'], 'actions': {k: len(v) for k, v in data['actions'].items()}}))

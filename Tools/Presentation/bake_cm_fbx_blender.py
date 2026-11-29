"""블렌더 헤드리스: GitHub 원본 FBX(미터)를 뼈·메시·애니 값이 실제 cm인 FBX로 다시 쓴다(단위 계수 1, 루트 배율 1).
언리얼 레거시 FbxFactory는 미터 FBX의 메시만 cm로 바꾸고 뼈·애니 이동값은 미터로 남겨 1/100이 됐다.
실행: blender -b --factory-startup -P Tools/Presentation/bake_cm_fbx_blender.py -- <in.fbx> <out.fbx>
"""
import bpy, sys
a = sys.argv[sys.argv.index('--') + 1:]
src, dst = a[0], a[1]
bpy.ops.wm.read_factory_settings(use_empty=True)
assert bpy.ops.import_scene.fbx(filepath=src, use_anim=True) == {'FINISHED'}
arm = next(o for o in bpy.data.objects if o.type == 'ARMATURE')
objs = [arm] + [o for o in bpy.data.objects if o.type == 'MESH']
bpy.context.scene.unit_settings.scale_length = 0.01  # 1 BU = 1 cm
arm.scale = [s * 100 for s in arm.scale]
for o in objs: o.location = o.location * (100 if o is arm else 1)
bpy.context.view_layer.update()
with bpy.context.temp_override(selected_editable_objects=objs, selected_objects=objs, active_object=arm, object=arm):
    assert bpy.ops.object.transform_apply(location=False, rotation=False, scale=True, properties=True) == {'FINISHED'}
# 뼈 로컬 이동 커브(pose.bones["x"].location)도 cm로
from bpy_extras import anim_utils
for act in bpy.data.actions:
    for slot in act.slots:
        cb = anim_utils.action_get_channelbag_for_slot(act, slot)
        if not cb: continue
        for fc in cb.fcurves:
            if fc.data_path.endswith('.location') or fc.data_path == 'location':
                for k in fc.keyframe_points:
                    k.co.y *= 100; k.handle_left.y *= 100; k.handle_right.y *= 100
for o in objs: o.select_set(True)
bpy.context.view_layer.objects.active = arm
arm.name = 'Armature'
res = bpy.ops.export_scene.fbx(filepath=dst, use_selection=True, object_types={'MESH', 'ARMATURE'},
    apply_unit_scale=True, apply_scale_options='FBX_SCALE_UNITS', axis_forward='-Z', axis_up='Y',
    mesh_smooth_type='FACE', use_tspace=True, add_leaf_bones=False, use_armature_deform_only=True, armature_nodetype='NULL',
    bake_anim=True, bake_anim_use_all_actions=True, bake_anim_use_nla_strips=False, bake_anim_force_startend_keying=True,
    bake_anim_simplify_factor=0.0)
assert res == {'FINISHED'}
print('@@JSON@@{"ok": "%s", "actions": %d}' % (dst.replace('\\', '/'), len(bpy.data.actions)))

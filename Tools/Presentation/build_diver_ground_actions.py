"""Author two in-place clips on the existing reviewed diver skeleton; no mesh edits."""
import bpy,math
from pathlib import Path
from mathutils import Quaternion,Vector,Matrix

rig=bpy.data.objects['Diver_Rig']
out=Path(bpy.data.filepath).parent/'Actions';out.mkdir(exist_ok=True)
scene=bpy.context.scene;scene.render.fps=30
rig.animation_data_clear()
for clip,end in [('DV_StandIdle',91),('DV_GroundPickup',48)]:
    rig.animation_data_create();rig.animation_data.action=bpy.data.actions.new(clip)
    rig.animation_data.action.use_fake_user=True
    scene.frame_start=1;scene.frame_end=end
    for f in range(1,end+1):
        scene.frame_set(f)
        q=0
        if clip=='DV_GroundPickup':
            keys=[(1,0),(6,.15),(18,1),(24,1),(36,.4),(48,0)]
            for (a,x),(b,y) in zip(keys,keys[1:]):
                if a<=f<=b:
                    t=(f-a)/(b-a);t=t*t*(3-2*t);q=x+(y-x)*t;break
        breath=math.sin((f-1)*math.tau/90)
        for pb in rig.pose.bones:
            pb.matrix_basis=Matrix.Identity(4);pb.rotation_mode='QUATERNION'
            rot=Quaternion()
            def turn(axis,deg):return Quaternion({'X':(1,0,0),'Y':(0,1,0),'Z':(0,0,1)}[axis],math.radians(deg))
            if pb.name.startswith('upperarm_'):
                side=1 if pb.name.endswith('_l') else -1
                rot=turn('X',-35*q)@turn('Y',side*(77-7*q))
            elif pb.name.startswith('lowerarm_'):rot=turn('Z',(-1 if pb.name.endswith('_l') else 1)*(10+18*q))
            elif pb.name.startswith('thigh_'):rot=turn('X',-60*q)
            elif pb.name.startswith('calf_'):rot=turn('X',120*q)
            elif pb.name.startswith('foot_'):rot=turn('X',-60*q)
            elif pb.name=='spine_01':rot=turn('X',32*q+breath*.8)
            elif pb.name=='spine_02':rot=turn('X',8*q+breath*.5)
            rest=pb.bone.matrix_local.to_quaternion()
            pb.rotation_quaternion=rest.inverted()@rot@rest
            if pb.name=='pelvis':pb.location=pb.bone.matrix_local.to_3x3().inverted()@Vector((0,0,-.41*q))
            pb.keyframe_insert('rotation_quaternion',frame=f)
            pb.keyframe_insert('location',frame=f)
            pb.keyframe_insert('scale',frame=f)
    bpy.ops.object.select_all(action='DESELECT');rig.hide_set(False);rig.select_set(True);bpy.context.view_layer.objects.active=rig
    old=rig.name;rig.name='Armature'
    bpy.ops.export_scene.fbx(filepath=str(out/(clip+'.fbx')),use_selection=True,object_types={'ARMATURE'},axis_forward='-Y',axis_up='Z',global_scale=1,apply_unit_scale=True,add_leaf_bones=False,use_armature_deform_only=True,bake_anim=True,bake_anim_use_all_actions=False,bake_anim_use_nla_strips=False,bake_anim_simplify_factor=0)
    rig.name=old
scene.frame_set(1)
bpy.ops.wm.save_as_mainfile(filepath=str(out/'Diver_GameplayActions.blend'))
print('Ground idle and pickup authored and exported. QA deferred by user.')

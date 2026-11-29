"""Export only the repaired mesh against the existing skeleton, without animation keys."""
import bpy
import json
from pathlib import Path

body=bpy.context.active_object
rig=next(m.object for m in body.modifiers if m.type=='ARMATURE')
species=SPECIES
folder=Path(bpy.data.filepath).parent if species!='Diver' else Path.home()/'OneDrive/문서/Unreal Projects/mama/Source/SourceArt/IntegratedCity/Player'
target=folder/('SK_'+species+'_Reviewed.fbx')
for ob in bpy.context.selected_objects:ob.select_set(False)
body.select_set(True);rig.select_set(True)
old_name=rig.name
rig.name='Armature'
rig.data.pose_position='REST'
bpy.context.view_layer.update()
dimensions=body.dimensions.copy()
bones=[b.name for b in rig.data.bones]
result=bpy.ops.export_scene.fbx(filepath=str(target),use_selection=True,object_types={'MESH','ARMATURE'},
    apply_unit_scale=True,apply_scale_options='FBX_SCALE_NONE' if species=='Diver' else 'FBX_SCALE_UNITS',axis_forward='-Z',axis_up='Y',
    mesh_smooth_type='FACE',use_tspace=True,use_triangles=True,add_leaf_bones=False,
    use_armature_deform_only=True,armature_nodetype='NULL',bake_anim=False)
rig.name=old_name
assert result=={'FINISHED'} and target.stat().st_size>1000
before=set(bpy.data.objects)
assert bpy.ops.import_scene.fbx(filepath=str(target),use_anim=False)=={'FINISHED'}
new=[ob for ob in bpy.data.objects if ob not in before]
mesh=next(ob for ob in new if ob.type=='MESH')
arm=next(ob for ob in new if ob.type=='ARMATURE')
arm.data.pose_position='REST';bpy.context.view_layer.update()
assert [b.name for b in arm.data.bones]==bones,'Skeleton hierarchy changed'
assert max(abs(a-b) for a,b in zip(dimensions,mesh.dimensions))<.001,'FBX scale changed'
print(json.dumps({'species':species,'dimensions_m':list(dimensions),'bones':len(bones),'fbx_bytes':target.stat().st_size,'roundtrip':True}))
for ob in new:bpy.data.objects.remove(ob,do_unlink=True)
bpy.context.view_layer.objects.active=body
for ob in bpy.context.selected_objects:ob.select_set(False)
body.select_set(True)
assert bpy.ops.wm.save_as_mainfile(filepath=str(folder/(species+'_Reviewed.blend')))=={'FINISHED'}

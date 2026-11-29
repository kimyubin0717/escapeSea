"""Small editable meshes for restrained underwater interaction effects."""
import bpy
import bmesh
import math
from pathlib import Path

project=Path(__file__).resolve().parents[2]
out=project/'Source/SourceArt/IntegratedCity/Effects'
out.mkdir(exist_ok=True)
col=bpy.data.collections.new('EscapeSea_InteractionFX')
bpy.context.scene.collection.children.link(col)
mat=bpy.data.materials.new('M_FX_Preview')
node=next(n for n in mat.node_tree.nodes if n.type=='BSDF_PRINCIPLED')
node.inputs['Base Color'].default_value=(.15,.65,.42,1)
node.inputs['Emission Color'].default_value=(.15,.65,.42,1)
node.inputs['Emission Strength'].default_value=.6
def mesh(name,verts,faces):
    data=bpy.data.meshes.new(name);data.from_pydata(verts,[],faces);data.update()
    ob=bpy.data.objects.new(name,data);col.objects.link(ob);data.materials.append(mat)
    bpy.ops.object.select_all(action='DESELECT');ob.select_set(True);bpy.context.view_layer.objects.active=ob
    bpy.ops.object.mode_set(mode='EDIT');bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.uv.smart_project(island_margin=.015)
    bpy.ops.object.mode_set(mode='OBJECT')
    bm=bmesh.new();bm.from_mesh(data);bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces));bm.to_mesh(data);bm.free()
    return ob
verts=[]
for z in [-.003,.003]:
    for i in range(8):
        a=math.pi/2+i*math.pi/4;r=.5 if i%2==0 else .11
        verts.append((math.cos(a)*r,math.sin(a)*r,z))
verts.extend([(0,0,-.003),(0,0,.003)])
faces=[]
for i in range(8):
    j=(i+1)%8
    faces.extend([(i,j,j+8,i+8),(16,j,i),(17,i+8,j+8)])
star=mesh('SM_FX_Glint',verts,faces)
verts=[];faces=[];count=48
for i in range(count):
    a=i*math.tau/count
    for r,z in [(.5,-.002),(.465,-.002),(.5,.002),(.465,.002)]:
        verts.append((math.cos(a)*r,math.sin(a)*r,z))
for i in range(count):
    a=i*4;b=((i+1)%count)*4
    faces.extend([(a+2,b+2,b+3,a+3),(a+1,b+1,b,a),(a,b,b+2,a+2),(a+3,b+3,b+1,a+1)])
halo=mesh('SM_FX_GroundHalo',verts,faces)
halo.location.x=1.4
for ob in [star,halo]:ob['Purpose']='Unlit additive in Unreal; no collision or shadows.'
for name in ['Cube','Camera','Light']:
    ob=bpy.data.objects.get(name)
    if ob is not None:bpy.data.objects.remove(ob,do_unlink=True)
bpy.ops.wm.save_as_mainfile(filepath=str(out/'InteractionFX.blend'))
print('Prepared SM_FX_Glint and SM_FX_GroundHalo for QA.')

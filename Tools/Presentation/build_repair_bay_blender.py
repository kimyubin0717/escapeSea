"""Editable repair-bay modules and an authored escape blocking animation."""
import bpy,bmesh,math,json,sys
from pathlib import Path
from mathutils import Matrix,Vector

project=Path(__file__).resolve().parents[2]
out=project/'Source/SourceArt/IntegratedCity/RepairBay';out.mkdir(exist_ok=True)
collection=bpy.data.collections.new('EscapeSea_RepairBay');bpy.context.scene.collection.children.link(collection)
palette=[('M_BaySteel',(.09,.15,.19),.7,.5),('M_BayIvory',(.67,.73,.69),.35,.5),('M_BayAmber',(.86,.43,.065),.35,.48),('M_BayRubber',(.025,.035,.04),0,.8),('M_BaySignal',(.12,.65,.48),.1,.35)]
materials=[]
for name,color,metal,rough in palette:
    mat=bpy.data.materials.get(name) or bpy.data.materials.new(name)
    node=next(n for n in mat.node_tree.nodes if n.type=='BSDF_PRINCIPLED')
    node.inputs['Base Color'].default_value=(*color,1);node.inputs['Metallic'].default_value=metal;node.inputs['Roughness'].default_value=rough
    if name=='M_BaySignal':node.inputs['Emission Color'].default_value=(*color,1);node.inputs['Emission Strength'].default_value=.8
    materials.append(mat)

def cube(bm,center,size,material=0,rotation=0):
    verts=bmesh.ops.create_cube(bm,size=1)['verts']
    transform=Matrix.Translation(center)@Matrix.Rotation(rotation,4,'Z')@Matrix.Diagonal((*size,1))
    for v in verts:v.co=transform@v.co
    for f in {f for v in verts for f in v.link_faces}:f.material_index=material

def cylinder(bm,center,radius,depth,material=0):
    verts=bmesh.ops.create_cone(bm,cap_ends=True,cap_tris=False,segments=16,radius1=radius,radius2=radius,depth=depth)['verts']
    for v in verts:v.co+=Vector(center)
    for f in {f for v in verts for f in v.link_faces}:f.material_index=material

def finish(name,bm,bevel=.025):
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    mesh=bpy.data.meshes.new(name);bm.to_mesh(mesh);bm.free();mesh.update()
    ob=bpy.data.objects.new(name,mesh);collection.objects.link(ob)
    for mat in materials:mesh.materials.append(mat)
    for item in bpy.context.selected_objects:item.select_set(False)
    ob.select_set(True);bpy.context.view_layer.objects.active=ob
    bpy.ops.object.mode_set(mode='EDIT');bpy.ops.mesh.select_all(action='SELECT');bpy.ops.uv.smart_project(island_margin=.015);bpy.ops.object.mode_set(mode='OBJECT')
    mod=ob.modifiers.new('Machined edges','BEVEL');mod.width=bevel;mod.segments=2
    tri=ob.modifiers.new('Export triangles','TRIANGULATE')
    ob['Purpose']='Escape Sea service berth / meters / closed mesh modules'
    return ob

assets=[]
bm=bmesh.new();cube(bm,(0,0,.06),(20,24,.12),0)
for x in [-7.4,7.4]:
    cube(bm,(x,0,.122),(1.7,22,.016),1)
    for y in range(-10,11,2):cube(bm,(x,y,.133),(1.65,.15,.012),2)
for y in [-11.3,11.3]:cube(bm,(0,y,.122),(18,.14,.016),2)
assets.append(finish('SM_RepairBay_Deck',bm,.002))

bm=bmesh.new()
for y in [-8,8]:
    for x in [-8.5,8.5]:
        cube(bm,(x,y,.18),(1.4,1.4,.36),0);cube(bm,(x,y,4.74),(.48,.55,9.12),1)
        cube(bm,(x,y,1.2),(.55,.62,.75),2)
    cube(bm,(0,y,9.08),(17.5,.72,.6),2)
for x in [-8.5,8.5]:cube(bm,(x,0,9.08),(.56,16.7,.42),0)
cube(bm,(0,8,7.75),(11,.22,1.5),0)
cube(bm,(0,7.877,7.75),(10.6,.04,1.12),1)
gantry=finish('SM_RepairBay_Gantry',bm,.035);assets.append(gantry)
for mod in list(gantry.modifiers):bpy.ops.object.modifier_apply(modifier=mod.name)
# Extruded lettering is attached to its sign plate, rather than floating over it.
font=bpy.data.curves.new('RepairBay_Letters','FONT');font.body='NAUTILUS  /  REPAIR';font.align_x='CENTER';font.size=.63;font.extrude=.008;font.bevel_depth=.001
letters=bpy.data.objects.new('RepairBay_Letters',font);collection.objects.link(letters);font.materials.append(materials[0])
letters.location=(0,7.85,7.53);letters.rotation_euler=(math.pi/2,0,0)
for item in bpy.context.selected_objects:item.select_set(False)
letters.select_set(True);bpy.context.view_layer.objects.active=letters;bpy.ops.object.convert(target='MESH')
gantry.select_set(True);bpy.context.view_layer.objects.active=gantry;bpy.ops.object.join()

bm=bmesh.new()
cube(bm,(0,0,.08),(2.3,.95,.16),0)
for x in [-.9,.9]:
    for y in [-.3,.3]:cube(bm,(x,y,.62),(.12,.12,1.08),0)
cube(bm,(0,0,1.14),(2.35,1,.15),1);cube(bm,(0,.38,1.47),(2.3,.15,.65),0)
cube(bm,(-.5,.285,1.53),(.65,.065,.33),4)
cube(bm,(.55,0,1.3),(.6,.5,.3),2)
assets.append(finish('SM_RepairBay_Workbench',bm,.02))

bm=bmesh.new();cube(bm,(0,0,.4),(1.15,.78,.8),0)
for x in [-.5,.5]:cube(bm,(x,0,.41),(.13,.83,.84),2)
cube(bm,(0,0,.84),(1.14,.78,.12),1);cube(bm,(0,-.405,.45),(.32,.08,.24),4)
for v in bm.verts:v.co.z+=.01
assets.append(finish('SM_RepairBay_Crate',bm,.02))

bm=bmesh.new();cube(bm,(0,0,.08),(1.8,.85,.16),0)
for x in [-.6,0,.6]:
    cylinder(bm,(x,0,.69),.22,1.22,1);cylinder(bm,(x,0,1.33),.08,.1,0)
cube(bm,(0,.25,.7),(1.9,.12,.17),2)
assets.append(finish('SM_RepairBay_TankRack',bm,.018))

bm=bmesh.new();cube(bm,(0,0,.22),(.7,.7,.44),0);cube(bm,(0,0,1.45),(.16,.16,2.7),1)
cube(bm,(0,-.05,2.75),(.8,.35,.35),0);cube(bm,(0,-.24,2.75),(.62,.05,.22),4)
assets.append(finish('SM_RepairBay_WorkLight',bm,.02))

bm=bmesh.new();cube(bm,(3.25,0,0),(6.7,.28,.26),1)
for x in [.5,1.5,2.5,3.5,4.5,5.5]:cube(bm,(x,-.146,0),(.28,.018,.29),2)
cylinder(bm,(0,0,0),.27,.36,0)
gate=finish('SM_RepairBay_GateArm',bm,.003);assets.append(gate)

# Preview only: the approved submarine is referenced, not remodeled or re-exported.
before=set(bpy.data.objects)
bpy.ops.import_scene.fbx(filepath=str(project/'Source/SourceArt/IntegratedCity/NautilusMk2/SM_Sub2_Repaired.fbx'),use_anim=False)
boat=[o for o in bpy.data.objects if o not in before]
anchor=bpy.data.objects.new('AN_NautilusDeparture',None);collection.objects.link(anchor)
for ob in boat:ob.parent=anchor
keys=[(0,(0,0,0)),(45,(0,0,0)),(90,(0,0,1.5)),(135,(0,6,17)),(225,(0,42,45))]
for frame,location in keys:anchor.location=location;anchor.keyframe_insert('location',frame=frame)
for ob in [anchor]:
    action=ob.animation_data.action
    for layer in action.layers:
        for strip in layer.strips:
            for bag in strip.channelbags:
                for curve in bag.fcurves:
                    for key in curve.keyframe_points:key.interpolation='BEZIER';key.handle_left_type='AUTO_CLAMPED';key.handle_right_type='AUTO_CLAMPED'
camera_data=bpy.data.cameras.new('EscapePreviewCamera');camera=bpy.data.objects.new('EscapePreviewCamera',camera_data);collection.objects.link(camera)
camera.location=(23,-25,14);camera.rotation_euler=(Vector((0,0,4))-camera.location).to_track_quat('-Z','Y').to_euler();camera_data.lens=32
bpy.context.scene.camera=camera;bpy.context.scene.render.fps=30;bpy.context.scene.frame_start=0;bpy.context.scene.frame_end=225;bpy.context.scene.frame_set(0)
manifest={'assets':[ob.name for ob in assets],'departure':[{'frame':f,'location_m':list(v)} for f,v in keys],'duration':7.5}
(out/'repair_bay.json').write_text(json.dumps(manifest,indent=2))
# Keep the player's prior source scene available; only this new file is saved.
bpy.ops.wm.save_as_mainfile(filepath=str(out/'RepairBay.blend'))
print(json.dumps(manifest))

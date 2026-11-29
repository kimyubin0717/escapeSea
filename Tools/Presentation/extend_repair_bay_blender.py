"""Enclose the service bay and add steering/creature encounter assets."""
import bpy,bmesh,json,math,sys
from pathlib import Path
from mathutils import Matrix,Vector

project=Path(__file__).resolve().parents[2];out=project/'Source/SourceArt/IntegratedCity/RepairBay'
collection=bpy.data.collections['EscapeSea_RepairBay']
materials=[]
for name in ['M_BaySteel','M_BayIvory','M_BayAmber','M_BayRubber','M_BaySignal']:
    mat=bpy.data.materials.get(name)
    if mat is None:
        mat=bpy.data.materials.new(name);node=next(n for n in mat.node_tree.nodes if n.type=='BSDF_PRINCIPLED');node.inputs['Base Color'].default_value=(.025,.035,.04,1);node.inputs['Roughness'].default_value=.8
    materials.append(mat)
def box(bm,at,size,mat=0,rotation=0):
    verts=bmesh.ops.create_cube(bm,size=1)['verts'];transform=Matrix.Translation(at)@Matrix.Rotation(rotation,4,'Z')@Matrix.Diagonal((*size,1))
    for v in verts:v.co=transform@v.co
    for f in {f for v in verts for f in v.link_faces}:f.material_index=mat
def finish(name,bm,bevel=.015):
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces));mesh=bpy.data.meshes.new(name);bm.to_mesh(mesh);bm.free();mesh.update()
    ob=bpy.data.objects.new(name,mesh);collection.objects.link(ob)
    for mat in materials:mesh.materials.append(mat)
    for x in bpy.context.selected_objects:x.select_set(False)
    ob.select_set(True);bpy.context.view_layer.objects.active=ob
    bpy.ops.object.mode_set(mode='EDIT');bpy.ops.mesh.select_all(action='SELECT');bpy.ops.uv.smart_project(island_margin=.01);bpy.ops.object.mode_set(mode='OBJECT')
    mod=ob.modifiers.new('Rounded industrial edges','BEVEL');mod.width=bevel;mod.segments=2
    ob.modifiers.new('Game triangles','TRIANGULATE')
    return ob

bm=bmesh.new();box(bm,(0,0,9.5),(20.2,24.2,.3),1)
for x in [-8,-4,0,4,8]:box(bm,(x,0,9.67),(.12,23.8,.18),0)
roof=finish('SM_RepairBay_Roof',bm,.01)
bm=bmesh.new();box(bm,(-9.7,0,4.65),(.3,23.1,9.3),1);box(bm,(0,11.7,4.65),(19.7,.3,9.3),1)
box(bm,(9.7,-9.975,4.65),(.3,3.15,9.3),1);box(bm,(9.7,2.875,4.65),(.3,17.35,9.3),1)
box(bm,(9.7,-7.1,6.15),(.3,2.6,6.3),1)
for x in [-7.6,7.6]:box(bm,(x,-11.7,4.65),(4.2,.3,9.3),1)
box(bm,(0,-11.7,8.7),(11,.3,1.2),2)
for x in [-9.7,9.7]:
    for y in [-10,-4,2,8]:box(bm,(x,y,4.65),(.38,.18,9.1),0)
walls=finish('SM_RepairBay_Walls',bm,.01)
bm=bmesh.new();box(bm,(0,0,-3.9),(10.8,.2,7.8),0)
for z in [-.4,-1.2,-2,-2.8,-3.6,-4.4,-5.2,-6,-6.8,-7.6]:box(bm,(0,-.115,z),(10.6,.05,.07),1)
box(bm,(0,-.12,-6.4),(9.7,.06,.32),2)
door=finish('SM_RepairBay_BayDoor',bm,.008)

# Steering wheel: toroidal grip, three spokes and a hub; pivot is its center.
bm=bmesh.new();rings=48;sides=8
verts=[]
for i in range(rings):
    a=i*math.tau/rings
    for j in range(sides):
        b=j*math.tau/sides;r=.34+.035*math.cos(b)
        verts.append(bm.verts.new((r*math.cos(a),r*math.sin(a),.035*math.sin(b))))
for i in range(rings):
    for j in range(sides):bm.faces.new((verts[i*sides+j],verts[((i+1)%rings)*sides+j],verts[((i+1)%rings)*sides+(j+1)%sides],verts[i*sides+(j+1)%sides])).material_index=3
for a in [math.pi/2,math.pi*7/6,math.pi*11/6]:box(bm,(.17*math.cos(a),.17*math.sin(a),0),(.36,.045,.05),0,a)
vs=bmesh.ops.create_cone(bm,cap_ends=True,segments=24,radius1=.09,radius2=.09,depth=.11)['verts']
for face in {f for v in vs for f in v.link_faces}:face.material_index=2
wheel=finish('SM_RepairBay_SteeringWheel',bm,.006)

# A morphable, rigged coil genuinely changes from an extended arm into a grip.
def tentacle_geometry(opened):
    points=[];faces=[];steps=64;sides=12
    def frame(t):
        if opened:
            p=Vector((9-18*t,3*math.sin(t*math.pi),3+1.5*math.sin(t*math.pi)))
            tangent=Vector((-18,3*math.pi*math.cos(t*math.pi),1.5*math.pi*math.cos(t*math.pi))).normalized();inward=Vector((0,0,-1))
        else:
            a=-math.pi/2+t*math.pi*1.75;p=Vector((3.4*math.cos(a),3*(t-.5),3.4+2.7*math.sin(a)))
            tangent=Vector((-3.4*math.sin(a)*math.pi*1.75,3,2.7*math.cos(a)*math.pi*1.75)).normalized();inward=Vector((-math.cos(a),0,-math.sin(a)))
        inward=(inward-tangent*inward.dot(tangent)).normalized();side=tangent.cross(inward).normalized()
        return p,tangent,inward,side
    for i in range(steps+1):
        t=i/steps;p,tan,inside,side=frame(t);radius=.42*(1-.75*t)
        for j in range(sides):
            a=j*math.tau/sides;points.append(tuple(p+radius*(math.cos(a)*inside+math.sin(a)*side)))
    for i in range(steps):
        for j in range(sides):faces.append((i*sides+j,i*sides+(j+1)%sides,(i+1)*sides+(j+1)%sides,(i+1)*sides+j))
    faces.extend([tuple(reversed(range(sides))),tuple(steps*sides+j for j in range(sides))])
    for i in range(3,steps-2,3):
        t=i/steps;p,tan,inside,side=frame(t);radius=.42*(1-.75*t);base=len(points)
        for d,r in [(radius*.82,.13*(1-.5*t)),(radius+.12,.16*(1-.5*t))]:
            for j in range(12):
                a=j*math.tau/12;points.append(tuple(p+inside*d+r*(math.cos(a)*tan+math.sin(a)*side)))
        for j in range(12):faces.append((base+j,base+(j+1)%12,base+12+(j+1)%12,base+12+j))
        faces.extend([tuple(base+j for j in reversed(range(12))),tuple(base+12+j for j in range(12))])
    return points,faces
closed,faces=tentacle_geometry(False);opened,_=tentacle_geometry(True)
mesh=bpy.data.meshes.new('SK_KrakenGrip');mesh.from_pydata(closed,[],faces);mesh.update()
grip=bpy.data.objects.new('SK_KrakenGrip',mesh);collection.objects.link(grip)
skin=bpy.data.materials.new('M_KrakenGripSkin');node=next(n for n in skin.node_tree.nodes if n.type=='BSDF_PRINCIPLED');node.inputs['Base Color'].default_value=(.22,.065,.1,1);node.inputs['Roughness'].default_value=.4
sucker=bpy.data.materials.new('M_KrakenGripSuckers');node=next(n for n in sucker.node_tree.nodes if n.type=='BSDF_PRINCIPLED');node.inputs['Base Color'].default_value=(.48,.3,.33,1);node.inputs['Roughness'].default_value=.48
mesh.materials.append(skin);mesh.materials.append(sucker)
for poly in mesh.polygons:poly.material_index=0 if poly.index<64*12+2 else 1;poly.use_smooth=True
for x in bpy.context.selected_objects:x.select_set(False)
grip.select_set(True);bpy.context.view_layer.objects.active=grip
bpy.ops.object.mode_set(mode='EDIT');bpy.ops.mesh.select_all(action='SELECT');bpy.ops.mesh.normals_make_consistent(inside=False);bpy.ops.uv.smart_project(island_margin=.01);bpy.ops.object.mode_set(mode='OBJECT')
grip.shape_key_add(name='Basis');release=grip.shape_key_add(name='Release')
for vertex,coordinate in zip(release.data,opened):vertex.co=coordinate
release.value=0
arm=bpy.data.armatures.new('KrakenGrip_Rig');rig=bpy.data.objects.new('KrakenGrip_Rig',arm);collection.objects.link(rig)
for x in bpy.context.selected_objects:x.select_set(False)
rig.select_set(True);bpy.context.view_layer.objects.active=rig;bpy.ops.object.mode_set(mode='EDIT');bone=arm.edit_bones.new('root');bone.head=(0,0,0);bone.tail=(0,0,1);bpy.ops.object.mode_set(mode='OBJECT')
group=grip.vertex_groups.new(name='root');group.add(list(range(len(mesh.vertices))),1,'REPLACE')
mod=grip.modifiers.new('Grip rig','ARMATURE');mod.object=rig;grip.parent=rig

manifest=json.loads((out/'repair_bay.json').read_text());manifest['assets']=list(dict.fromkeys(manifest['assets']+[roof.name,walls.name,door.name,wheel.name]));manifest['grip']='SK_KrakenGrip';(out/'repair_bay.json').write_text(json.dumps(manifest,indent=2))
# Preview positions match the enclosed repair building; separate new assets are exported at origin.
door.location=(0,-11.75,7.9);wheel.location=(0,-3,3.1);grip.hide_set(True);grip.hide_render=True;rig.hide_set(True)
bpy.context.scene.frame_set(0);bpy.ops.wm.save_as_mainfile(filepath=str(out/'RepairBay.blend'))
print('Built enclosed repair hangar, steering wheel and morphable Kraken grip.')

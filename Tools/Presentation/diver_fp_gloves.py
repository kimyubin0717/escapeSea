"""Modeled neoprene gloves and articulated fingers for the first-person diver."""
import math

import bmesh
import bpy
from mathutils import Quaternion, Vector


# Right hand bone space. Y runs toward the fingers, negative Z faces the palm.
# Joint centers in meters from the wrist, followed by the tube radii at each joint.
DIGITS = {
    'thumb': (((-.026,.025,-.004),(-.049,.046,-.008),(-.066,.066,-.017),(-.078,.085,-.023)), (.018,.014,.011,.009)),
    'index': (((-.032,.083,.001),(-.035,.12,-.002),(-.038,.145,-.007),(-.039,.166,-.014)), (.0117,.010,.009,.008)),
    'middle': (((-.009,.090,.002),(-.01,.131,0),(-.011,.159,-.006),(-.012,.180,-.013)), (.0121,.0107,.0095,.008)),
    'ring': (((.015,.088,0),(.017,.124,-.004),(.019,.148,-.010),(.020,.169,-.016)), (.011,.0095,.0082,.0073)),
    'pinky': (((.036,.079,-.004),(.041,.110,-.007),(.044,.130,-.013),(.047,.148,-.019)), (.0097,.0081,.007,.0062)),
}
NAMES = ('M_FP_Neoprene','M_FP_PalmRubber','M_FP_GloveTrim')
COLORS = ((.032,.039,.046),(.014,.018,.023),(.055,.064,.071))


def bone_name(side, digit, index):
    return f'{digit}_{index+1:02d}_{side}'


def mirrored(xyz, side):
    return Vector((xyz[0] if side=='r' else -xyz[0], xyz[1], xyz[2]))


def guide(side, digit):
    return [mirrored(point,side) for point in DIGITS[digit][0]]


def add_bones(rig):
    matrices = {side:rig.data.bones[f'hand_{side}'].matrix_local.copy() for side in 'rl'}
    bpy.context.view_layer.objects.active = rig
    rig.select_set(True)
    bpy.ops.object.mode_set(mode='EDIT')
    for side in 'rl':
        hand = rig.data.edit_bones[f'hand_{side}']
        mm = matrices[side]
        for digit in DIGITS:
            points = guide(side,digit)
            parent = hand
            for index,(a,b) in enumerate(zip(points,points[1:])):
                joint = rig.data.edit_bones.new(bone_name(side,digit,index))
                joint.head, joint.tail = mm@a, mm@b
                joint.align_roll(mm.to_3x3() @ Vector((0,0,1)))
                joint.parent = parent
                joint.use_connect = index>0
                parent=joint
        if side=='l':
            grip=rig.data.edit_bones.new('pickup_grip_l')
            grip.head=mm @ Vector((0,.089,-.038))
            grip.tail=mm @ Vector((.035,.089,-.038))
            grip.align_roll(mm.to_3x3() @ Vector((0,0,1)))
            grip.parent=hand
    bpy.ops.object.mode_set(mode='OBJECT')
    assert len(rig.data.bones)==54


def trim_original_gloves(body,rig):
    bm=bmesh.new()
    bm.from_mesh(body.data)
    inv=body.matrix_world.inverted()
    for side in 'rl':
        wrist=rig.matrix_world @ rig.data.bones[f'hand_{side}'].matrix_local
        outward = (inv.to_3x3() @ wrist.to_3x3() @ Vector((0,1,0))).normalized()
        at=inv @ wrist @ Vector((0,-.009,0))
        result=bmesh.ops.bisect_plane(bm, geom=list(bm.verts)+list(bm.edges)+list(bm.faces),
                                      dist=1e-6,plane_co=at,plane_no=outward,clear_outer=True)
        cut=[e for e in result['geom_cut'] if isinstance(e,bmesh.types.BMEdge) and e.is_boundary]
        if cut:
            caps=bmesh.ops.holes_fill(bm,edges=cut)['faces']
            bmesh.ops.triangulate(bm,faces=caps)
    bm.to_mesh(body.data)
    bm.free()
    body.data.update()


def add_loft(verts,faces,rings,sides):
    start=len(verts)
    for coords in rings:
        verts.extend(coords)
    for row in range(len(rings)-1):
        for i in range(sides):
            a=start+row*sides+i
            b=start+row*sides+(i+1)%sides
            faces.append((a,b,b+sides,a+sides))
    faces.append(tuple(start+i for i in reversed(range(sides))))
    faces.append(tuple(start+(len(rings)-1)*sides+i for i in range(sides)))


def build_surface(side):
    verts,faces=[],[]
    steps=32
    phases=[math.tau*i/steps for i in range(steps)]
    palm=[]
    # Wrist seal, padded heel, broad metacarpals and the knuckle web.
    for y,x,w,z,h in [
        (-.025,0,.028,-.003,.015),(-.022,0,.041,-.003,.024),
        (-.017,0,.043,-.002,.027),(-.010,0,.042,-.001,.026),
        (-.006,0,.041,-.001,.025),(0,0,.040,-.001,.024),
        (.015,0,.034,-.001,.020),(.032,-.003,.039,-.001,.022),
        (.049,-.004,.044,-.002,.023),(.066,-.001,.045,-.001,.020),
        (.080,.001,.045,-.001,.016),(.090,.001,.041,-.000,.013),
        (.098,-.004,.030,-.001,.009),(.104,-.006,.014,-.001,.004),
    ]:
        palm.append([mirrored((x+w*math.sin(a),y,z+h*math.copysign(abs(math.cos(a))**.86,math.cos(a))),side)
                     for a in phases])
    add_loft(verts,faces,palm,steps)
    phases=[math.tau*i/20 for i in range(20)]
    for digit,(_,radii) in DIGITS.items():
        points=guide(side,digit)
        tangent=(points[1]-points[0]).normalized()
        centers=[(points[0]-tangent*.010,radii[0]*.85)]
        for i,(a,b) in enumerate(zip(points,points[1:])):
            for t,bulge in [(0,1.05),(.18,1.012),(.46,.93),(.77,.96),(.90,1.01)]:
                centers.append((a.lerp(b,t), (radii[i]+(radii[i+1]-radii[i])*t)*bulge))
        tip=points[-1]; tangent=(tip-points[-2]).normalized()
        centers.extend((tip+tangent*(radii[-1]*math.sin(a)),radii[-1]*math.cos(a)) for a in (.0,.43,.88,1.25,1.48))
        rings=[]
        for i,(center,r) in enumerate(centers):
            a=centers[max(0,i-1)][0]; b=centers[min(len(centers)-1,i+1)][0]
            longitudinal=(b-a).normalized()
            across=longitudinal.cross(Vector((0,0,1))).normalized()
            dorsal=across.cross(longitudinal).normalized()
            rings.append([center+r*(across*math.sin(phase)+dorsal*(.82*math.cos(phase))) for phase in phases])
        add_loft(verts,faces,rings,20)
    mesh=bpy.data.meshes.new(f'Glove_{side}')
    mesh.from_pydata(verts,[],faces)
    bm=bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    bm.to_mesh(mesh)
    bm.free()
    return mesh


def smoothstep(t):
    t=max(0.,min(1.,t))
    return t*t*(3-2*t)


def weight_glove(ob,side):
    curves={}
    for digit in DIGITS:
        p=guide(side,digit)
        segments=[]
        arc=0.
        for a,b in zip(p,p[1:]):
            delta=b-a
            segments.append((a,delta,arc))
            arc+=delta.length
        curves[digit]=segments
    hand_group=ob.vertex_groups.new(name=f'hand_{side}')
    sleeve_group=ob.vertex_groups.new(name=f'lowerarm_{side}')
    groups={d:[ob.vertex_groups.new(name=bone_name(side,d,i)) for i in range(3)] for d in DIGITS}
    for vert in ob.data.vertices:
        p=vert.co
        weights=[]
        if p.y<.015:
            w=smoothstep((p.y+.020)/.035)
            weights=[(sleeve_group,1-w),(hand_group,w)]
        else:
            nearest=(float('inf'),None,0.)
            for digit,segs in curves.items():
                for a,d,arc in segs:
                    t=max(0.,min(1.,(p-a).dot(d)/d.length_squared))
                    distance=(p-(a+d*t)).length
                    if distance<nearest[0]:
                        nearest=(distance,digit,arc+d.length*t)
            distance,digit,arc=nearest
            joints=[v[2] for v in curves[digit]]
            first=(p-curves[digit][0][0]).dot(curves[digit][0][1].normalized())
            # The web shares the hand transform and blends into each proximal joint.
            w=smoothstep((first+.009)/.023)*smoothstep((.030-distance)/.013)
            if digit=='thumb':
                w*=smoothstep((abs(p.x)-.027)/.021)
            ws=[1-w,w,0.,0.]
            for index,j in enumerate(joints[1:],1):
                ahead=smoothstep((arc-j+.010)/.020)
                ws[index+1]=ws[index]*ahead
                ws[index]*=1-ahead
            weights=list(zip([hand_group]+groups[digit],ws))
        assert abs(sum(w for _,w in weights)-1.)<1e-5
        for group,w in weights:
            if w>0.: group.add([vert.index],w,'REPLACE')


def materials():
    result=[]
    for index,(name,color) in enumerate(zip(NAMES,COLORS)):
        mat=bpy.data.materials.get(name) or bpy.data.materials.new(name)
        mat.diffuse_color=(*color,1)
        mat.use_nodes=True
        bsdf=next(n for n in mat.node_tree.nodes if n.type=='BSDF_PRINCIPLED')
        bsdf.inputs['Base Color'].default_value=(*color,1)
        bsdf.inputs['Roughness'].default_value=(.77,.89,.65)[index]
        result.append(mat)
    return result


def make_glove(rig,side):
    ob=bpy.data.objects.new(f'Glove_{side}',build_surface(side))
    bpy.context.collection.objects.link(ob)
    for selected in bpy.context.selected_objects:
        selected.select_set(False)
    ob.select_set(True)
    bpy.context.view_layer.objects.active=ob
    ob.data.remesh_voxel_size=.00165
    bpy.ops.object.voxel_remesh()
    smoother=ob.modifiers.new('Neoprene rounding','SMOOTH')
    smoother.factor=.55
    smoother.iterations=4
    bpy.ops.object.modifier_apply(modifier=smoother.name)
    reduction=ob.modifiers.new('Game topology','DECIMATE')
    reduction.ratio=.38
    reduction.use_collapse_triangulate=True
    bpy.ops.object.modifier_apply(modifier=reduction.name)
    material_set=materials()
    for mat in material_set: ob.data.materials.append(mat)
    for f in ob.data.polygons:
        c=f.center
        f.use_smooth=True
        if (abs(c.y+.014)<.0014 or abs(c.y+.005)<.0011) and abs(c.x)>.023:
            f.material_index=2
        elif c.z<-.007 and (f.normal.z<-.35 or c.y>.11):
            f.material_index=1
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.uv.smart_project(island_margin=.012)
    bpy.ops.object.mode_set(mode='OBJECT')
    weight_glove(ob,side)
    ob.parent=rig
    ob.matrix_world=rig.matrix_world @ rig.data.bones[f'hand_{side}'].matrix_local
    skin=ob.modifiers.new('Glove skin','ARMATURE')
    skin.object=rig
    # Apply object coordinates to matching bind space before skeletal export.
    bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
    return ob


def model(rig):
    body=next(o for o in bpy.context.scene.objects if o.type=='MESH' and o.find_armature()==rig)
    body.name='DiverBody_FP'
    trim_original_gloves(body,rig)
    add_bones(rig)
    gloves=[make_glove(rig,s) for s in 'rl']
    for ob in gloves:
        mesh=ob.data
        bm=bmesh.new();bm.from_mesh(mesh)
        assert all(e.is_manifold and e.is_contiguous for e in bm.edges),ob.name
        assert all(f.calc_area()>1e-10 for f in bm.faces),ob.name
        assert all(v.groups and len(v.groups)<=4 for v in mesh.vertices),ob.name
        assert all(abs(sum(g.weight for g in v.groups)-1.)<1e-4 for v in mesh.vertices),ob.name
        assert mesh.uv_layers,ob.name
        print('FP_GLOVE_QA',ob.name,len(mesh.vertices),sum(len(f.vertices)-2 for f in mesh.polygons),'tris')
        bm.free()
    return body,gloves


# First three values close the finger joints. Thumb rotation also opposes toward the palm.
SHAPES={
    'loose': ((8,10,5),(11,16,8),(13,19,10),(17,23,12),(11,10,6,12)),
    'reach': ((3,5,4),(6,8,5),(7,12,7),(10,16,9),(5,8,5,5)),
    'hold': ((39,54,40),(49,63,44),(54,65,46),(58,66,45),(20,37,35,30)),
    'torch': ((36,45,29),(44,54,35),(49,58,39),(53,60,40),(16,37,27,33)),
    'click': ((34,44,28),(44,54,35),(49,58,39),(53,60,40),(28,46,31,40)),
    'pinch': ((31,40,22),(43,54,33),(48,62,39),(52,64,42),(26,39,20,48)),
    'hook': ((27,52,31),(32,60,37),(37,62,37),(40,59,40),(13,21,17,18)),
    'push': ((2,5,2),(5,7,3),(6,9,6),(9,13,7),(8,10,10,12)),
}


def finger_keys(name,side,end):
    if side=='r':
        return {
            'FP_LightToggle': [(1,'torch'),(8,'torch'),(11,'click'),(14,'torch'),(end,'torch')],
        }.get(name,[(1,'torch'),(end,'torch')])
    return {
        'FP_Pickup': [(1,'loose'),(11,'reach'),(13,'reach'),(17,'hold'),(27,'hold'),(end,'loose')],
        'FP_OpenChest': [(1,'loose'),(8,'reach'),(15,'hook'),(28,'push'),(34,'reach'),(end,'loose')],
        'FP_OpenSafe': [(1,'loose'),(7,'reach'),(11,'pinch'),(30,'pinch'),(37,'hold'),(48,'hold'),(end,'loose')],
        'FP_Repair': [(1,'hold'),(end,'hold')],
        'FP_Swim': [(1,'loose'),(11,'push'),(20,'reach'),(30,'loose'),(end,'loose')],
    }.get(name,[(1,'loose'),(end,'loose')])


def key_fingers(rig,name,frame,end):
    for side in 'rl':
        keys=finger_keys(name,side,end)
        a,b=next((a,b) for a,b in zip(keys,keys[1:]) if a[0]<=frame<=b[0])
        t=smoothstep((frame-a[0])/(b[0]-a[0]))
        for digit,start,finish in zip(('index','middle','ring','pinky','thumb'),SHAPES[a[1]],SHAPES[b[1]]):
            degrees=[i+(j-i)*t for i,j in zip(start,finish)]
            for i in range(3):
                bone=rig.pose.bones[bone_name(side,digit,i)]
                q=Quaternion((1,0,0),math.radians(-degrees[i]))
                if digit=='thumb' and i==0:
                    q=Quaternion((0,0,1),math.radians(degrees[3]*(1 if side=='l' else -1))) @ q
                bone.rotation_quaternion=q
                bone.keyframe_insert('rotation_quaternion',frame=frame)

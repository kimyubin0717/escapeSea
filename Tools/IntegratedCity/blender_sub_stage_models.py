"""ST-048 수리 단계 외형: 손상 선체에 눈에 띄는 파손을 만들고, 수리 선체의 프로펠러를 별도 메시로 분리한다.

Blender 헤드리스 실행(blender-core run_in_blender.py):
  손상:  --blend Reviewed/SM_Sub2_Reviewed.blend 이 스크립트 -- damaged <out.blend> <out.fbx>
  수리:  --blend Reviewed/SM_Sub2_Repaired_Reviewed.blend 이 스크립트 -- repaired <out.blend> <out.fbx> <prop.fbx>
메시/오브젝트 이름(SM_Sub2, SM_Sub2_Repaired)과 SOCKET_ 빈 객체는 유지한다.
"""
import bpy, bmesh, json, math, random, sys
from mathutils import Vector
from mathutils.bvhtree import BVHTree

random.seed(20261208)
UP = Vector((0, 0, 1))
NEW = []  # faces added for damage, for UV/normal fixes


def hull():
    return next(o for o in bpy.data.objects if o.type == "MESH" and o.name.startswith("SM_Sub2"))


def slot(ob, name):
    names = [m.name if m else "" for m in ob.data.materials]
    assert name in names, (name, names)
    return names.index(name)


def islands(bm):
    bm.faces.ensure_lookup_table(); seen = set(); out = []
    for f in bm.faces:
        if f.index in seen: continue
        stack, isl = [f], []; seen.add(f.index)
        while stack:
            c = stack.pop(); isl.append(c)
            for e in c.edges:
                for n in e.link_faces:
                    if n.index not in seen: seen.add(n.index); stack.append(n)
        out.append(isl)
    return out


def frame(n):
    t1 = n.cross(UP)
    if t1.length < 1e-4: t1 = n.cross(Vector((1, 0, 0)))
    t1.normalize(); return t1, n.cross(t1).normalized()


def cast(bvh, origin, direction):
    p, n, _, _ = bvh.ray_cast(origin, direction)
    assert p is not None, ("no hull surface", tuple(origin), tuple(direction))
    if n.dot(direction) > 0: n = -n
    return p, n.normalized()


def breach(bm, bvh, ob, origin, direction, radius):
    p, n = cast(bvh, Vector(origin), Vector(direction))
    t1, t2 = frame(n)
    dark, rust, paint = slot(ob, "M_Sub_Crack"), slot(ob, "M_Sub_Rust"), slot(ob, "M_Sub2_PaintWhite")  # Crack is the darkest hull material
    # Jagged dark opening, lifted off the hull so it never z-fights.
    rim = []
    for k in range(14):
        a = 2 * math.pi * k / 14; r = radius * random.uniform(.72, 1.08)
        rim.append(p + n * .012 + (t1 * math.cos(a) + t2 * math.sin(a)) * r)
    # Punch a real opening: drop the hull shell faces inside the wound, then sink a dark funnel into it,
    # so it reads as a concave hole (a conformed dark disc read as a convex dome in game).
    shell = [f for f in bm.faces if f.is_valid and f.normal.dot(n) > .4 and abs((f.calc_center_median() - p).dot(n)) < .12
             and ((f.calc_center_median() - p) - n * (f.calc_center_median() - p).dot(n)).length < radius * .62]
    bmesh.ops.delete(bm, geom=shell, context="FACES")
    def stick(v, depth):
        hp, hn = cast(bvh, v + n * .6, -n); return bm.verts.new(hp + hn * .02 - n * depth)
    rings = [[stick(p + (v - p - n * .012) * s, d) for v in rim] for s, d in ((.3, .22), (.62, .1), (1.0, 0))]
    centre = bm.verts.new(p - n * .3); layers = [[centre] * len(rim)] + rings
    for inner, outer in zip(layers, layers[1:]):
        for i in range(len(rim)):
            j = (i + 1) % len(rim)
            face = [inner[i], outer[i], outer[j]] + ([] if inner[i] is centre else [inner[j]])
            if (face[1].co - face[0].co).cross(face[2].co - face[0].co).dot(n) < 0: face.reverse()
            NEW.append(bm.faces.new(face)); NEW[-1].material_index = dark; NEW[-1].smooth = True
    info_cut = len(shell)
    # Torn plates bent outward from the rim (exaggerated on purpose: readable from across the bay).
    for k in range(7):
        a = 2 * math.pi * (k + random.uniform(-.2, .2)) / 7
        radial = t1 * math.cos(a) + t2 * math.sin(a); side = n.cross(radial).normalized()
        root = p - n * .025 + radial * radius * .92  # sunk into the hull so each plate stays attached
        bend = math.radians(random.uniform(35, 70)); length = radius * random.uniform(.7, 1.15)
        tip = root + (radial * math.cos(bend) + n * math.sin(bend)) * length
        w = radius * random.uniform(.2, .3); th = n * .022
        quad = [root - side * w, root + side * w, tip + side * w * .25, tip - side * w * .3]
        top = [bm.verts.new(v + th) for v in quad]; bot = [bm.verts.new(v) for v in quad]
        mat = paint if k % 2 else rust
        plate = [bm.faces.new(top), bm.faces.new(list(reversed(bot)))]
        plate[0].material_index = mat; plate[1].material_index = rust
        for i in range(4):
            plate.append(bm.faces.new([bot[i], bot[(i + 1) % 4], top[(i + 1) % 4], top[i]])); plate[-1].material_index = rust
        bmesh.ops.recalc_face_normals(bm, faces=plate); NEW.extend(plate)
    # Rust streaks that follow the curved hull downward from the wound.
    for k in range(4):
        x = (k - 1.5) * radius * .45 + random.uniform(-.04, .04)
        start = p + t1 * x - UP * radius * .6; w = random.uniform(.03, .06); length = random.uniform(.5, 1.0)
        left, right = [], []
        for s in range(7):
            q = start - UP * length * s / 6
            hp, hn = cast(bvh, q + n * .5, -n)
            hp = hp + hn * .016; width = w * (1 - s / 8)
            left.append(bm.verts.new(hp - t1 * width)); right.append(bm.verts.new(hp + t1 * width))
        for s in range(6):
            face = [left[s], right[s], right[s + 1], left[s + 1]]
            if (face[1].co - face[0].co).cross(face[3].co - face[0].co).dot(n) < 0: face.reverse()
            NEW.append(bm.faces.new(face)); NEW[-1].material_index = rust
    return dict(centre=[round(c, 3) for c in p], normal=[round(c, 3) for c in n], cut_faces=info_cut)


def cables(bm, bvh, ob):
    top, _ = cast(bvh, Vector((-1.05, .6, 6)), Vector((0, 0, -1)))
    mats = [slot(ob, "M_Sub2_DarkMetal"), slot(ob, "M_Sub2_Hazard"), slot(ob, "M_Sub_Rust")]
    made = []
    for k, mat in enumerate(mats):
        cu = bpy.data.curves.new(f"Cable{k}", "CURVE"); cu.dimensions = "3D"; cu.bevel_depth = .022 + .006 * k; cu.bevel_resolution = 2; cu.resolution_u = 10
        sp = cu.splines.new("BEZIER"); sp.bezier_points.add(2)
        start = top + Vector((k * .12 - .12, 0, .02))
        side, _ = cast(bvh, Vector((-1.05 + k * .15, 4, top.z - .9 - .25 * k)), Vector((0, -1, 0)))
        pts = [start, start + Vector((.05, .45, .22)), side + Vector((0, .2 + .05 * k, -.15))]
        for bp, co in zip(sp.bezier_points, pts):
            bp.co = co; bp.handle_left_type = bp.handle_right_type = "AUTO"
        tmp = bpy.data.objects.new(f"CableTmp{k}", cu); bpy.context.scene.collection.objects.link(tmp)
        bpy.context.view_layer.update()
        me = tmp.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh()
        verts = [bm.verts.new(tmp.matrix_world @ v.co) for v in me.vertices]; tube = []
        for poly in me.polygons:
            try: tube.append(bm.faces.new([verts[i] for i in poly.vertices])); tube[-1].material_index = mat
            except ValueError: pass
        bmesh.ops.recalc_face_normals(bm, faces=tube); NEW.extend(tube)
        made.append(len(me.polygons)); tmp.to_mesh_clear(); bpy.data.objects.remove(tmp); bpy.data.curves.remove(cu)
    return made


def export(objs, path):
    for o in bpy.data.objects: o.select_set(o in objs)
    bpy.context.view_layer.objects.active = objs[0]
    assert bpy.ops.export_scene.fbx(filepath=path, use_selection=True, object_types={"MESH", "EMPTY"}, mesh_smooth_type="FACE", bake_anim=False) == {"FINISHED"}


def sockets():
    return [o for o in bpy.data.objects if o.type == "EMPTY" and o.name.startswith("SOCKET_")]


def damaged(out_blend, out_fbx):
    ob = hull(); name, data_name = ob.name, ob.data.name
    bm = bmesh.new(); bm.from_mesh(ob.data)
    bvh = BVHTree.FromBMesh(bm)
    # Keep two of the four surviving blades: a visibly shattered propeller.
    gone = blades_any(bm, ob)
    for isl in gone[:2]: bmesh.ops.delete(bm, geom=list({f for f in isl}), context="FACES")
    info = dict(removed_blades=len(gone[:2]))
    info["breach_starboard"] = breach(bm, bvh, ob, (-1.7, 4, 1.95), (0, -1, 0), .7)
    info["breach_port"] = breach(bm, bvh, ob, (-1.5, -4, 1.85), (0, 1, 0), .55)
    info["cables"] = cables(bm, bvh, ob)
    # Flat-colour materials ignore UVs, but give every new face a non-degenerate planar map anyway.
    for layer in bm.loops.layers.uv.values():
        for f in NEW:
            for loop in f.loops: loop[layer].uv = ((loop.vert.co.x + loop.vert.co.y) * .25, loop.vert.co.z * .25)
    info["new_faces"] = len(NEW)
    bm.to_mesh(ob.data); bm.free(); ob.data.update()
    assert ob.name == name and ob.data.name == data_name
    bpy.ops.wm.save_as_mainfile(filepath=out_blend, copy=True)
    export([ob] + sockets(), out_fbx)
    info.update(polys=len(ob.data.polygons), fbx=out_fbx); return info


def blades_any(bm, ob):
    chrome = slot(ob, "M_Sub_Chrome"); found = []
    for isl in islands(bm):
        xs = [v.co.x for f in isl for v in f.verts]
        if len(isl) == 96 and all(f.material_index == chrome for f in isl) and min(xs) < -4.3 and max(xs) > -4.2:
            found.append(isl)
    return found


def repaired(out_blend, out_fbx, prop_fbx):
    ob = hull(); name, data_name = ob.name, ob.data.name
    bm = bmesh.new(); bm.from_mesh(ob.data)
    found = blades_any(bm, ob); assert len(found) == 5, len(found)
    pts = [v.co.copy() for isl in found for f in isl for v in f.verts]
    axis = sum(pts, Vector()) / len(pts)
    # New propeller mesh: same materials, origin on the spin axis.
    pm = bpy.data.meshes.new("SM_Sub2_Propeller"); pbm = bmesh.new(); vmap = {}
    for isl in found:
        for f in isl:
            vs = []
            for v in f.verts:
                if v not in vmap: vmap[v] = pbm.verts.new(v.co - axis)
                vs.append(vmap[v])
            pbm.faces.new(vs).material_index = 0
    uv = pbm.loops.layers.uv.new("UVMap")
    for f in pbm.faces:
        for loop in f.loops: loop[uv].uv = (loop.vert.co.y * .5 + .5, loop.vert.co.z * .5 + .5)
    pbm.to_mesh(pm); pbm.free(); pm.materials.append(ob.data.materials[slot(ob, "M_Sub_Chrome")])
    prop = bpy.data.objects.new("SM_Sub2_Propeller", pm); bpy.context.scene.collection.objects.link(prop)
    for isl in found: bmesh.ops.delete(bm, geom=list(set(isl)), context="FACES")
    bm.to_mesh(ob.data); bm.free(); ob.data.update()
    marker = bpy.data.objects.new("SOCKET_PropAxis", None); bpy.context.scene.collection.objects.link(marker)
    marker.location = ob.matrix_world @ axis
    marker.parent = ob; marker.matrix_parent_inverse = ob.matrix_world.inverted()  # same hierarchy as the other SOCKET_ markers
    ref = next(o for o in sockets() if o is not marker)
    marker.empty_display_size = ref.empty_display_size; marker.scale = ref.scale
    assert ob.name == name and ob.data.name == data_name
    bpy.ops.wm.save_as_mainfile(filepath=out_blend, copy=True)
    export([ob] + sockets(), out_fbx); export([prop], prop_fbx)
    return dict(axis=[round(c, 4) for c in axis], prop_polys=len(pm.polygons), hull_polys=len(ob.data.polygons), fbx=out_fbx, prop=prop_fbx)


if __name__ == "__main__":
    args = sys.argv[sys.argv.index("--") + 1:]
    result = damaged(*args[1:3]) if args[0] == "damaged" else repaired(*args[1:4])
    print("@@JSON@@" + json.dumps(result, ensure_ascii=False))

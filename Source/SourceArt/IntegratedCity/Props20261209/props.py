"""ST-056 해초 은신처·장비 책상(블렌더 5.2). 단위 m, 바닥 원점.

SM_KelpClump: 바위 받침 위로 해초 줄기가 둥글게 자라고 가운데(반지름 0.5 m)는 다이버가 숨을 빈자리.
  UV V = 높이/3.6 (언리얼 머티리얼이 끝으로 갈수록 크게 흔들고 밝게 칠한다). 슬롯 MI_Kelp, MI_KelpRock.
SM_GearTable: 시작 장비(오리발·용접기)를 올려두는 작업 책상. 상판 2.0x0.9 m, 높이 0.9 m(윗면 Z=0.93).
"""
import bpy, bmesh, math, json, os, random, sys
from mathutils import Vector, Matrix

HERE = os.path.dirname(__file__)
sys.path.insert(0, os.path.join(HERE, "..", "Interior20261209"))
import int_kit  # noqa: E402  (재질·상자 빌더 재사용)

KELP_H = 3.6


def kelp_mat(name, base, tip=None):
    m = bpy.data.materials.get(name) or bpy.data.materials.new(name)
    b = next(x for x in m.node_tree.nodes if x.type == "BSDF_PRINCIPLED")
    b.inputs["Base Color"].default_value = (*base, 1)
    b.inputs["Roughness"].default_value = .45
    return m


def ribbon(bm, pts, widths, side, uvl, v_of, slot):
    """pts: 중심선, widths: 반폭, side: 폭 방향 벡터 목록. 앞뒤 두 장(양면)으로 만든다."""
    rows = []
    for p, w, s in zip(pts, widths, side):
        rows.append((bm.verts.new(p - s * w), bm.verts.new(p + s * w)))
    faces = []
    for i in range(len(rows) - 1):
        a, b = rows[i]; c, d = rows[i + 1]
        f = bm.faces.new((a, b, d, c)); f.material_index = slot; faces.append(f)
        for l in f.loops:
            l[uvl].uv = (0.0 if l.vert in (a, c) else 1.0, v_of(l.vert.co))
    return faces


def build_kelp(seed=7):
    sc = int_kit.scene()
    name = "SM_KelpClump"
    old = bpy.data.objects.get(name)
    if old: bpy.data.objects.remove(old)
    me = bpy.data.meshes.new(name); ob = bpy.data.objects.new(name, me); sc.collection.objects.link(ob)
    bm = bmesh.new(); uvl = bm.loops.layers.uv.new("UVMap"); R = random.Random(seed)
    v_of = lambda co: max(0.0, co.z) / KELP_H
    # 줄기 15개: 빈자리(0.5 m)를 둘러 반지름 0.62~1.25 m에 고르게.
    n = 22
    for i in range(n):
        ang = i / n * math.tau + R.uniform(-.15, .15)
        r = R.uniform(.6, 1.3); H = R.uniform(2.2, 3.5)
        base = Vector((math.cos(ang) * r, math.sin(ang) * r, .05))
        out = Vector((math.cos(ang), math.sin(ang), 0))
        tang = Vector((-math.sin(ang), math.cos(ang), 0))
        ph = R.uniform(0, math.tau); seg = 18
        pts, wid, sid = [], [], []
        for k in range(seg + 1):
            t = k / seg
            p = base + out * (.55 * t * t) + tang * (.28 * math.sin(t * 4 + ph) * t) + Vector((0, 0, H * t * (1 - .12 * t)))
            pts.append(p); wid.append(.035 + .05 * math.sin(math.pi * min(1, t * 1.3)) * (1 - .55 * t))
            twist = Matrix.Rotation(t * 1.4 + ph, 3, "Z")
            sid.append((twist @ tang).normalized())
        ribbon(bm, pts, wid, sid, uvl, v_of, 0)
        # 잎 4~6장: 줄기에서 바깥·위로 비스듬히, 가장자리 주름.
        for j in range(R.randint(6, 9)):
            t0 = R.uniform(.2, .95); k0 = int(t0 * seg); p0 = pts[k0]
            d = (out * R.uniform(.6, 1.1) + tang * R.uniform(-.8, .8) + Vector((0, 0, R.uniform(.35, .9)))).normalized()
            L = R.uniform(.7, 1.3); bl = []; bw = []; bs = []
            lat = d.cross(Vector((0, 0, 1))).normalized() if abs(d.z) < .99 else tang
            for k in range(9):
                t = k / 8
                p = p0 + d * (L * t) + Vector((0, 0, -.35 * L * t * t)) + lat * (.06 * math.sin(t * 8 + j)) + Vector((0, 0, .03 * math.sin(t * 13 + j)))
                bl.append(p); bw.append((.09 + .025 * math.sin(t * 22 + j)) * math.sin(math.pi * min(1, t * 1.08 + .02)) + .004); bs.append(lat)
            ribbon(bm, bl, bw, bs, uvl, v_of, 0)
    # 바위 받침 6개: 빈자리를 비우고 고리 모양으로 낮게.
    for i in range(6):
        ang = i / 6 * math.tau + R.uniform(-.3, .3); r = R.uniform(.95, 1.35)
        res = bmesh.ops.create_icosphere(bm, subdivisions=2, radius=1.0)
        sx, sy, sz = R.uniform(.35, .55), R.uniform(.3, .5), R.uniform(.16, .26)
        rot = Matrix.Rotation(ang + R.uniform(-.4, .4), 3, "Z")
        for v in res["verts"]:
            c = v.co; nz = 1 + .18 * math.sin(c.x * 7 + i) * math.cos(c.y * 6 - i)
            v.co = rot @ Vector((c.x * sx * nz, c.y * sy * nz, max(c.z, -.3) * sz)) + Vector((math.cos(ang) * r, math.sin(ang) * r, sz * .55))
        for f in {f for v in res["verts"] for f in v.link_faces}:
            f.material_index = 1; f.smooth = True
            for l in f.loops: l[uvl].uv = (l.vert.co.x * .8, l.vert.co.y * .8)
    bm.normal_update(); bm.to_mesh(me); bm.free()
    me.materials.append(kelp_mat("MI_Kelp", (.07, .11, .03)))
    me.materials.append(kelp_mat("MI_KelpRock", (.08, .08, .075)))
    return ob


def build_table():
    t = [("box", (2.0, .9, .05), (0, 0, .9), "Steel"), ("box", (1.96, .86, .03), (0, 0, .935), "Painted"),
         ("box", (1.9, .04, .12), (0, .43, .82), "Painted"), ("box", (1.9, .04, .12), (0, -.43, .82), "Painted"),
         ("box", (1.8, .03, .04), (0, -.465, .85), "Glow"),  # 앞쪽(-Y) 발광 띠: 장비 위치 안내
         ("box", (1.8, .7, .03), (0, 0, .22), "Steel"), ("box", (.5, .45, .3), (-.55, .05, .385), "Crate"), ("box", (.35, .4, .22), (.5, .1, .345), "Crate")]
    for x in (-.93, .93):
        for y in (-.38, .38): t.append(("box", (.07, .07, .88), (x, y, .44), "Steel"))
    return int_kit.build("SM_GearTable", t, bevel=.004)


def build_all():
    k = build_kelp(); tb = build_table()
    return {o.name: [round(d, 3) for d in o.dimensions] for o in (k, tb)}


def export_all():
    res = {}
    for name in ("SM_KelpClump", "SM_GearTable"):
        ob = bpy.data.objects[name]
        bpy.ops.object.select_all(action="DESELECT"); ob.select_set(True); bpy.context.view_layer.objects.active = ob
        path = os.path.join(HERE, name + ".fbx")
        bpy.ops.export_scene.fbx(filepath=path, use_selection=True, apply_unit_scale=True, apply_scale_options='FBX_SCALE_NONE',
                                 mesh_smooth_type='FACE', use_mesh_modifiers=True, add_leaf_bones=False, bake_anim=False)
        res[name] = dict(dimensions=[round(d, 4) for d in ob.dimensions], tris=sum(len(p.vertices) - 2 for p in ob.data.polygons),
                         materials=[m.name for m in ob.data.materials], fbx=os.path.getsize(path))
    with open(os.path.join(HERE, "exports.json"), "w", encoding="utf-8") as f: json.dump(res, f, ensure_ascii=False, indent=2)
    return res

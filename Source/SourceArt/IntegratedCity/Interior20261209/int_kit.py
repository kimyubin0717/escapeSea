"""ST-054 실내 바닥·내부 소품·입구 표지 키트(블렌더 5.2). 단위 m, 앞면 +X, 바닥 원점.

언리얼에서는 FBX를 100배로 가져와 AbyssWorld가 실내마다 자동 배치한다.
"""
import bpy, bmesh, math, json, os
from mathutils import Vector, Matrix

HERE = os.path.dirname(__file__)
SCENE = "Interior20261209"


def scene():
    sc = bpy.data.scenes.get(SCENE) or bpy.data.scenes.new(SCENE)
    bpy.context.window.scene = sc
    return sc


def mat(n, c, emit=None):
    m = bpy.data.materials.get(n) or bpy.data.materials.new(n)
    b = next(x for x in m.node_tree.nodes if x.type == "BSDF_PRINCIPLED")
    b.inputs["Base Color"].default_value = (*c, 1)
    if emit:
        b.inputs["Emission Color"].default_value = (*emit, 1)
        b.inputs["Emission Strength"].default_value = 6
    return m


def mats():
    return dict(Painted=mat("MI_Int_Painted", (0.18, 0.32, 0.33)), Steel=mat("MI_Int_Steel", (0.35, 0.33, 0.3)),
                Glow=mat("MI_Int_Glow", (0.2, 0.9, 0.8), (0.2, 0.9, 0.8)), Floor=mat("MI_Int_Floor", (0.25, 0.24, 0.22)),
                Beam=mat("MI_Int_Beam", (0.2, 0.9, 0.8), (0.2, 0.9, 0.8)), Crate=mat("MI_Int_Crate", (0.45, 0.3, 0.15)))


def box_uv(bm, layer, s):
    for f in bm.faces:
        n = f.normal
        a = max(range(3), key=lambda i: abs(n[i]))
        for l in f.loops:
            p = l.vert.co
            u, v = [(p.y, p.z), (p.x, p.z), (p.x, p.y)][a]
            l[layer].uv = (u / s, v / s)


def build(name, parts, uv_scale=1.0, bevel=0.012, uv=None):
    sc = scene(); M = mats()
    old = bpy.data.objects.get(name)
    if old: bpy.data.objects.remove(old)
    me = bpy.data.meshes.new(name); ob = bpy.data.objects.new(name, me); sc.collection.objects.link(ob)
    slots = []; bm = bmesh.new()
    for p in parts:
        kind, size, loc, mname = p[:4]; opt = p[4] if len(p) > 4 else {}
        if mname not in slots: slots.append(mname)
        mi = slots.index(mname)
        R = opt.get("rot", Matrix.Identity(3))
        if kind == "box":
            vs = bmesh.ops.create_cube(bm, size=1.0)["verts"]
            for v in vs: v.co = R @ Vector((v.co.x * size[0], v.co.y * size[1], v.co.z * size[2])) + Vector(loc)
        else:  # cyl: size=(radius, _, length), axis Z/X/Y
            vs = bmesh.ops.create_cone(bm, cap_ends=opt.get("caps", True), segments=opt.get("seg", 16),
                                       radius1=size[0], radius2=size[1] or size[0], depth=size[2])["verts"]
            A = {"Z": Matrix.Identity(3), "X": Matrix.Rotation(math.pi / 2, 3, "Y"), "Y": Matrix.Rotation(math.pi / 2, 3, "X")}[opt.get("axis", "Z")]
            for v in vs: v.co = R @ (A @ v.co) + Vector(loc)
        for f in {f for v in vs for f in v.link_faces}: f.material_index = mi
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    layer = bm.loops.layers.uv.new("UVMap")
    if uv: uv(bm, layer)
    else: box_uv(bm, layer, uv_scale)
    bm.to_mesh(me); bm.free()
    for s in slots: me.materials.append(M[s])
    if bevel:
        b = ob.modifiers.new("Bevel", "BEVEL"); b.width = bevel; b.segments = 2; b.limit_method = 'ANGLE'; b.harden_normals = True
    ob.modifiers.new("WN", "WEIGHTED_NORMAL").keep_sharp = True
    return ob


def floor_uv(bm, layer):  # 2 m 판 전체가 텍스처 한 장(0..1)
    for f in bm.faces:
        for l in f.loops:
            p = l.vert.co; n = f.normal
            l[layer].uv = (p.y / 2 + .5, p.z * 4) if abs(n.x) > .5 else (p.x / 2 + .5, p.z * 4) if abs(n.y) > .5 else (p.x / 2 + .5, p.y / 2 + .5)

def beam_uv(bm, layer):  # V = 높이 0..1 (머티리얼에서 위로 갈수록 흐려짐)
    for f in bm.faces:
        for l in f.loops:
            p = l.vert.co; l[layer].uv = ((math.atan2(p.y, p.x) / math.tau) % 1, p.z / 12.0)


def build_all():
    out = {}
    # 1) 바닥판 2x2 m, 두께 3 cm. 리벳은 텍스처로 처리.
    out["SM_Int_FloorPlate"] = build("SM_Int_FloorPlate", [("box", (2, 2, .03), (0, 0, .015), "Floor")], bevel=.006, uv=floor_uv)
    # 2) 입구 문턱 패드: 받침 + 안쪽(+X)을 가리키는 쉐브론 3개.
    pad = [("box", (1.6, 2.6, .04), (0, 0, .02), "Steel"), ("box", (1.5, .1, .04), (0, 1.25, .03), "Glow"), ("box", (1.5, .1, .04), (0, -1.25, .03), "Glow")]
    for i, x in enumerate((-.45, 0, .45)):
        for s in (1, -1):
            R = Matrix.Rotation(s * math.radians(40), 3, "Z")
            pad.append(("box", (.12, .62, .03), (x + .12, s * .22, .055 + .004 * s), "Glow", {"rot": R}))
    out["SM_Int_EntryPad"] = build("SM_Int_EntryPad", pad, bevel=.004)
    # 3) 입구 기둥: 몸통 + 앞뒤 발광 띠 + 꼭대기 램프.
    out["SM_Int_EntryPylon"] = build("SM_Int_EntryPylon", [
        ("box", (.3, .3, .2), (0, 0, .1), "Steel"), ("box", (.22, .22, 3.0), (0, 0, 1.6), "Painted"),
        ("box", (.04, .08, 2.6), (.12, 0, 1.6), "Glow"), ("box", (.04, .08, 2.6), (-.12, 0, 1.6), "Glow"),
        ("cyl", (.17, 0, .3), (0, 0, 3.25), "Glow", {"seg": 16}), ("box", (.36, .36, .05), (0, 0, 3.08), "Steel")], bevel=.008)
    # 4) 빛기둥: 뚜껑 없는 원통 12 m.
    out["SM_Int_EntryBeam"] = build("SM_Int_EntryBeam", [("cyl", (.9, .55, 12), (0, 0, 6), "Beam", {"seg": 24, "caps": False})], bevel=0, uv=beam_uv)
    # 5) 사물함 4칸(뒤판 X=0, 앞면 +X).
    lk = [("box", (.49, 2.38, 1.96), (.245, 0, 1.0), "Painted"), ("box", (.52, 2.44, .06), (.26, 0, 2.01), "Steel"), ("box", (.49, 2.42, .08), (.25, 0, .04), "Steel")]
    for i in range(4):
        y = -0.9 + i * .6
        lk += [("box", (.04, .54, 1.8), (.5, y, 1.02), "Painted"), ("box", (.04, .03, .18), (.53, y + .2, 1.05), "Steel")]
        for k in range(4): lk.append(("box", (.025, .3, .025), (.525, y - .05, 1.7 - k * .06), "Steel"))
    out["SM_Int_LockerBank"] = build("SM_Int_LockerBank", lk, bevel=.006)
    # 6) 작업대 + 경사 콘솔 + 화면.
    wb = [("box", (.8, 1.8, .06), (.4, 0, .92), "Steel")]
    for x in (.06, .74):
        for y in (-.84, .84): wb.append(("box", (.06, .06, .89), (x, y, .445), "Steel"))
    wb += [("box", (.7, 1.7, .04), (.4, 0, .25), "Steel"), ("box", (.35, 1.2, .4), (.18, 0, 1.15), "Painted", {"rot": Matrix.Rotation(math.radians(-18), 3, "Y")}),
           ("box", (.02, .9, .28), (.36, 0, 1.2), "Glow", {"rot": Matrix.Rotation(math.radians(-18), 3, "Y")}),
           ("box", (.3, .4, .25), (.55, -.55, 1.075), "Crate"), ("cyl", (.08, 0, .3), (.6, .55, 1.1), "Steel", {"seg": 12})]
    out["SM_Int_Workbench"] = build("SM_Int_Workbench", wb, bevel=.006)
    # 7) 선반 + 상자.
    sh = []
    for x in (.03, .47):
        for y in (-.97, .97): sh.append(("box", (.05, .05, 2.0), (x, y, 1.0), "Steel"))
    for z in (.15, .8, 1.45, 1.95): sh.append(("box", (.5, 2.0, .04), (.25, 0, z), "Steel"))
    for z, ys in ((.17, (-.6, .1, .65)), (.82, (-.5, .45)), (1.47, (-.7, 0))):
        for y in ys: sh.append(("box", (.4, .45, .38), (.25, y, z + .205), "Crate"))
    out["SM_Int_Shelf"] = build("SM_Int_Shelf", sh, bevel=.006)
    # 8) 벽등(뒤판 X=0).
    out["SM_Int_WallLamp"] = build("SM_Int_WallLamp", [("box", (.04, .22, .3), (.02, 0, 0), "Steel"), ("box", (.08, .03, .03), (.075, 0, 0), "Steel"), ("cyl", (.07, 0, .17), (.13, 0, 0), "Glow", {"seg": 12}),
                                                         ("box", (.2, .02, .24), (.13, .09, 0), "Steel"), ("box", (.2, .02, .24), (.13, -.09, 0), "Steel"), ("box", (.21, .21, .02), (.125, 0, .125), "Steel")], bevel=.004)
    # 9) 벽 배관 3 m(Y축) + 플랜지·브래킷.
    pr = [("cyl", (.09, 0, 3), (.15, 0, 0), "Steel", {"axis": "Y", "seg": 16}), ("cyl", (.055, 0, 3), (.15, 0, -.24), "Steel", {"axis": "Y", "seg": 12})]
    for y in (-1.2, 0, 1.2):
        pr += [("cyl", (.13, 0, .05), (.15, y, 0), "Steel", {"axis": "Y", "seg": 16}), ("box", (.3, .06, .45), (.06, y + .1, -.1), "Painted")]
    out["SM_Int_PipeRun"] = build("SM_Int_PipeRun", pr, bevel=.004)
    return {k: [round(d, 3) for d in v.dimensions] for k, v in out.items()}


def export_all():
    sc = scene(); res = {}
    for ob in list(sc.collection.objects):
        bpy.ops.object.select_all(action="DESELECT")
        ob.select_set(True); bpy.context.view_layer.objects.active = ob
        path = os.path.join(HERE, ob.name + ".fbx")
        bpy.ops.export_scene.fbx(filepath=path, use_selection=True, apply_unit_scale=True, apply_scale_options='FBX_SCALE_NONE',
                                 mesh_smooth_type='FACE', use_mesh_modifiers=True, add_leaf_bones=False, bake_anim=False)
        res[ob.name] = dict(dimensions=[round(d, 4) for d in ob.dimensions], materials=[m.name for m in ob.data.materials], fbx=os.path.getsize(path))
    with open(os.path.join(HERE, "exports.json"), "w", encoding="utf-8") as f: json.dump(res, f, ensure_ascii=False, indent=2)
    return res

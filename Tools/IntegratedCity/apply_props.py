"""ST-056 해초 은신처·장비 책상 가져오기. run_review.py propsimport <label>.

Source/SourceArt/IntegratedCity/Props20261209의 FBX 2종을 /Game/IntegratedCity/Props로 가져온다.
- M_Kelp: 양면, UV V(높이 0~1)로 아래 짙은 올리브 → 끝 황갈색, 끝으로 갈수록 크게 흔들리는 물결(WPO).
- 받침 바위는 도시의 M_Rock_Basalt, 책상은 실내 키트 MI_Int_*를 그대로 쓴다.
배치는 AbyssWorld가 실행 중에 한다(맵은 바꾸지 않음). 재실행 가능.
"""
import json
from pathlib import Path
import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
src = root / "Source/SourceArt/IntegratedCity/Props20261209"
review = root / "Saved/Automation/Review/Props20261209"; review.mkdir(parents=True, exist_ok=True)
DEST = "/Game/IntegratedCity/Props"
tools = u.AssetToolsHelpers.get_asset_tools(); mel = u.MaterialEditingLibrary; lib = u.EditorAssetLibrary
world = u.EditorLoadingAndSavingUtils.load_map("/Game/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2")
u.SystemLibrary.execute_console_command(world, "Interchange.FeatureFlags.Import.FBX 0")


def expr(m, cls, x, y, **kw):
    e = mel.create_material_expression(m, cls, x, y)
    for k, v in kw.items(): e.set_editor_property(k, v)
    return e


def link(a, ao, b, bi): assert mel.connect_material_expressions(a, ao, b, bi), (a.get_name(), ao, b.get_name(), bi)


def kelp_material():
    path = f"{DEST}/M_Kelp"
    if lib.does_asset_exist(path): m = u.load_asset(path); mel.delete_all_material_expressions(m)
    else: m = tools.create_asset("M_Kelp", DEST, u.Material, u.MaterialFactoryNew())
    m.set_editor_property("two_sided", True)
    uv = expr(m, u.MaterialExpressionTextureCoordinate, -1400, 0)
    v = expr(m, u.MaterialExpressionComponentMask, -1200, 0, r=False, g=True, b=False, a=False); link(uv, "", v, "")
    low = expr(m, u.MaterialExpressionConstant3Vector, -1000, -200, constant=u.LinearColor(.02, .035, .008, 1))
    high = expr(m, u.MaterialExpressionConstant3Vector, -1000, -80, constant=u.LinearColor(.13, .11, .02, 1))
    col = expr(m, u.MaterialExpressionLinearInterpolate, -700, -150); link(low, "", col, "A"); link(high, "", col, "B"); link(v, "", col, "Alpha")
    # 잎맥 느낌: U 중앙(0.5)이 살짝 밝다.
    u_ = expr(m, u.MaterialExpressionComponentMask, -1200, 120, r=True, g=False, b=False, a=False); link(uv, "", u_, "")
    half = expr(m, u.MaterialExpressionConstant, -1200, 220, r=.5)
    d = expr(m, u.MaterialExpressionSubtract, -1050, 150); link(u_, "", d, "A"); link(half, "", d, "B")
    ad = expr(m, u.MaterialExpressionAbs, -950, 150); link(d, "", ad, "")
    vein = expr(m, u.MaterialExpressionOneMinus, -850, 150); link(ad, "", vein, "")
    vm = expr(m, u.MaterialExpressionMultiply, -700, 60); link(col, "", vm, "A"); link(vein, "", vm, "B")
    mel.connect_material_property(vm, "", u.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(expr(m, u.MaterialExpressionConstant, -400, 200, r=.42), "", u.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(expr(m, u.MaterialExpressionConstant, -400, 260, r=.25), "", u.MaterialProperty.MP_SPECULAR)
    # 흔들림: sin(Time*1.1 + 월드X/90) * V^1.6 * 22cm (X), cos(Time*.8 + 월드Y/110) * V^1.6 * 16cm (Y).
    t = expr(m, u.MaterialExpressionTime, -1400, 500)
    wp = expr(m, u.MaterialExpressionWorldPosition, -1400, 620)
    pw = expr(m, u.MaterialExpressionPower, -1000, 760); link(v, "", pw, "Base"); link(expr(m, u.MaterialExpressionConstant, -1200, 820, r=1.6), "", pw, "Exp")

    def wave(ch, speed, scale, amp, y, fn):
        mx = expr(m, u.MaterialExpressionComponentMask, -1200, y, r=ch == "X", g=ch == "Y", b=False, a=False); link(wp, "", mx, "")
        dv = expr(m, u.MaterialExpressionDivide, -1050, y); link(mx, "", dv, "A"); link(expr(m, u.MaterialExpressionConstant, -1200, y + 60, r=scale), "", dv, "B")
        ts = expr(m, u.MaterialExpressionMultiply, -1050, y - 60); link(t, "", ts, "A"); link(expr(m, u.MaterialExpressionConstant, -1200, y - 60, r=speed), "", ts, "B")
        ad_ = expr(m, u.MaterialExpressionAdd, -900, y); link(ts, "", ad_, "A"); link(dv, "", ad_, "B")
        s = expr(m, fn, -780, y); link(ad_, "", s, "")
        a = expr(m, u.MaterialExpressionMultiply, -650, y); link(s, "", a, "A"); link(pw, "", a, "B")
        return expr(m, u.MaterialExpressionMultiply, -520, y), a, amp

    outs = []
    for ch, sp, sc, amp, y, fn in (("X", 1.1, 90., 22., 500, u.MaterialExpressionSine), ("Y", .8, 110., 16., 700, u.MaterialExpressionCosine)):
        mm, a, amp = wave(ch, sp, sc, amp, y, fn); link(a, "", mm, "A"); link(expr(m, u.MaterialExpressionConstant, -650, y + 80, r=amp), "", mm, "B"); outs.append(mm)
    ap = expr(m, u.MaterialExpressionAppendVector, -380, 600); link(outs[0], "", ap, "A"); link(outs[1], "", ap, "B")
    ap3 = expr(m, u.MaterialExpressionAppendVector, -250, 600); link(ap, "", ap3, "A"); link(expr(m, u.MaterialExpressionConstant, -380, 720, r=0.), "", ap3, "B")
    mel.connect_material_property(ap3, "", u.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    mel.recompile_material(m); lib.save_loaded_asset(m); return m


def floor_glow_material():
    """ST-057 드랍 아이템 바닥 밝힘: 평면 UV 중심에서 바깥으로 부드럽게 사라지는 가산 발광(조명 원뿔 없음)."""
    path = f"{DEST}/M_FloorGlow"
    if lib.does_asset_exist(path): m = u.load_asset(path); mel.delete_all_material_expressions(m)
    else: m = tools.create_asset("M_FloorGlow", DEST, u.Material, u.MaterialFactoryNew())
    m.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("blend_mode", u.BlendMode.BLEND_ADDITIVE)
    m.set_editor_property("two_sided", True)
    uv = expr(m, u.MaterialExpressionTextureCoordinate, -1000, 0)
    half = expr(m, u.MaterialExpressionConstant2Vector, -1000, 120, r=.5, g=.5)
    d = expr(m, u.MaterialExpressionDistance, -820, 40); link(uv, "", d, "A"); link(half, "", d, "B")
    sc = expr(m, u.MaterialExpressionMultiply, -680, 40, const_b=2.); link(d, "", sc, "A")
    inv = expr(m, u.MaterialExpressionOneMinus, -560, 40); link(sc, "", inv, "")
    sat = expr(m, u.MaterialExpressionSaturate, -460, 40); link(inv, "", sat, "")
    fall = expr(m, u.MaterialExpressionPower, -360, 40); link(sat, "", fall, "Base"); link(expr(m, u.MaterialExpressionConstant, -460, 140, r=2.2), "", fall, "Exp")
    color = expr(m, u.MaterialExpressionVectorParameter, -460, -160, parameter_name="Color", default_value=u.LinearColor(.2, 1, .55, 1))
    strength = expr(m, u.MaterialExpressionScalarParameter, -460, -40, parameter_name="Strength", default_value=1.)
    cs = expr(m, u.MaterialExpressionMultiply, -260, -100); link(color, "", cs, "A"); link(strength, "", cs, "B")
    out = expr(m, u.MaterialExpressionMultiply, -140, 0); link(cs, "", out, "A"); link(fall, "", out, "B")
    mel.connect_material_property(out, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(m); lib.save_loaded_asset(m); return m


floor_glow_material()
kelp = kelp_material()
SLOTS = {"MI_Kelp": kelp, "MI_KelpRock": u.load_asset("/Game/Materials/AbyssalCity/Surfaces/M_Rock_Basalt")}
for n in ("MI_Int_Steel", "MI_Int_Painted", "MI_Int_Glow", "MI_Int_Crate"): SLOTS[n] = u.load_asset(f"/Game/IntegratedCity/Interior/Materials/{n}")
assert all(SLOTS.values()), SLOTS

exports = json.loads((src / "exports.json").read_text(encoding="utf-8")); checks = {}
for name, info in exports.items():
    if lib.does_asset_exist(f"{DEST}/{name}"): lib.delete_asset(f"{DEST}/{name}")
    task = u.AssetImportTask(); task.filename = str(src / (name + ".fbx")); task.destination_path = DEST; task.destination_name = name
    task.automated = True; task.replace_existing = True; task.replace_existing_settings = True; task.save = False; task.factory = u.FbxFactory()
    o = u.FbxImportUI(); o.import_mesh = True; o.import_as_skeletal = False; o.import_materials = False; o.import_textures = False
    o.automated_import_should_detect_type = False; o.mesh_type_to_import = u.FBXImportType.FBXIT_STATIC_MESH
    o.static_mesh_import_data.import_uniform_scale = 1.0
    o.static_mesh_import_data.combine_meshes = True; o.static_mesh_import_data.auto_generate_collision = False; o.static_mesh_import_data.generate_lightmap_u_vs = True
    task.options = o; tools.import_asset_tasks([task])
    mesh = u.load_asset(f"{DEST}/{name}"); assert mesh, name
    slots = mesh.get_editor_property("static_materials")
    for i, slot in enumerate(slots):
        key = str(slot.material_slot_name).split(".")[0]
        key = next(k for k in sorted(SLOTS, key=len, reverse=True) if key.startswith(k)); mesh.set_material(i, SLOTS[key])
    setup = mesh.get_editor_property("body_setup")
    if setup: setup.set_editor_property("collision_trace_flag", u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    lib.save_loaded_asset(mesh)
    e = mesh.get_bounds().box_extent; size = [e.x * 2, e.y * 2, e.z * 2]
    assert max(abs(a - b * 100) for a, b in zip(sorted(size), sorted(info["dimensions"]))) < 3, (name, size, info["dimensions"])
    checks[name] = dict(path=mesh.get_path_name(), size_cm=[round(s, 1) for s in size], slots=[str(s.material_slot_name) for s in slots])
(review / "props-applied.json").write_text(json.dumps(checks, ensure_ascii=False, indent=2), encoding="utf-8")
u.log("PROPS_IMPORT PASS %d meshes" % len(checks))

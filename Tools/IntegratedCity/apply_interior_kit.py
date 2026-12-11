"""ST-054 실내 키트 가져오기. run_review.py interiorkit <label>.

Source/SourceArt/IntegratedCity/Interior20261209의 블렌더 FBX 9종과 PBR 텍스처 3세트를
/Game/IntegratedCity/Interior로 가져와 머티리얼(PBR·발광·빛기둥)을 만든다. 맵은 바꾸지 않는다
(배치는 AbyssWorld가 실행 중에 한다). 같은 경로 에셋이 이미 있으면 덮어쓴다(재실행 가능).
"""
import json
from pathlib import Path
import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
src = root / "Source/SourceArt/IntegratedCity/Interior20261209"
review = root / "Saved/Automation/Review/Interior20261209"; review.mkdir(parents=True, exist_ok=True)
DEST = "/Game/IntegratedCity/Interior"
tools = u.AssetToolsHelpers.get_asset_tools()
mel = u.MaterialEditingLibrary
lib = u.EditorAssetLibrary
level = "/Game/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2"
world = u.EditorLoadingAndSavingUtils.load_map(level)
for flag in ("FBX", "PNG"): u.SystemLibrary.execute_console_command(world, f"Interchange.FeatureFlags.Import.{flag} 0")


def import_texture(png):
    task = u.AssetImportTask(); task.filename = str(png); task.destination_path = DEST + "/Textures"
    task.destination_name = png.stem; task.automated = True; task.replace_existing = True; task.save = False; task.factory = u.TextureFactory()
    tools.import_asset_tasks([task])
    t = u.load_asset(f"{DEST}/Textures/{png.stem}"); assert t, png
    if png.stem.endswith("_N"):
        t.set_editor_property("compression_settings", u.TextureCompressionSettings.TC_NORMALMAP); t.set_editor_property("srgb", False)
    elif png.stem.endswith("_ORM"):
        t.set_editor_property("compression_settings", u.TextureCompressionSettings.TC_MASKS); t.set_editor_property("srgb", False)
    lib.save_loaded_asset(t); return t


def fresh_material(name):
    path = f"{DEST}/Materials/{name}"
    if lib.does_asset_exist(path):
        m = u.load_asset(path); mel.delete_all_material_expressions(m)
    else:
        m = tools.create_asset(name, DEST + "/Materials", u.Material, u.MaterialFactoryNew())
    # 실행 중 ISM으로 배치하므로 쿠킹 빌드에서도 기본 머티리얼로 떨어지지 않게 사용처를 미리 켠다.
    m.set_editor_property("used_with_instanced_static_meshes", True)
    return m


def expr(m, cls, x, y): return mel.create_material_expression(m, cls, x, y)


def master_pbr():
    m = fresh_material("M_Int_PBR")
    uv = expr(m, u.MaterialExpressionTextureCoordinate, -1200, 0)
    sc = expr(m, u.MaterialExpressionScalarParameter, -1200, 150); sc.set_editor_property("parameter_name", "UVScale"); sc.set_editor_property("default_value", 1.0)
    mul = expr(m, u.MaterialExpressionMultiply, -1000, 50); mel.connect_material_expressions(uv, "", mul, "A"); mel.connect_material_expressions(sc, "", mul, "B")
    samplers = {}
    for i, (key, stype) in enumerate((("BC", u.MaterialSamplerType.SAMPLERTYPE_COLOR), ("N", u.MaterialSamplerType.SAMPLERTYPE_NORMAL), ("ORM", u.MaterialSamplerType.SAMPLERTYPE_MASKS))):
        s = expr(m, u.MaterialExpressionTextureSampleParameter2D, -800, -300 + i * 300)
        s.set_editor_property("parameter_name", key); s.set_editor_property("sampler_type", stype)
        s.set_editor_property("texture", u.load_asset(f"{DEST}/Textures/T_Int_Floor_{key}"))
        mel.connect_material_expressions(mul, "", s, "UVs"); samplers[key] = s
    tint = expr(m, u.MaterialExpressionVectorParameter, -800, -500); tint.set_editor_property("parameter_name", "Tint"); tint.set_editor_property("default_value", u.LinearColor(1, 1, 1, 1))
    bc = expr(m, u.MaterialExpressionMultiply, -400, -350); mel.connect_material_expressions(samplers["BC"], "RGB", bc, "A"); mel.connect_material_expressions(tint, "", bc, "B")
    mel.connect_material_property(bc, "", u.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(samplers["N"], "RGB", u.MaterialProperty.MP_NORMAL)
    mel.connect_material_property(samplers["ORM"], "R", u.MaterialProperty.MP_AMBIENT_OCCLUSION)
    mel.connect_material_property(samplers["ORM"], "G", u.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(samplers["ORM"], "B", u.MaterialProperty.MP_METALLIC)
    mel.recompile_material(m); lib.save_loaded_asset(m); return m


def master_glow():
    m = fresh_material("M_Int_Glow")
    col = expr(m, u.MaterialExpressionVectorParameter, -800, 0); col.set_editor_property("parameter_name", "Color"); col.set_editor_property("default_value", u.LinearColor(.2, .9, .8, 1))
    st = expr(m, u.MaterialExpressionScalarParameter, -800, 200); st.set_editor_property("parameter_name", "Strength"); st.set_editor_property("default_value", 12.0)
    pu = expr(m, u.MaterialExpressionScalarParameter, -800, 300); pu.set_editor_property("parameter_name", "Pulse"); pu.set_editor_property("default_value", 1.0)
    a = expr(m, u.MaterialExpressionMultiply, -500, 200); mel.connect_material_expressions(st, "", a, "A"); mel.connect_material_expressions(pu, "", a, "B")
    e = expr(m, u.MaterialExpressionMultiply, -300, 100); mel.connect_material_expressions(col, "", e, "A"); mel.connect_material_expressions(a, "", e, "B")
    k = expr(m, u.MaterialExpressionConstant, -500, -100); k.set_editor_property("r", .15)
    b = expr(m, u.MaterialExpressionMultiply, -300, -50); mel.connect_material_expressions(col, "", b, "A"); mel.connect_material_expressions(k, "", b, "B")
    r = expr(m, u.MaterialExpressionConstant, -300, 300); r.set_editor_property("r", .25)
    mel.connect_material_property(b, "", u.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(e, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.connect_material_property(r, "", u.MaterialProperty.MP_ROUGHNESS)
    mel.recompile_material(m); lib.save_loaded_asset(m); return m


def master_beam():
    m = fresh_material("M_Int_Beam")
    m.set_editor_property("blend_mode", u.BlendMode.BLEND_ADDITIVE); m.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("two_sided", True)
    col = expr(m, u.MaterialExpressionVectorParameter, -900, 0); col.set_editor_property("parameter_name", "Color"); col.set_editor_property("default_value", u.LinearColor(.2, .9, .8, 1))
    st = expr(m, u.MaterialExpressionScalarParameter, -900, 150); st.set_editor_property("parameter_name", "Strength"); st.set_editor_property("default_value", 2.5)
    pu = expr(m, u.MaterialExpressionScalarParameter, -900, 250); pu.set_editor_property("parameter_name", "Pulse"); pu.set_editor_property("default_value", 1.0)
    uv = expr(m, u.MaterialExpressionTextureCoordinate, -1100, 400)
    g = expr(m, u.MaterialExpressionComponentMask, -900, 400); g.set_editor_property("r", False); g.set_editor_property("g", True)
    mel.connect_material_expressions(uv, "", g, "")
    inv = expr(m, u.MaterialExpressionOneMinus, -750, 400); mel.connect_material_expressions(g, "", inv, "")
    pw = expr(m, u.MaterialExpressionPower, -600, 400); e2 = expr(m, u.MaterialExpressionConstant, -750, 500); e2.set_editor_property("r", 2.2)
    mel.connect_material_expressions(inv, "", pw, "Base"); mel.connect_material_expressions(e2, "", pw, "Exponent")
    a = expr(m, u.MaterialExpressionMultiply, -600, 200); mel.connect_material_expressions(st, "", a, "A"); mel.connect_material_expressions(pu, "", a, "B")
    b = expr(m, u.MaterialExpressionMultiply, -450, 300); mel.connect_material_expressions(a, "", b, "A"); mel.connect_material_expressions(pw, "", b, "B")
    e = expr(m, u.MaterialExpressionMultiply, -300, 100); mel.connect_material_expressions(col, "", e, "A"); mel.connect_material_expressions(b, "", e, "B")
    mel.connect_material_property(e, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(m); lib.save_loaded_asset(m); return m


def instance(name, parent, tex=None, tint=None, uvscale=None, vec=None):
    path = f"{DEST}/Materials/{name}"
    mi = u.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset(name, DEST + "/Materials", u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(mi, parent)
    if tex:
        for key in ("BC", "N", "ORM"): mel.set_material_instance_texture_parameter_value(mi, key, u.load_asset(f"{DEST}/Textures/T_Int_{tex}_{key}"))
    if tint: mel.set_material_instance_vector_parameter_value(mi, "Tint", u.LinearColor(*tint, 1))
    if uvscale: mel.set_material_instance_scalar_parameter_value(mi, "UVScale", uvscale)
    if vec: mel.set_material_instance_vector_parameter_value(mi, "Color", u.LinearColor(*vec, 1))
    lib.save_loaded_asset(mi); return mi


for png in sorted((src / "tex").glob("*.png")): import_texture(png)
pbr, glow, beam = master_pbr(), master_glow(), master_beam()
mis = dict(MI_Int_Floor=instance("MI_Int_Floor", pbr, "Floor"), MI_Int_Painted=instance("MI_Int_Painted", pbr, "Painted"),
           MI_Int_Steel=instance("MI_Int_Steel", pbr, "Steel"), MI_Int_Crate=instance("MI_Int_Crate", pbr, "Painted", tint=(2.6, 1.1, .45)),
           MI_Int_Glow=instance("MI_Int_Glow", glow, vec=(.2, .9, .8)), MI_Int_Beam=instance("MI_Int_Beam", beam, vec=(.2, .9, .8)))

exports = json.loads((src / "exports.json").read_text(encoding="utf-8")); checks = {}
for name, info in exports.items():
    if lib.does_asset_exist(f"{DEST}/{name}"): lib.delete_asset(f"{DEST}/{name}")  # 이전 가져오기 설정이 남지 않게
    task = u.AssetImportTask(); task.filename = str(src / (name + ".fbx")); task.destination_path = DEST; task.destination_name = name
    task.automated = True; task.replace_existing = True; task.replace_existing_settings = True; task.save = False; task.factory = u.FbxFactory()
    o = u.FbxImportUI(); o.import_mesh = True; o.import_as_skeletal = False; o.import_materials = False; o.import_textures = False
    o.automated_import_should_detect_type = False; o.mesh_type_to_import = u.FBXImportType.FBXIT_STATIC_MESH
    o.static_mesh_import_data.import_uniform_scale = 1.0  # 블렌더 FBX(apply_unit_scale)가 이미 cm; o.static_mesh_import_data.convert_scene_unit = False
    o.static_mesh_import_data.combine_meshes = True; o.static_mesh_import_data.auto_generate_collision = False; o.static_mesh_import_data.generate_lightmap_u_vs = True
    task.options = o; tools.import_asset_tasks([task])
    mesh = u.load_asset(f"{DEST}/{name}"); assert mesh, name
    slots = mesh.get_editor_property("static_materials")
    for i, slot in enumerate(slots):
        key = str(slot.material_slot_name).split(".")[0]
        key = next(k for k in mis if key.startswith(k)); mesh.set_material(i, mis[key])
    setup = mesh.get_editor_property("body_setup")
    if setup: setup.set_editor_property("collision_trace_flag", u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    lib.save_loaded_asset(mesh)
    e = mesh.get_bounds().box_extent; size = [e.x * 2, e.y * 2, e.z * 2]
    assert max(abs(a - b * 100) for a, b in zip(sorted(size), sorted(info["dimensions"]))) < 2, (name, size, info["dimensions"])
    checks[name] = dict(path=mesh.get_path_name(), size_cm=[round(s, 1) for s in size], slots=[str(s.material_slot_name) for s in slots])
(review / "kit-applied.json").write_text(json.dumps(dict(assets=checks, materials=list(mis)), ensure_ascii=False, indent=2), encoding="utf-8")
u.log("INTERIOR_KIT PASS %d meshes, %d materials" % (len(checks), len(mis)))

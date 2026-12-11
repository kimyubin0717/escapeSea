"""ST-055 전체 텍스처 품질 개선. run_review.py weathering <label>.

사용자 지시(2026-12-09): 건물·오브젝트·몬스터 텍스처가 단순하니 바닷속 테마에 맞춰 녹·광택·비늘을 살린다.
- 건물·도로·소품(단색 머티리얼): 월드 정렬(트라이플래너) 마모 마스크·디테일 노멀을 덧입힌다(UV와 무관).
  stone=실트·물이끼 얼룩/물때/패임, metal=녹 번짐·긁힘·광택 얼룩, paint=도장 위 녹물, glass=광택 강화+물때 막.
- 몬스터: 어류(긴턱 심해어·심해 장어)는 비늘 노멀·홈 어둡게·비늘 중앙 광택, 나머지는 젖은 광택과 미세 요철.
원본 .uasset은 Texture20261209/Before/에 처음 한 번 복사하고, 적용한 머티리얼은 weathering-applied.json에 남겨 다시 적용하지 않는다.
"""
import json, shutil
from pathlib import Path
import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
review = root / "Saved/Automation/Review/Texture20261209"; review.mkdir(parents=True, exist_ok=True)
receipt_path = review / "weathering-applied.json"
done = json.loads(receipt_path.read_text(encoding="utf-8")) if receipt_path.exists() else {}
src = root / "Source/SourceArt/IntegratedCity/Texture20261209/tex"
DEST = "/Game/IntegratedCity/Weathering"
tools = u.AssetToolsHelpers.get_asset_tools(); mel = u.MaterialEditingLibrary; lib = u.EditorAssetLibrary; P = u.MaterialProperty
world = u.EditorLoadingAndSavingUtils.load_map("/Game/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2")
for flag in ("FBX", "PNG"): u.SystemLibrary.execute_console_command(world, f"Interchange.FeatureFlags.Import.{flag} 0")

TEX = {}
for png in sorted(src.glob("*.png")):
    t = u.AssetImportTask(); t.filename = str(png); t.destination_path = DEST + "/Textures"; t.destination_name = png.stem
    t.automated = True; t.replace_existing = True; t.save = False; t.factory = u.TextureFactory(); tools.import_asset_tasks([t])
    a = u.load_asset(f"{DEST}/Textures/{png.stem}"); assert a, png
    a.set_editor_property("compression_settings", u.TextureCompressionSettings.TC_NORMALMAP if png.stem.endswith("_N") else u.TextureCompressionSettings.TC_MASKS)
    a.set_editor_property("srgb", False); lib.save_loaded_asset(a); TEX[png.stem] = a

WAT = u.load_asset("/Engine/Functions/Engine_MaterialFunctions01/Texturing/WorldAlignedTexture")
WAN = u.load_asset("/Engine/Functions/Engine_MaterialFunctions01/Texturing/WorldAlignedNormal")
BLEND = u.load_asset("/Engine/Functions/Engine_MaterialFunctions02/Utility/BlendAngleCorrectedNormals")
assert WAT and WAN and BLEND, (WAT, WAN, BLEND)

KINDS = {  # 얼룩색(선형), 마스크 R·G 가중, 목표 거칠기, 패임 어둡게, 노멀 세기, 투영 크기(cm), 금속성 감소
    "stone": dict(stain=(.035, .045, .03), a=.55, b=.35, rough=.95, pit=.35, n=.75, size=260, demetal=0),
    "metal": dict(stain=(.2, .06, .02), a=.6, b=.45, rough=.85, pit=.3, n=.6, size=180, demetal=.8),
    "paint": dict(stain=(.17, .055, .02), a=.4, b=.55, rough=.8, pit=.25, n=.5, size=180, demetal=.5),
    "glass": dict(stain=(.03, .05, .04), a=.25, b=.3, rough=None, pit=0, n=0, size=300, demetal=0),
}
TARGETS = {
    "stone": ["M_CobbleStone_Rough", "M_Rock_Basalt", "M_City_Asphalt", "M_City_Curb", "M_City_Paving", "M_Concrete_Grime", "M_Concrete_Tiles",
              "CP_Concrete_Shadow", "CP_Concrete_Shadow_002", "CP_Concrete", "CP_Concrete_002", "M_Urban_Basalt", "M_Urban_Brick", "M_Urban_Concrete",
              "M_Breakwater", "CP_Oxide_Ceramic", "CP_Oxide_Ceramic_002", "M_StreetLamp_Concrete"],
    "metal": ["CP_Graphite", "CP_Graphite_002", "CP_Brushed_Alloy", "CP_Brushed_Alloy_002", "M_Urban_DarkMetal", "M_BaySteel", "M_BerthSteel",
              "M_BerthGraphite", "M_StreetLamp_Metal", "M_Neon_Graphite", "M_Metal_Steel"],
    "paint": ["CP_Petrol_Panel", "CP_Petrol_Panel_002", "M_Urban_PaintedSteel", "M_Urban_Cabinet", "M_Urban_Enamel", "M_BayIvory", "M_BayAmber",
              "M_BerthAmber", "M_BerthIvory", "M_StreetLamp_Hazard", "CP_Vermilion_002"],
    "glass": ["CP_Night_Glass", "CP_Night_Glass_002", "M_Urban_BlueGlass", "CP_Rose_Glass", "CP_Rose_Glass_002", "M_Neon_CurtainGlass"],
}
MONSTERS = {"/Game/IntegratedCity/Monsters/Gigantura/M_Gigantura": "scales", "/Game/IntegratedCity/Monsters/DeepSeaEel/M_DeepSeaEel": "scales",
            "/Game/IntegratedCity/Monsters/Kraken/M_Kraken_Baked": "wet", "/Game/IntegratedCity/Monsters/BobbitWorm/M_BobbitWorm": "wet",
            "/Game/IntegratedCity/Monsters/GiantIsopod/M_GiantIsopod_Baked": "chitin", "/Game/IntegratedCity/Monsters/GiantStarfish/M_GiantStarfish": "bumpy",
            "/Game/IntegratedCity/Monsters/SeaSpider/M_SeaSpider": "chitin"}
inputs = json.loads((review / "inputs.json").read_text(encoding="utf-8"))
by_name = {}
for path in inputs: by_name.setdefault(path.split("/")[-1], []).append(path)

X0 = -2400
SCALE_TILE = 9.0  # 비늘 크기(UV 반복 수). 14는 그물처럼 잘게 보였다.


def node(m, cls, x, y, **props):
    e = mel.create_material_expression(m, cls, X0 + x, y)
    for k, v in props.items(): e.set_editor_property(k, v)
    return e


def const(m, v, x, y):
    if isinstance(v, (tuple, list)): return node(m, u.MaterialExpressionConstant3Vector, x, y, constant=u.LinearColor(*v, 1))
    return node(m, u.MaterialExpressionConstant, x, y, r=float(v))


def link(a, ao, b, bi): assert mel.connect_material_expressions(a, ao, b, bi), (a.get_name(), ao, b.get_name(), bi)


def current(m, prop):
    n = mel.get_material_property_input_node(m, prop)
    return (n, mel.get_material_property_input_node_output_name(m, prop)) if n else (None, "")


def mask(m, cls_fn, tex, size, y, uv_tiling=None):
    """월드 정렬(또는 UV 타일) 텍스처 샘플. 출력 (노드, 출력 이름)."""
    if uv_tiling:
        uv = node(m, u.MaterialExpressionTextureCoordinate, 0, y, u_tiling=uv_tiling, v_tiling=uv_tiling)
        s = node(m, u.MaterialExpressionTextureSample, 200, y, texture=tex,
                 sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL if tex.get_name().endswith("_N") else u.MaterialSamplerType.SAMPLERTYPE_MASKS)
        link(uv, "", s, "UVs"); return s, "RGB"
    to = node(m, u.MaterialExpressionTextureObject, 0, y, texture=tex,
              sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL if tex.get_name().endswith("_N") else u.MaterialSamplerType.SAMPLERTYPE_MASKS)
    f = node(m, u.MaterialExpressionMaterialFunctionCall, 200, y); f.set_editor_property("material_function", cls_fn)
    link(to, "", f, "TextureObject"); link(const(m, (size, size, size), 0, y + 120), "", f, "TextureSize")
    return f, "XYZ Texture"


def channel(m, src, out, ch, x, y):
    c = node(m, u.MaterialExpressionComponentMask, x, y, r=ch == "R", g=ch == "G", b=ch == "B", a=False)
    link(src, out, c, ""); return c


def lerp(m, a, ao, b, bo, alpha, x, y):
    l = node(m, u.MaterialExpressionLinearInterpolate, x, y)
    link(a, ao, l, "A"); link(b, bo, l, "B"); link(alpha, "", l, "Alpha"); return l


def mul(m, a, ao, b, bo, x, y):
    e = node(m, u.MaterialExpressionMultiply, x, y); link(a, ao, e, "A"); link(b, bo, e, "B"); return e


def blend_normal(m, base, base_out, detail, detail_out, strength, x, y):
    flat = const(m, (0, 0, 1), x - 200, y + 80)
    d = lerp(m, flat, "", detail, detail_out, const(m, strength, x - 200, y + 160), x, y)
    if not base: return d
    f = node(m, u.MaterialExpressionMaterialFunctionCall, x + 200, y); f.set_editor_property("material_function", BLEND)
    link(base, base_out, f, "BaseNormal"); link(d, "", f, "AdditionalNormal"); return f


def backup(path):
    pkg = root / "Content" / (path.removeprefix("/Game/") + ".uasset")
    dest = review / "Before" / pkg.relative_to(root / "Content")
    dest.parent.mkdir(parents=True, exist_ok=True)
    if not dest.exists(): shutil.copy2(pkg, dest)


def weather(path, kind, size=None):
    m = u.load_asset(path); k = dict(KINDS[kind]); k["size"] = size or k["size"]
    assert isinstance(m, u.Material) and not m.get_editor_property("use_material_attributes"), path
    backup(path)
    bc, bco = current(m, P.MP_BASE_COLOR); rough, ro = current(m, P.MP_ROUGHNESS); nrm, no = current(m, P.MP_NORMAL); met, mo = current(m, P.MP_METALLIC)
    if not bc: return "skip: no base color"
    mk, mko = mask(m, WAT, TEX["T_Detail_Wear_M"], k["size"], 0)
    grime, streak, pits = (channel(m, mk, mko, c, 450, i * 120) for i, c in enumerate("RGB"))
    w = node(m, u.MaterialExpressionAdd, 650, 0)
    link(mul(m, grime, "", const(m, k["a"], 450, 400), "", 550, -60), "", w, "A")
    link(mul(m, streak, "", const(m, k["b"], 450, 480), "", 550, 60), "", w, "B")
    wc = node(m, u.MaterialExpressionSaturate, 800, 0); link(w, "", wc, "")
    stained = lerp(m, bc, bco, const(m, k["stain"], 800, -200), "", wc, 1000, -150)
    if k["pit"]:
        dark = node(m, u.MaterialExpressionOneMinus, 1000, 150); link(mul(m, pits, "", const(m, k["pit"], 900, 250), "", 950, 200), "", dark, "")
        stained = mul(m, stained, "", dark, "", 1200, -100)
    mel.connect_material_property(stained, "", P.MP_BASE_COLOR)
    base_r = (rough, ro) if rough else (const(m, .5, 1000, 300), "")
    if k["rough"] is None:  # 유리: 광택을 살리고 물때 막만 살짝 거칠게
        r = lerp(m, mul(m, base_r[0], base_r[1], const(m, .35, 1000, 380), "", 1100, 330), "", const(m, .7, 1100, 420), "", wc, 1250, 350)
    else:
        r = lerp(m, base_r[0], base_r[1], const(m, k["rough"], 1000, 420), "", wc, 1250, 350)
    mel.connect_material_property(r, "", P.MP_ROUGHNESS)
    if k["demetal"] and met:
        f = node(m, u.MaterialExpressionOneMinus, 1150, 560); link(mul(m, wc, "", const(m, k["demetal"], 1000, 600), "", 1080, 560), "", f, "")
        mel.connect_material_property(mul(m, met, mo, f, "", 1300, 520), "", P.MP_METALLIC)
    if k["n"]:
        dn, dno = mask(m, WAN, TEX["T_Detail_Wear_N"], k["size"], 800)
        mel.connect_material_property(blend_normal(m, nrm, no, dn, dno, k["n"], 1300, 800), "", P.MP_NORMAL)
    mel.recompile_material(m); lib.save_loaded_asset(m); return "ok"


def monster(path, kind):
    m = u.load_asset(path); assert isinstance(m, u.Material), path
    backup(path)
    bc, bco = current(m, P.MP_BASE_COLOR); rough, ro = current(m, P.MP_ROUGHNESS); nrm, no = current(m, P.MP_NORMAL)
    base_r = (rough, ro) if rough else (const(m, .5, 1000, 300), "")
    if kind == "scales":
        sm, smo = mask(m, None, TEX["T_Detail_Scales_M"], 0, 0, uv_tiling=SCALE_TILE)
        rim, top = channel(m, sm, smo, "R", 450, 0), channel(m, sm, smo, "G", 450, 120)
        groove = node(m, u.MaterialExpressionOneMinus, 650, 0); link(mul(m, rim, "", const(m, .5, 450, 300), "", 550, 0), "", groove, "")
        shine = node(m, u.MaterialExpressionAdd, 650, 120); link(const(m, 1, 450, 400), "", shine, "A"); link(mul(m, top, "", const(m, .12, 450, 480), "", 550, 120), "", shine, "B")
        mel.connect_material_property(mul(m, mul(m, bc, bco, groove, "", 850, -100), "", shine, "", 1000, -60), "", P.MP_BASE_COLOR)
        # 비늘 중앙은 매끈하게(광택), 홈은 거칠게.
        rr = lerp(m, const(m, .55, 850, 250), "", const(m, 1.15, 850, 330), "", rim, 1000, 280)
        r = node(m, u.MaterialExpressionSaturate, 1300, 300); link(mul(m, base_r[0], base_r[1], rr, "", 1150, 300), "", r, "")
        mel.connect_material_property(r, "", P.MP_ROUGHNESS)
        dn, dno = mask(m, None, TEX["T_Detail_Scales_N"], 0, 800, uv_tiling=SCALE_TILE)
        mel.connect_material_property(blend_normal(m, nrm, no, dn, dno, 1.0, 1300, 800), "", P.MP_NORMAL)
    else:
        gloss = {"wet": .55, "chitin": .45, "bumpy": .7}[kind]
        r = mul(m, base_r[0], base_r[1], const(m, gloss, 1000, 380), "", 1150, 330)
        mel.connect_material_property(r, "", P.MP_ROUGHNESS)
        dn, dno = mask(m, None, TEX["T_Detail_Wear_N"], 0, 800, uv_tiling={"wet": 6.0, "chitin": 8.0, "bumpy": 10.0}[kind])
        mel.connect_material_property(blend_normal(m, nrm, no, dn, dno, {"wet": .45, "chitin": .5, "bumpy": .9}[kind], 1300, 800), "", P.MP_NORMAL)
        if kind == "bumpy" and bc:  # 단색 불가사리: 요철 마스크로 색 변화
            mk, mko = mask(m, None, TEX["T_Detail_Wear_M"], 0, 0, uv_tiling=10.0)
            g = channel(m, mk, mko, "R", 450, 0)
            mel.connect_material_property(lerp(m, bc, bco, mul(m, bc, bco, const(m, .55, 800, -100), "", 900, -100), "", g, 1100, -100), "", P.MP_BASE_COLOR)
    mel.recompile_material(m); lib.save_loaded_asset(m); return "ok"


# 수집품(땅에 놓인 정지 물체): 작은 물체라 투영 크기를 줄인다. 잠수함에 붙는 M_Sub*는 움직이므로 제외.
SALVAGE = {"metal": ["Battery_Metal", "CopperWire_Copper", "DomeGlass_Bolt", "DomeGlass_Ring", "Part_Brass", "Part_Steel", "Part_Gold", "Rotor_Copper",
                     "Rotor_Core", "Rotor_Shaft", "ScubaTank_Chrome", "ScubaTank_Knob", "TankBand_Buckle", "TankBand_Steel", "Sealant_Tin", "Part_Canister"],
           "paint": ["Battery_Case", "Battery_Hazard", "Battery_Red", "ScubaTank_Paint", "ScubaTank_Band", "Part_Red", "Part_Yellow", "Part_Dark", "Sealant_Stripe"],
           "glass": ["DomeGlass_Acrylic", "Part_Glass"]}
report = {}


def save_receipt(): receipt_path.write_text(json.dumps(done, ensure_ascii=False, indent=1), encoding="utf-8")  # 중간 실패 시 이중 적용 방지


for kind, names in TARGETS.items():
    for name in names:
        for path in by_name.get(name, []):
            if path in done: report[path] = "already"; continue
            report[path] = weather(path, kind); done[path] = kind; save_receipt()
for kind, names in SALVAGE.items():
    for name in names:
        path = "/Game/IntegratedCity/Salvage/Meshes/M_" + name
        if path in done: report[path] = "already"; continue
        report[path] = weather(path, kind, 45 if kind != "glass" else 60); done[path] = "salvage:" + kind; save_receipt()
for path, kind in MONSTERS.items():
    if path in done: report[path] = "already"; continue
    report[path] = monster(path, kind); done[path] = "monster:" + kind; save_receipt()
def scale_sheen(path):
    """2차: 어류 몸색이 거의 검정이라 노멀만으로는 어두운 바다에서 비늘이 안 보인다.
    비늘 중앙은 은빛으로 밝히고, 비늘 테두리에 아주 약한 청록 발광을 더해 비늘 무늬를 드러낸다."""
    m = u.load_asset(path)
    bc, bco = current(m, P.MP_BASE_COLOR); em, emo = current(m, P.MP_EMISSIVE_COLOR)
    sm, smo = mask(m, None, TEX["T_Detail_Scales_M"], 0, -900, uv_tiling=SCALE_TILE)
    rim, top = channel(m, sm, smo, "R", 450, -900), channel(m, sm, smo, "G", 450, -780)
    silver = lerp(m, bc, bco, const(m, (.16, .19, .2), 700, -1000), "", mul(m, top, "", const(m, .3, 500, -700), "", 650, -760), 900, -950)
    mel.connect_material_property(silver, "", P.MP_BASE_COLOR)
    glow = mul(m, rim, "", const(m, (.014, .045, .05), 650, -600), "", 800, -620)
    if em:
        a = node(m, u.MaterialExpressionAdd, 1000, -600); link(em, emo, a, "A"); link(glow, "", a, "B"); glow = a
    mel.connect_material_property(glow, "", P.MP_EMISSIVE_COLOR)
    mel.recompile_material(m); lib.save_loaded_asset(m); return "ok"


for path, kind in MONSTERS.items():
    if kind != "scales": continue
    key = path + "#sheen"
    if key in done: report[key] = "already"; continue
    report[key] = scale_sheen(path); done[key] = "monster:sheen"; save_receipt()
receipt_path.write_text(json.dumps(done, ensure_ascii=False, indent=1), encoding="utf-8")
(review / "weathering-report.json").write_text(json.dumps(report, ensure_ascii=False, indent=1), encoding="utf-8")
u.log("WEATHERING PASS %d materials (%d new)" % (len(report), sum(v == "ok" for v in report.values())))

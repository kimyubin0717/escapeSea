"""ST-049 전체 톤 통일(오프닝 영상의 녹회색 안개 톤). run_review.py toneapply <label>.

1단계(Graded 폴더 없음): 대상 색 텍스처 원본을 PNG로 내보내고 manifest.json(원래 재질 색 포함)을 쓴다. 에셋은 수정하지 않는다.
   → 이후 Tools/QA/grade_tone_cuda.py 가 Original/ → Graded/ 를 만든다.
2단계(Graded 있음): 같은 텍스처 에셋에 재임포트(설정 유지), 단색 재질 색을 manifest의 원래 값 기준으로 보정,
   Harbor_Mk2 맵의 안개/후처리를 조정하고 해당 패키지만 저장한다. 원래 값 기준이라 다시 실행해도 누적되지 않는다.
UI(/Game/UI)·노멀·마스크·데이터 텍스처는 제외한다.
"""
import colorsys, json, re, shutil
from pathlib import Path
import unreal as u

project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
work = project / "Source/SourceArt/Tone20261208"
backup = Path("C:/Users/pkt10/EscapeSeaTone20261208/Before")
report_dir = project / "Saved/Automation/Review/Tone20261208"; report_dir.mkdir(parents=True, exist_ok=True)
MAP = "/Game/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2"
reg = u.AssetRegistryHelpers.get_asset_registry(); mel = u.MaterialEditingLibrary; lib = u.EditorAssetLibrary
DATA = re.compile(r"(_N$|_M$|Normal|Rough|ORM|Mask|Height|Metal|_AO|Occlusion|Opacity|Disp|Spec|Noise|MacroVariation)", re.I)
EMISSIVE = re.compile(r"(Emiss|Emit|Glow)", re.I)
# Gameplay-readable colours (pickups, gear, hazards, the hero submarine, creatures) are only lightly graded.
ACCENT = re.compile(r"(/NautilusMk2/|/Player/|/Monsters/|/Equipment/|/Salvage/|M_Part_|M_Battery_|M_BCD|M_Fin_|M_Reg_|M_Mask_|M_Welder|M_DiveLight|Hazard|M_Sub_OK|M_Sub_Warning|AlarmRed|ScubaTank|Sealant|Rotor_|StatusGreen|M_FX)", re.I)
VECTOR_NAMES = ("Param", "Color", "DiffuseColor", "Base Color tint", "BaseColor")


def assets(cls):
    f = u.ARFilter(class_paths=[u.TopLevelAssetPath("/Script/Engine", cls)], package_paths=["/Game"], recursive_paths=True)
    return [a for a in reg.get_assets(f) if not str(a.package_name).startswith(("/Game/Developers", "/Game/UI"))]


def grade(rgb, kind):
    """Same transform as grade_tone_cuda.py, on linear colour."""
    r, g, b = rgb
    if kind == "env":
        h, l, s = colorsys.rgb_to_hls(*(min(max(c, 0), 1) for c in rgb))
        if s > .4 and (.72 < h < .96):  # magenta/violet neon -> teal at the same luminance (opening has no pink)
            lum = .2126 * r + .7152 * g + .0722 * b; mix = s * .55
            r, g, b = (lum + (t * lum / .492 - lum) * mix for t in (.12, .60, .52))
        lum = .2126 * r + .7152 * g + .0722 * b; sat, tint = .62, (.90, 1.0, .90)
    else:
        lum = .2126 * r + .7152 * g + .0722 * b; sat, tint = .88, (.97, 1.0, .96)
    return [(lum + (c - lum) * sat) * t for c, t in zip((r, g, b), tint)]


def vector_expression(mat, name):
    for i in range(48):
        e = u.find_object(None, f"{mat.get_path_name()}:MaterialExpressionVectorParameter_{i}")
        if e is None: continue
        if str(e.get_editor_property("parameter_name")) == name: return e
    return None


def collect():
    textures, materials = [], []
    for a in assets("Texture2D"):
        t = a.get_asset(); name = str(a.asset_name)
        if not t.srgb or DATA.search(name): continue
        textures.append(dict(path=str(a.package_name), name=name, kind="emissive" if EMISSIVE.search(name) else ("accent" if ACCENT.search(str(a.package_name)) else "env")))
    for a in assets("Material") + assets("MaterialInstanceConstant"):
        m = a.get_asset(); path = str(a.package_name); kind = "accent" if ACCENT.search(path) else "env"
        names = [str(n) for n in mel.get_vector_parameter_names(m)]
        for n in names:
            if n not in VECTOR_NAMES: continue
            if isinstance(m, u.MaterialInstanceConstant):
                c = mel.get_material_instance_vector_parameter_value(m, n)
            else:
                c = mel.get_material_default_vector_parameter_value(m, n)
            if max(c.r, c.g, c.b) > 1.5: continue  # HDR emissive tints stay as authored
            materials.append(dict(path=path, cls=m.get_class().get_name(), param=n, kind=kind, rgb=[c.r, c.g, c.b], a=c.a))
    return textures, materials


manifest_path = work / "manifest.json"; graded = work / "Graded"
if not graded.exists():
    textures, materials = collect(); (work / "Original").mkdir(parents=True, exist_ok=True)
    failed = []
    for t in textures:
        out = work / "Original" / (t["path"].lstrip("/").replace("/", "__") + ".png")
        task = u.AssetExportTask(); task.object = lib.load_asset(t["path"]); task.filename = str(out)
        task.automated = True; task.prompt = False; task.replace_identical = True
        if not u.Exporter.run_asset_export_task(task) or not out.exists(): failed.append(t["path"])
        else: t["file"] = out.name
    probe = next((m for m in materials if m["cls"] == "Material"), None)
    found = bool(probe and vector_expression(lib.load_asset(probe["path"]), probe["param"]))
    manifest_path.write_text(json.dumps(dict(textures=textures, materials=materials, export_failed=failed, expression_probe=found), ensure_ascii=False, indent=1), encoding="utf-8")
    u.log(f"TONE_EXPORT PASS textures={len(textures)} exported={len(textures)-len(failed)} materials={len(materials)} expression_probe={found}")
else:
    man = json.loads(manifest_path.read_text(encoding="utf-8")); fails = []; changed = set()
    # Back up every package we may touch, once.
    pkgs = {t["path"] for t in man["textures"] if t.get("file")} | {m["path"] for m in man["materials"]} | {MAP}
    for p in sorted(pkgs):
        src = project / "Content" / (p[len("/Game/"):] + (".umap" if p == MAP else ".uasset")); dst = backup / src.relative_to(project / "Content")
        if src.exists() and not dst.exists(): dst.parent.mkdir(parents=True, exist_ok=True); shutil.copy2(src, dst)
    tools = u.AssetToolsHelpers.get_asset_tools()
    # Interchange texture import asserts on Slate inside the commandlet; use the legacy texture factory.
    for flag in ("Interchange.FeatureFlags.Import.PNG", "Interchange.FeatureFlags.Import.Textures"):
        u.SystemLibrary.execute_console_command(None, flag + " 0")
    for t in man["textures"]:
        if not t.get("file"): continue
        png = graded / t["file"]
        if not png.exists(): fails.append("missing graded " + t["file"]); continue
        tex = lib.load_asset(t["path"]); keep = {k: tex.get_editor_property(k) for k in ("srgb", "compression_settings", "lod_group", "mip_gen_settings", "never_stream")}
        task = u.AssetImportTask()
        for k, v in dict(filename=str(png), destination_path=t["path"].rsplit("/", 1)[0], destination_name=t["name"], automated=True, replace_existing=True, replace_existing_settings=False, save=False).items():
            task.set_editor_property(k, v)
        task.factory = u.TextureFactory()
        tools.import_asset_tasks([task])
        tex = lib.load_asset(t["path"])
        for k, v in keep.items():
            if tex.get_editor_property(k) != v: tex.set_editor_property(k, v)
        changed.add(t["path"])
    for m in man["materials"]:
        asset = lib.load_asset(m["path"]); new = grade(m["rgb"], m["kind"]); colour = u.LinearColor(new[0], new[1], new[2], m["a"])
        if m["cls"] == "MaterialInstanceConstant":
            mel.set_material_instance_vector_parameter_value(asset, m["param"], colour); mel.update_material_instance(asset)
        else:
            e = vector_expression(asset, m["param"])
            if not e: fails.append("no expression " + m["path"] + " " + m["param"]); continue
            e.set_editor_property("default_value", colour); mel.recompile_material(asset)
        changed.add(m["path"])
    # Constant colour nodes (neon/emissive materials without parameters). Originals are recorded once in the manifest.
    if "constants" not in man:
        rows = []
        for a in assets("Material"):
            m = a.get_asset(); path = str(a.package_name)
            for cls in ("MaterialExpressionConstant3Vector", "MaterialExpressionConstant4Vector"):
                for i in range(48):
                    e = u.find_object(None, f"{m.get_path_name()}:{cls}_{i}")
                    if e is None: continue
                    c = e.get_editor_property("constant")
                    if max(c.r, c.g, c.b) <= 0: continue
                    rows.append(dict(path=path, node=f"{cls}_{i}", kind="accent" if ACCENT.search(path) else "env", rgb=[c.r, c.g, c.b], a=c.a))
        man["constants"] = rows; manifest_path.write_text(json.dumps(man, ensure_ascii=False, indent=1), encoding="utf-8")
    for c in man["constants"]:
        asset = lib.load_asset(c["path"]); e = u.find_object(None, f"{asset.get_path_name()}:{c['node']}")
        if e is None: fails.append("no node " + c["path"] + " " + c["node"]); continue
        peak = max(c["rgb"]); unit = [v / peak for v in c["rgb"]] if peak > 1 else c["rgb"]  # HDR glow: grade the hue, keep the energy
        new = [v * (peak if peak > 1 else 1) for v in grade(unit, c["kind"])]
        e.set_editor_property("constant", u.LinearColor(new[0], new[1], new[2], c["a"])); mel.recompile_material(asset); changed.add(c["path"])
    world = u.EditorLoadingAndSavingUtils.load_map(MAP); scene = {}
    for actor in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors():
        if isinstance(actor, u.ExponentialHeightFog):
            fog = actor.get_component_by_class(u.ExponentialHeightFogComponent)
            scene.setdefault("fog_before", str(fog.get_editor_property("fog_inscattering_luminance")))
            fog.set_editor_property("fog_inscattering_luminance", u.LinearColor(.030, .060, .042, 1))  # opening: grey-green murk
            fog.set_editor_property("directional_inscattering_luminance", u.LinearColor(.10, .16, .10, 1))
        if isinstance(actor, u.PostProcessVolume) and actor.get_editor_property("unbound"):
            s = actor.get_editor_property("settings"); scene.setdefault("pp", []).append(actor.get_actor_label())
            for flag, prop, value in (("override_color_saturation", "color_saturation", u.Vector4(.86, .86, .86, 1)),
                                      ("override_color_gain", "color_gain", u.Vector4(.95, 1.03, .95, 1)),
                                      ("override_color_saturation_shadows", "color_saturation_shadows", u.Vector4(.8, .8, .8, 1)),
                                      ("override_color_offset_shadows", "color_offset_shadows", u.Vector4(0, .004, .002, 0))):
                s.set_editor_property(flag, True); s.set_editor_property(prop, value)
            actor.set_editor_property("settings", s)
    if not scene.get("pp"): fails.append("no unbound post-process volume in map")
    saved = [p for p in sorted(changed) if lib.save_asset(p, only_if_is_dirty=False)]
    map_saved = u.EditorLoadingAndSavingUtils.save_map(world, MAP)
    (report_dir / "apply.json").write_text(json.dumps(dict(changed=len(changed), saved=len(saved), map_saved=map_saved, scene=scene, failures=fails), ensure_ascii=False, indent=1), encoding="utf-8")
    u.log("TONE_APPLY " + ("PASS" if not fails and map_saved and len(saved) == len(changed) else "FAIL " + "; ".join(fails[:8])) + f" changed={len(changed)} saved={len(saved)}")

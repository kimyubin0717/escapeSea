"""ST-055 대상 머티리얼의 속성 입력 노드 조사(읽기 전용). run_review.py matinspect <label>."""
import json
from pathlib import Path
import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
out = root / "Saved/Automation/Review/Texture20261209"; out.mkdir(parents=True, exist_ok=True)
mel = u.MaterialEditingLibrary
rows = json.loads((out / "materials.json").read_text(encoding="utf-8"))
mons = [str(p.with_suffix("")).replace("\\", "/") for p in (root / "Content/IntegratedCity/Monsters").rglob("M_*.uasset")]
paths = [r["material"].split(".")[0] for r in rows] + ["/Game/" + m.split("/Content/")[1] for m in mons]
P = u.MaterialProperty
res = {}
for p in dict.fromkeys(paths):
    m = u.load_asset(p)
    if not isinstance(m, u.Material): continue
    info = dict(attrs=m.get_editor_property("use_material_attributes"), blend=str(m.get_editor_property("blend_mode")),
                shading=str(m.get_editor_property("shading_model")), nodes=mel.get_num_material_expressions(m))
    for name in ("MP_BASE_COLOR", "MP_ROUGHNESS", "MP_NORMAL", "MP_METALLIC", "MP_EMISSIVE_COLOR", "MP_SPECULAR"):
        n = mel.get_material_property_input_node(m, getattr(P, name))
        info[name] = (n.get_class().get_name() + ":" + mel.get_material_property_input_node_output_name(m, getattr(P, name))) if n else None
    try: info["tex"] = [t.get_name() for t in mel.get_used_textures(m)]
    except Exception as e: info["tex"] = str(e)[:80]
    res[p] = info
(out / "inputs.json").write_text(json.dumps(res, ensure_ascii=False, indent=1), encoding="utf-8")
u.log("MATERIAL_INSPECT %d" % len(res))

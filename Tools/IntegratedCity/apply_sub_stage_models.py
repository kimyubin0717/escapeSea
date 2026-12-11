"""ST-048: 손상/수리 선체 FBX를 같은 에셋에 재임포트하고 분리한 프로펠러를 새로 임포트한다.

import_assets.py의 NautilusMk2 설정(FBX 레거시, cm 변환, 기존 재질 재사용)을 그대로 쓴다.
기존 소켓·재질 슬롯이 유지되는지, PropAxis 소켓이 생겼는지 검사하고 해당 패키지만 저장한다.
"""
import json
from pathlib import Path
import unreal as u

project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
source = project / "Source/SourceArt/IntegratedCity/NautilusMk2"
folder = "/Game/IntegratedCity/NautilusMk2/Meshes"
lib = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
u.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX 0")


def describe(name):
    mesh = lib.load_asset(folder + "/" + name)
    if not mesh: return None
    comp = u.StaticMeshComponent(); comp.set_static_mesh(mesh)
    return dict(bounds=str(mesh.get_bounds().box_extent), sockets=sorted(map(str, comp.get_all_socket_names())),
                slots=[(str(s.material_slot_name), s.material_interface.get_path_name() if s.material_interface else None) for s in mesh.static_materials],
                tris=mesh.get_num_triangles(0))


def reimport(name):
    options = u.FbxImportUI()
    options.automated_import_should_detect_type = False
    options.import_as_skeletal = False
    options.mesh_type_to_import = u.FBXImportType.FBXIT_STATIC_MESH
    options.import_animations = False
    options.import_materials = True
    options.import_textures = False
    options.static_mesh_import_data.combine_meshes = True
    options.static_mesh_import_data.auto_generate_collision = False
    options.static_mesh_import_data.generate_lightmap_u_vs = False
    options.static_mesh_import_data.convert_scene_unit = True
    task = u.AssetImportTask()
    for k, v in dict(filename=str(source / (name + ".fbx")), destination_path=folder, automated=True, replace_existing=True, replace_existing_settings=True, save=False).items():
        task.set_editor_property(k, v)
    task.options = options
    tools.import_asset_tasks([task])
    return [str(p) for p in task.imported_object_paths]


report = {"before": {n: describe(n) for n in ("SM_Sub2", "SM_Sub2_Repaired", "SM_Sub2_Propeller")}, "imported": {}}
for name in ("SM_Sub2", "SM_Sub2_Repaired", "SM_Sub2_Propeller"):
    report["imported"][name] = reimport(name)
after = report["after"] = {n: describe(n) for n in ("SM_Sub2", "SM_Sub2_Repaired", "SM_Sub2_Propeller")}
fail = []
for name in ("SM_Sub2", "SM_Sub2_Repaired"):
    lost = set(report["before"][name]["sockets"]) - set(after[name]["sockets"])
    if lost: fail.append(f"{name} lost sockets {sorted(lost)}")
    if [s[0] for s in report["before"][name]["slots"]] != [s[0] for s in after[name]["slots"]]: fail.append(f"{name} material slots changed")
    if any(not p or not p.startswith(folder) for _, p in after[name]["slots"]): fail.append(f"{name} has a material outside Meshes or empty")
if "PropAxis" not in after["SM_Sub2_Repaired"]["sockets"]: fail.append("PropAxis socket missing")
if not after["SM_Sub2_Propeller"]: fail.append("propeller not imported")
else:
    chrome = lib.load_asset(folder + "/M_Sub_Chrome")
    prop = lib.load_asset(folder + "/SM_Sub2_Propeller"); slots = prop.static_materials
    for s in slots: s.material_interface = chrome
    prop.static_materials = slots
    after["SM_Sub2_Propeller"] = describe("SM_Sub2_Propeller")
report["failures"] = fail
if not fail:
    for name in ("SM_Sub2", "SM_Sub2_Repaired", "SM_Sub2_Propeller"):
        assert lib.save_asset(folder + "/" + name, only_if_is_dirty=False), name
out = project / "Saved/Automation/Review/SubStage20261208"; out.mkdir(parents=True, exist_ok=True)
(out / "apply.json").write_text(json.dumps(report, ensure_ascii=False, indent=1), encoding="utf-8")
u.log("SUB_STAGE_APPLY " + ("PASS" if not fail else "FAIL " + "; ".join(fail)))

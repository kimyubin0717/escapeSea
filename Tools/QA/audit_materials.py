"""ST-055 텍스처 품질 개선 사전 조사(읽기 전용). run_review.py matAudit <label>.

맵에 배치된 스태틱/스켈레탈 메시가 쓰는 머티리얼을 사용 횟수 순으로 세고, 각 머티리얼의
부모·텍스처 사용 여부·표현식 수를 기록한다. 결과: Saved/Automation/Review/Texture20261209/materials.json
"""
import json
from collections import Counter, defaultdict
from pathlib import Path
import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
out = root / "Saved/Automation/Review/Texture20261209"; out.mkdir(parents=True, exist_ok=True)
MAP = "/Game/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2"
u.EditorLoadingAndSavingUtils.load_map(MAP)
uses = Counter(); meshes = defaultdict(set); area = Counter()
for a in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors():
    for c in a.get_components_by_class(u.MeshComponent):
        mesh = getattr(c, "static_mesh", None) or (c.get_skeletal_mesh_asset() if isinstance(c, u.SkeletalMeshComponent) else None)
        n = c.get_num_materials()
        inst = c.get_instance_count() if isinstance(c, u.InstancedStaticMeshComponent) else 1
        _, e = a.get_actor_bounds(False); size = (e.x * e.y + e.y * e.z + e.x * e.z) * 4 / 1e4
        for i in range(n):
            m = c.get_material(i)
            if not m: continue
            p = m.get_path_name(); uses[p] += max(1, inst); area[p] += size * max(1, inst) / max(1, n)
            if mesh: meshes[p].add(mesh.get_name())
rows = []
mel = u.MaterialEditingLibrary
for p, n in uses.most_common():
    m = u.load_asset(p.split(".")[0])
    base = m.get_base_material() if m else None
    tex = []
    try: tex = [t.get_name() for t in mel.get_used_textures(m)]
    except Exception: pass
    rows.append(dict(material=p, uses=n, area_m2=round(area[p], 1), base=base.get_path_name() if base else "", textures=tex,
                     instance=isinstance(m, u.MaterialInstance), meshes=sorted(meshes[p])[:8]))
(out / "materials.json").write_text(json.dumps(rows, ensure_ascii=False, indent=1), encoding="utf-8")
u.log("MATERIAL_AUDIT %d materials" % len(rows))

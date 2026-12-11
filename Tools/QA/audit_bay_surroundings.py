"""ST-052 정비소 재배치 사전 조사(읽기 전용). run_review.py bayaudit <label>.

잠수함 정비소 주변 액터의 경계 상자·메시·태그를 기록하고, 서로 겹치는 쌍과
바닥 높이(Z 최소값) 단차를 요약한다. 결과: Saved/Automation/Review/BayLayout20261209/audit.json
"""
import json
from pathlib import Path
import unreal as u

project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
MAP = "/Game/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2"
u.EditorLoadingAndSavingUtils.load_map(MAP)
actors = u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
hull = next(a for a in actors if a.actor_has_tag("AbyssMk2Hull"))
origin = hull.get_actor_location()
R = 9000
rows = []
for a in actors:
    c, e = a.get_actor_bounds(False)
    if e.x + e.y + e.z < 1 or (c - origin).length() > R + max(e.x, e.y): continue
    mesh = ""
    comp = a.get_component_by_class(u.StaticMeshComponent)
    if comp and comp.static_mesh: mesh = comp.static_mesh.get_name()
    ism = a.get_components_by_class(u.InstancedStaticMeshComponent)
    rows.append(dict(label=a.get_actor_label(), cls=a.get_class().get_name(), mesh=mesh, ism=sum(i.get_instance_count() for i in ism),
                     tags=[str(t) for t in a.tags], folder=str(a.get_folder_path()),
                     loc=[round(v) for v in (a.get_actor_location().x, a.get_actor_location().y, a.get_actor_location().z)],
                     yaw=round(a.get_actor_rotation().yaw), scale=[round(v, 3) for v in (a.get_actor_scale3d().x, a.get_actor_scale3d().y, a.get_actor_scale3d().z)],
                     min=[round(c.x - e.x), round(c.y - e.y), round(c.z - e.z)], max=[round(c.x + e.x), round(c.y + e.y), round(c.z + e.z)]))
rows.sort(key=lambda r: (r["folder"], r["label"]))
big = [r for r in rows if r["cls"] == "StaticMeshActor" and (r["max"][2] - r["min"][2]) > 150 and (r["max"][0] - r["min"][0]) * (r["max"][1] - r["min"][1]) > 200 * 200]
overlaps = []
for i, a in enumerate(big):
    for b in big[i + 1:]:
        d = [min(a["max"][k], b["max"][k]) - max(a["min"][k], b["min"][k]) for k in range(3)]
        if min(d) > 20: overlaps.append(dict(a=a["label"], b=b["label"], depth=d))
floors = sorted({r["min"][2] for r in rows if r["cls"] == "StaticMeshActor"})
out = project / "Saved/Automation/Review/BayLayout20261209"; out.mkdir(parents=True, exist_ok=True)
(out / "audit.json").write_text(json.dumps(dict(origin=[round(origin.x), round(origin.y), round(origin.z)], radius=R, count=len(rows), overlaps=overlaps[:200], floor_levels=floors[:80], actors=rows), ensure_ascii=False, indent=1), encoding="utf-8")
u.log("BAY_AUDIT PASS " + json.dumps(dict(actors=len(rows), big=len(big), overlaps=len(overlaps)), ensure_ascii=False))

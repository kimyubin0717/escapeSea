"""ST-063: 정비소 둘레에서 열린 곳(정문·옆 통로)을 찾는다(읽기 전용). run_review.py bayprobe <label>.

정비소 벽 메시의 경계 상자 둘레를 따라 바깥→안 방향으로 높이별 선 추적을 쏘아
아무것도 맞지 않는 구간(사람·몬스터가 지나갈 수 있는 틈)을 기록한다.
"""
import json
from pathlib import Path
import unreal as u

project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
MAP = "/Game/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2"
u.EditorLoadingAndSavingUtils.load_map(MAP)
world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
actors = u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
tags = lambda a: [str(x) for x in a.tags]
bay = [a for a in actors if "AbyssInterior_RepairBay" in tags(a)]
walls = [a for a in bay if "AbyssInteriorWall" in tags(a) and "EscapeSeaBayDoor" not in tags(a)]
c, e = walls[0].get_actor_bounds(False)
info = [dict(label=a.get_actor_label(), tags=tags(a), scale=[round(v, 3) for v in (a.get_actor_scale3d().x, a.get_actor_scale3d().y, a.get_actor_scale3d().z)],
             box=[round(v) for v in (lambda c, e: (c.x - e.x, c.y - e.y, c.z - e.z, c.x + e.x, c.y + e.y, c.z + e.z))(*a.get_actor_bounds(False))]) for a in bay]

def hit(a, b):
    r = u.SystemLibrary.line_trace_single(world, a, b, u.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [], u.DrawDebugTrace.NONE, True)
    return r is not None and r.to_tuple()[0]

sides = {"south": (u.Vector(1, 0, 0), u.Vector(0, -1, 0)), "north": (u.Vector(1, 0, 0), u.Vector(0, 1, 0)),
         "west": (u.Vector(0, 1, 0), u.Vector(-1, 0, 0)), "east": (u.Vector(0, 1, 0), u.Vector(1, 0, 0))}
gaps = {}
floor = c.z - e.z
for name, (along, out) in sides.items():
    length = e.x if along.x else e.y
    depth = e.y if out.y else e.x
    for z in (90, 250):
        open_runs = []; run = None
        k = -length + 50
        while k <= length - 50:
            base = u.Vector(c.x, c.y, floor + z) + along * k
            a = base + out * (depth + 400); b = base + out * (depth - 400)
            if not hit(a, b):
                if run is None: run = [k, k]
                else: run[1] = k
            elif run is not None:
                open_runs.append(run); run = None
            k += 50
        if run is not None: open_runs.append(run)
        gaps[f"{name}_z{z}"] = [dict(from_=[round(v) for v in ((u.Vector(c.x, c.y, 0) + along * r[0] + out * depth).x, (u.Vector(c.x, c.y, 0) + along * r[0] + out * depth).y)],
                                     to=[round(v) for v in ((u.Vector(c.x, c.y, 0) + along * r[1] + out * depth).x, (u.Vector(c.x, c.y, 0) + along * r[1] + out * depth).y)],
                                     width=round(r[1] - r[0] + 50)) for r in open_runs]
out = project / "Saved/Automation/Review/BayDoors/probe.json"
out.parent.mkdir(parents=True, exist_ok=True)
out.write_text(json.dumps(dict(wall_center=[round(c.x), round(c.y), round(c.z)], wall_extent=[round(e.x), round(e.y), round(e.z)], actors=info, gaps=gaps), ensure_ascii=False, indent=1), encoding="utf-8")
u.log("BAY_PROBE " + json.dumps(gaps, ensure_ascii=False))

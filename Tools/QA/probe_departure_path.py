"""ST-051a: 출항 경로가 정비소 구조물을 통과하는지 측정한다(읽기 전용). run_review.py departprobe <label>.

AbyssEscape.cpp phase 1의 Offset/Heading 공식을 그대로 따라 잠수함 경계 상자를 0.1초 간격으로 쓸어
막는(collision) 액터와, 충돌이 없더라도 상자와 겹치는 정비소 메시(경계 상자 기준)를 기록한다.
"""
import json, math
from pathlib import Path
import unreal as u

project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
MAP = "/Game/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2"
u.EditorLoadingAndSavingUtils.load_map(MAP)
actors = u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
tagged = lambda t: [a for a in actors if t in [str(x) for x in a.tags]]
hull = tagged("AbyssMk2Hull")[0]
vessel = set(tagged("AbyssMk2Hull") + tagged("AbyssMk2Cabin") + tagged("AbyssMk2Attachment"))
origin = hull.get_actor_location(); yaw0 = hull.get_actor_rotation().yaw
o, ext = hull.get_actor_bounds(False)  # world AABB at berth (yaw0)
# Local half-size of the hull (undo the berth yaw so the sweep box can rotate with the turn).
lb = hull.get_component_by_class(u.StaticMeshComponent).static_mesh.get_bounding_box()
sc = hull.get_actor_scale3d()
half = u.Vector((lb.max.x - lb.min.x) / 2 * sc.x, (lb.max.y - lb.min.y) / 2 * sc.y, (lb.max.z - lb.min.z) / 2 * sc.z)
centre_off = o - origin

ease = lambda v: (lambda c: c * c * (3 - 2 * c))(min(max(v, 0.0), 1.0))
def pose(t):
    # ST-051b: hull is pre-turned to face the exit, runs out low, then a slow diagonal climb from 2.5 s over 5.5 s.
    climb = ease((t - 2.5) / 5.5)
    off = u.Vector(0, -2800 * ease((t - .2) / 2.3) - 1400 * climb, 80 * ease(t / .8) + 1920 * climb)
    turn = 180.0
    return off, turn

def rotz(v, deg):
    r = math.radians(deg); return u.Vector(v.x * math.cos(r) - v.y * math.sin(r), v.x * math.sin(r) + v.y * math.cos(r), v.z)

bay = [a for a in actors if a not in vessel and isinstance(a, u.StaticMeshActor)]
boxes = []
for a in bay:
    c, e = a.get_actor_bounds(True)
    if (c - origin).length() < 6000 and max(e.x, e.y, e.z) < 4000: boxes.append((a, c, e))
rows = []; hits = {}
for i in range(0, 87):
    t = i / 10; off, turn = pose(t)
    centre = origin + off + rotz(centre_off, turn)
    # Conservative world AABB of the rotated hull box.
    r = math.radians(yaw0 + turn); hx = abs(half.x * math.cos(r)) + abs(half.y * math.sin(r)); hy = abs(half.x * math.sin(r)) + abs(half.y * math.cos(r))
    inside = []
    for a, c, e in boxes:
        if abs(c.x - centre.x) < e.x + hx * .9 and abs(c.y - centre.y) < e.y + hy * .9 and abs(c.z - centre.z) < e.z + half.z * .9:
            inside.append(a.get_actor_label())
    for n in inside: hits.setdefault(n, []).append(round(t, 1))
    rows.append(dict(t=round(t, 1), centre=[round(centre.x), round(centre.y), round(centre.z)], turn=round(turn), overlaps=inside[:12]))
doors = [dict(label=a.get_actor_label(), tags=[str(x) for x in a.tags], loc=[round(v) for v in (a.get_actor_location().x, a.get_actor_location().y, a.get_actor_location().z)], bounds=[round(v) for v in (lambda c, e: (c.x - e.x, c.y - e.y, c.z - e.z, c.x + e.x, c.y + e.y, c.z + e.z))(*a.get_actor_bounds(True))]) for a in tagged("EscapeSeaBayDoor") + tagged("EscapeSeaBayGate")]
near = sorted([dict(label=a.get_actor_label(), mesh=str(a.static_mesh_component.static_mesh.get_name()) if a.static_mesh_component.static_mesh else "", box=[round(v) for v in (c.x - e.x, c.y - e.y, c.z - e.z, c.x + e.x, c.y + e.y, c.z + e.z)]) for a, c, e in boxes if (c - origin).length() < 3500], key=lambda d: d["label"])
# Exact check against the bay: rotated hull corners vs roof underside and the door opening (raised door bottom).
lbc = (lb.min + lb.max) * 0.5
def corners(t):
    off, turn = pose(t); res = []
    for sx in (-1, 1):
        for sy in (-1, 1):
            for sz in (-1, 1):
                local = u.Vector((lbc.x + sx * (lb.max.x - lb.min.x) / 2) * sc.x, (lbc.y + sy * (lb.max.y - lb.min.y) / 2) * sc.y, (lbc.z + sz * (lb.max.z - lb.min.z) / 2) * sc.z)
                res.append(origin + off + rotz(local, yaw0 + turn))
    return res
lab = {a.get_actor_label(): (c, e) for a, c, e in boxes}
roof_c, roof_e = lab["ES_Bay_Roof"]; wall_c, wall_e = lab["ES_Bay_Walls"]; door_c, door_e = lab["ES_Bay_BayDoor"]
roof_bottom = roof_c.z - roof_e.z; front = wall_c.y - wall_e.y; door_x = (door_c.x - door_e.x, door_c.x + door_e.x); door_bottom = door_c.z + door_e.z - .02 * 2 * door_e.z  # ST-056: 셔터는 윗변 고정으로 2%까지 말려 올라간다
violations = []
for i in range(0, 861):
    t = i / 100; cs = corners(t)
    inside = [c for c in cs if c.y > front - 30]
    roof_top = roof_c.z + roof_e.z
    if inside and max(c.z for c in cs) > roof_bottom - 10 and min(c.z for c in cs) < roof_top + 10: violations.append(dict(t=t, why="roof", top=round(max(c.z for c in cs)), rear=round(max(c.y for c in cs))))
    crossing = any(c.y > front for c in cs) and any(c.y < front for c in cs)
    if crossing:
        xs = [c.x for c in cs]; zt = max(c.z for c in cs)
        if min(xs) < door_x[0] + 20 or max(xs) > door_x[1] - 20 or zt > door_bottom - 10: violations.append(dict(t=t, why="door", x=[round(min(xs)), round(max(xs))], top=round(zt)))
# Exterior camera sight line (ST-051b): which candidate offsets keep the hull in clear view from the cut to the grab.
def seg_hits(a, b, c, e):
    t0, t1 = 0.0, 1.0
    for ax in "xyz":
        p, d, lo, hi = getattr(a, ax), getattr(b, ax) - getattr(a, ax), getattr(c, ax) - getattr(e, ax), getattr(c, ax) + getattr(e, ax)
        if abs(d) < 1e-6:
            if p < lo or p > hi: return False
            continue
        u0, u1 = (lo - p) / d, (hi - p) / d
        if u0 > u1: u0, u1 = u1, u0
        t0, t1 = max(t0, u0), min(t1, u1)
        if t0 > t1: return False
    return True
occluders = []
for a in actors:
    if a in vessel: continue
    c, e = a.get_actor_bounds(True)
    if (c - origin).length() < 12000 and 1 < e.z < 3000 and max(e.x, e.y) < 6000: occluders.append((a.get_actor_label() + ":" + a.get_class().get_name(), c, e))
cands = {"A": ((2600, -900, 700), (2200, -600, 850)), "B": ((2600, -900, 1500), (2200, -600, 1100)), "C": ((1800, -700, 900), (1700, -500, 900)),
         "E": ((2600, -1800, 600), (2200, -1200, 800)), "F": ((1500, -2200, 500), (1400, -1600, 700)), "G": ((1700, -1500, 1300), (1600, -1100, 900))}
camera = {}
for k, (s0, s1) in cands.items():
    bad = {}
    for i in range(25, 87):
        t = i / 10; off, _ = pose(t); centre = origin + off + u.Vector(0, 0, 350); push = ease((t - 2.5) / 6.1)
        cam = centre + u.Vector(*[s0[j] + (s1[j] - s0[j]) * push for j in range(3)])
        for lab_, c, e in occluders:
            inside = all(abs(getattr(centre, ax) - getattr(c, ax)) <= getattr(e, ax) for ax in "xyz")
            if not inside and seg_hits(cam, centre, c, e): bad.setdefault(lab_, []).append(t)
    camera[k] = {n: [v[0], v[-1], len(v)] for n, v in sorted(bad.items(), key=lambda kv: -len(kv[1]))[:6]}
u.log("DEPART_CAMERA " + json.dumps(camera, ensure_ascii=False))
out = project / "Saved/Automation/Review/Depart20261209"; out.mkdir(parents=True, exist_ok=True)
info = dict(origin=[round(origin.x), round(origin.y), round(origin.z)], yaw0=round(yaw0), hull_half=[round(half.x), round(half.y), round(half.z)], centre_offset=[round(centre_off.x), round(centre_off.y), round(centre_off.z)],
            doors=doors, violations=violations[:40], end_corners=[[round(c.x), round(c.y), round(c.z)] for c in corners(6.5)], start_corners=[[round(c.x), round(c.y), round(c.z)] for c in corners(0)], mesh_box=[round(v) for v in (lb.min.x, lb.min.y, lb.min.z, lb.max.x, lb.max.y, lb.max.z)], scale=[sc.x, sc.y, sc.z], violation_count=len(violations), roof_bottom=round(roof_bottom), front=round(front), door_x=[round(v) for v in door_x], door_bottom=round(door_bottom), hits={k: [v[0], v[-1], len(v)] for k, v in hits.items()}, path=rows, nearby=near)
(out / "probe.json").write_text(json.dumps(info, ensure_ascii=False, indent=1), encoding="utf-8")
u.log("DEPART_PROBE " + ("PASS " if not violations else "FAIL ") + json.dumps(dict(violations=len(violations), first=violations[:3], roof_bottom=info["roof_bottom"], door_bottom=info["door_bottom"], door_x=info["door_x"]), ensure_ascii=False))

"""ST-052 정비소 확장·재배치 적용. run_review.py bayexpand <label>.

사용자 지시(2026-12-09): 잠수함 정비소 건물을 키워 주변을 깔끔하게 재배치하고 건물 간 단차를 맞춘다.
- 정비소 외피(벽·지붕·바닥·셔터·게이트·출입 포털)를 서쪽으로 넓힌다(동쪽 벽은 대로 경계 그대로).
- 벽 밖으로 튀어나오던 갠트리를 새 실내 폭 안으로 줄인다.
- 바닥판을 남쪽 출입 포털 아래까지 늘려 포털이 떠 있지 않게 한다.
- 새 벽과 겹치는 컨테이너·기둥을 밖으로 옮기고, 완전히 겹친 중복 컨테이너를 지운다.
잠수함·수리 지점·저장 비콘·드론 작업대·바닥 표식은 그대로 둔다.
적용 전 변환과 맵 파일 사본을 BayLayout20261209/에 남기고, receipt가 있으면 다시 적용하지 않는다.
"""
import json, shutil
from pathlib import Path
import unreal as u

project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
out = project / "Saved/Automation/Review/BayLayout20261209"
out.mkdir(parents=True, exist_ok=True)
receipt = out / "bay-expand-applied.json"
MAP = "/Game/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2"
assert not receipt.exists(), "이미 적용됨: " + str(receipt)

OLD_CX = -3320.0              # 기존 외피 중심 X
OLD_EAST = -1825.0            # 동쪽 바닥 가장자리(유지)
NEW_WEST = -5300.0            # 새 서쪽 바닥 가장자리(기존 -4815)
S = (OLD_EAST - NEW_WEST) / (OLD_EAST - (-4815.0))   # ≈1.198
NEW_CX = OLD_EAST - (OLD_EAST - OLD_CX) * S
SHELL = ["ES_Bay_Walls", "ES_Bay_Roof", "ES_Bay_Deck", "ES_Bay_BayDoor", "ES_Bay_Gate_Left", "ES_Bay_Gate_Right",
         "ES_ServiceHub_EntryPortal"]
GANTRY_S = 0.80               # 갠트리 폭 4140 → 외피 안쪽
DECK_SOUTH = 17790.0          # 포털(남쪽 17845) 아래까지 바닥 연장
MOVES = {"Harbor_Container_8": (-450, 0), "Harbor_Container_10": (-450, 0), "Pod_Harbor_Pier": (200, 0)}
DUPLICATES = {"Harbor_Container_1": "Harbor_Container_0", "Harbor_Container_3": "Harbor_Container_2",
              "Harbor_Container_5": "Harbor_Container_4"}

map_file = project / "Content/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2.umap"
backup = out / ("backup_" + map_file.name)
if not backup.exists(): shutil.copy2(map_file, backup)

u.EditorLoadingAndSavingUtils.load_map(MAP)
sub = u.get_editor_subsystem(u.EditorActorSubsystem)
actors = {a.get_actor_label(): a for a in sub.get_all_level_actors()}
vec = lambda v: [round(v.x, 2), round(v.y, 2), round(v.z, 2)]
log = []

def record(a, what):
    c, e = a.get_actor_bounds(False)
    log.append(dict(label=a.get_actor_label(), what=what, loc=vec(a.get_actor_location()), scale=vec(a.get_actor_scale3d()),
                    min=vec(c - e), max=vec(c + e)))

for name in SHELL + ["ES_Bay_Gantry"] + list(MOVES) + list(DUPLICATES):
    assert name in actors, name
    record(actors[name], "before")

for name in SHELL:
    a = actors[name]; loc = a.get_actor_location(); sc = a.get_actor_scale3d()
    assert abs(a.get_actor_rotation().yaw) < .5 or abs(abs(a.get_actor_rotation().yaw) - 180) < .5, name
    a.set_actor_location(u.Vector(NEW_CX + (loc.x - OLD_CX) * S, loc.y, loc.z), False, False)
    a.set_actor_scale3d(u.Vector(sc.x * S, sc.y, sc.z))

# 바닥판: 남쪽 끝을 포털 아래까지(북쪽 끝 유지).
deck = actors["ES_Bay_Deck"]; c, e = deck.get_actor_bounds(False)
north, south = c.y + e.y, c.y - e.y
sy = (north - DECK_SOUTH) / (north - south)
loc = deck.get_actor_location(); sc = deck.get_actor_scale3d()
deck.set_actor_location(u.Vector(loc.x, north - (north - loc.y) * sy, loc.z), False, False)
deck.set_actor_scale3d(u.Vector(sc.x, sc.y * sy, sc.z))

g = actors["ES_Bay_Gantry"]; loc = g.get_actor_location(); sc = g.get_actor_scale3d()
gc, ge = g.get_actor_bounds(False)
g.set_actor_location(u.Vector(NEW_CX + (loc.x - gc.x) * GANTRY_S, loc.y, loc.z), False, False)
g.set_actor_scale3d(u.Vector(sc.x * GANTRY_S, sc.y, sc.z))

for name, (dx, dy) in MOVES.items():
    a = actors[name]; loc = a.get_actor_location()
    a.set_actor_location(u.Vector(loc.x + dx, loc.y + dy, loc.z), False, False)

for dup, keep in DUPLICATES.items():
    a, b = actors[dup], actors[keep]
    ca, ea = a.get_actor_bounds(False); cb, eb = b.get_actor_bounds(False)
    assert (ca - cb).length() < 1 and (ea - eb).length() < 1, (dup, keep)
    sub.destroy_actor(a)

for name in SHELL + ["ES_Bay_Gantry"] + list(MOVES):
    record(actors[name], "after")

# 검사: 갠트리는 벽 안, 옮긴 컨테이너·기둥은 벽 밖.
wc, we = actors["ES_Bay_Walls"].get_actor_bounds(False)
gc, ge = g.get_actor_bounds(False)
assert gc.x - ge.x > wc.x - we.x + 40 and gc.x + ge.x < wc.x + we.x - 40, "갠트리가 벽 밖"
for name in MOVES:
    c, e = actors[name].get_actor_bounds(False)
    sep = c.x + e.x < wc.x - we.x or c.x - e.x > wc.x + we.x or c.y + e.y < wc.y - we.y or c.y - e.y > wc.y + we.y
    assert sep, name + " 여전히 벽과 겹침"
pc, pe = actors["ES_ServiceHub_EntryPortal"].get_actor_bounds(False)
dc, de = deck.get_actor_bounds(False)
assert dc.y - de.y <= pc.y - pe.y, "포털이 바닥판 밖"

assert u.EditorLoadingAndSavingUtils.save_current_level(), "맵 저장 실패"
receipt.write_text(json.dumps(dict(scale_x=S, new_center_x=NEW_CX, gantry_scale=GANTRY_S, deck_south=DECK_SOUTH,
                                   removed=list(DUPLICATES), backup=str(backup), changes=log), ensure_ascii=False, indent=2), encoding="utf-8")
u.log("BAY_EXPAND PASS scale_x=%.3f center_x=%.1f walls=(%.0f..%.0f)" % (S, NEW_CX, wc.x - we.x, wc.x + we.x))

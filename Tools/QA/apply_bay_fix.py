"""ST-056 정비소 단차 수정. run_review.py bayfix <label>.

사용자 지시(2026-12-09): 정비소 건물 단차가 안 맞는다(탈출 영상). FFmpeg 확인 결과
- 셔터(ES_Bay_BayDoor) 514~1294가 지붕 밑면(933)보다 3.6 m 위로 튀어나와 지붕 위 간판처럼 보였다
  → 아랫변 514는 그대로, 윗변을 지붕 밑면에 맞춘다(탈출 때는 AbyssEscape가 윗변 고정으로 말아 올린다).
- 바닥판이 동·서 벽 밖으로 23 cm 턱을 만든다 → 동·서 끝을 벽 바깥면에 맞춘다(남쪽 포털 받침은 유지).
맵 사본·변경 기록은 BayLayout20261209/에 남기고 receipt가 있으면 다시 적용하지 않는다.
"""
import json, shutil
from pathlib import Path
import unreal as u

project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
out = project / "Saved/Automation/Review/BayLayout20261209"; out.mkdir(parents=True, exist_ok=True)
receipt = out / "bay-fix-applied.json"
assert not receipt.exists(), "이미 적용됨: " + str(receipt)
MAP = "/Game/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2"
map_file = project / "Content/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2.umap"
backup = out / ("backup_fix_" + map_file.name)
if not backup.exists(): shutil.copy2(map_file, backup)

world = u.EditorLoadingAndSavingUtils.load_map(MAP)
actors = {a.get_actor_label(): a for a in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()}
box = lambda a: (lambda c, e: (c - e, c + e))(*a.get_actor_bounds(False))
vec = lambda v: [round(v.x, 1), round(v.y, 1), round(v.z, 1)]
log = []

roof_lo, _ = box(actors["ES_Bay_Roof"]); roof_bottom = roof_lo.z
wall_lo, wall_hi = box(actors["ES_Bay_Walls"])

# 1) 셔터: 아랫변 유지, 윗변 = 지붕 밑면 - 2 cm.
door = actors["ES_Bay_BayDoor"]; door.modify(); lo, hi = box(door); log.append(dict(door_before=[vec(lo), vec(hi)]))
k = (roof_bottom - 2 - lo.z) / (hi.z - lo.z)
sc = door.get_actor_scale3d(); door.set_actor_scale3d(u.Vector(sc.x, sc.y, sc.z * k))
nlo, nhi = box(door); loc = door.get_actor_location()
door.set_actor_location(u.Vector(loc.x, loc.y, loc.z + (lo.z - nlo.z)), False, False)
nlo, nhi = box(door); log.append(dict(door_after=[vec(nlo), vec(nhi)], scale_z=k))
assert abs(nlo.z - lo.z) < 1 and abs(nhi.z - (roof_bottom - 2)) < 1, (vec(nlo), vec(nhi), roof_bottom)

# 2) 바닥판 동·서 끝을 벽 바깥면에 맞춘다.
deck = actors["ES_Bay_Deck"]; deck.modify(); lo, hi = box(deck); log.append(dict(deck_before=[vec(lo), vec(hi)]))
kx = (wall_hi.x - wall_lo.x) / (hi.x - lo.x)
sc = deck.get_actor_scale3d(); deck.set_actor_scale3d(u.Vector(sc.x * kx, sc.y, sc.z))
nlo, nhi = box(deck); loc = deck.get_actor_location()
deck.set_actor_location(u.Vector(loc.x + (wall_lo.x - nlo.x), loc.y, loc.z), False, False)
nlo, nhi = box(deck); log.append(dict(deck_after=[vec(nlo), vec(nhi)], scale_x=kx))
assert abs(nlo.x - wall_lo.x) < 1 and abs(nhi.x - wall_hi.x) < 1, (vec(nlo), vec(nhi), vec(wall_lo), vec(wall_hi))
pl, ph = box(actors["ES_ServiceHub_EntryPortal"])
assert nlo.x <= pl.x and ph.x <= nhi.x and nlo.y <= pl.y, "포털이 바닥판 밖"

before = map_file.stat().st_mtime
assert u.EditorLoadingAndSavingUtils.save_map(world, MAP), "맵 저장 실패"
assert map_file.stat().st_mtime > before, "맵 파일이 실제로 저장되지 않음"
receipt.write_text(json.dumps(dict(roof_bottom=roof_bottom, backup=str(backup), changes=log), ensure_ascii=False, indent=2), encoding="utf-8")
u.log("BAY_FIX PASS " + json.dumps(log, ensure_ascii=False))

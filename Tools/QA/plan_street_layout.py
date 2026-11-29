"""Plan lamp clearance using complete world bounds and the authored asphalt faces."""
import json
import math
from pathlib import Path

root = Path(__file__).resolve().parents[2]
folder = root / 'Saved/Automation/Review/StreetLayout'
rows = json.loads((folder / 'scene-before.json').read_text(encoding='utf-8'))
roads = [(x0*100, x1*100, -y1*100, -y0*100) for x0, x1, y0, y1, z in
         json.loads((Path.home() / 'SeaPresentation20261127/road_faces.json').read_text())
         if z >= .04 and max(x1-x0, y1-y0) >= 25 and min(x1-x0, y1-y0) >= 5]
by_label = {r['label']: r for r in rows}
lamps = [r for r in rows if 'EscapeSeaRoadLamp' in r['tags']]
buildings = [r for r in rows if r['meshes'] and any(k in r['meshes'][0]['asset'] for k in
             ('SM_Block_', 'Shell.', 'RepairBay_Walls.')) and r['extent'][2] > 100]

def rectangle(row, dx=0, dy=0, margin=0):
    x, y = row['center'][:2]
    a, b = row['extent'][:2]
    return x-a+dx-margin, x+a+dx+margin, y-b+dy-margin, y+b+dy+margin

def overlaps(a, b):
    return a[1] > b[0] and a[0] < b[1] and a[3] > b[2] and a[2] < b[3]

plans, failures = [], []
for lamp in lamps:
    light = by_label[lamp['label'] + '_Light']
    fx, fy = light['forward'][:2]
    length = math.hypot(fx, fy)
    assert length > .01
    fx, fy = fx/length, fy/length
    candidates = []
    for along in (0, 200, -200, 400, -400, 600, -600, 900, -900, 1200, -1200):
        for outward in range(0, 626, 25):
            dx, dy = -fx*outward-fy*along, -fy*outward+fx*along
            box = rectangle(lamp, dx, dy, 25)
            if max(map(abs, box)) > 23500 or any(overlaps(box, road) for road in roads):
                continue
            if any(overlaps(box, rectangle(b, margin=10)) for b in buildings):
                continue
            if any(math.hypot(lamp['location'][0]+dx-p['location'][0], lamp['location'][1]+dy-p['location'][1]) < 700 for p in plans):
                continue
            candidates.append((dx*dx+dy*dy, dx, dy))
    if not candidates:
        failures.append(lamp['label'])
        continue
    _, dx, dy = min(candidates)
    plans.append(dict(label=lamp['label'], light=light['label'], delta=[dx, dy, 0],
                      location=[lamp['location'][0]+dx, lamp['location'][1]+dy, lamp['location'][2]]))
assert len(lamps) > 20 and roads
report = dict(lamps=len(lamps), intrusions_before=sum(any(overlaps(rectangle(l), r) for r in roads) for l in lamps),
              road_spans=roads, plans=plans, failures=failures)
(folder / 'lamp-plan.json').write_text(json.dumps(report, indent=2), encoding='utf-8')
print(json.dumps({'lamps': len(lamps), 'planned': len(plans), 'failures': failures,
                  'intrusions_before': report['intrusions_before'],
                  'max_shift_cm': round(max(math.hypot(*p['delta'][:2]) for p in plans), 1)}))

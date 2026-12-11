import json, re, colorsys, sys
from collections import Counter
j = json.load(open(sys.argv[1], encoding='utf-8'))
rx = re.compile(r'r: ([\d.\-e]+), g: ([\d.\-e]+), b: ([\d.\-e]+)')
flat, hues, loud = 0, Counter(), []
for m in j['materials']:
    tex = m.get('textures') or {}
    if isinstance(tex, dict): tex = [v for v in tex.values() if v]
    for name, v in (m.get('vectors') or {}).items():
        g = rx.search(v)
        if not g: continue
        r, gg, b = map(float, g.groups())
        mx = max(r, gg, b)
        h, l, s = colorsys.rgb_to_hls(*(min(c, 1.0) for c in (r, gg, b)))
        if not tex: flat += 1
        hues[int(h * 12) if s > .25 else 'grey'] += 1
        if (s > .6 and l > .25) or mx > 1.5:
            loud.append((m['path'].split('/')[-1], name, round(r, 2), round(gg, 2), round(b, 2)))
print('flat-colour params', flat)
print('hue bins (x30deg)', dict(hues))
print('loud', len(loud))
for row in loud[:60]: print(row)

"""ST-064 1인칭 팔 동작 레퍼런스 시트(목표 구도). build_diver_fp_actions.py 포즈를 잡을 때 비교용.
실행: C:/Users/pkt10/venvs/cuda/Scripts/python.exe Tools/Presentation/make_fp_reference.py
결과: Saved/Automation/Review/FirstPersonActions/reference.png
원칙: 팔꿈치는 화면 밖, 팔뚝은 아래 모서리에서 들어옴, 손은 화면 아래 1/3, 화면 중앙(조준점)은 가리지 않음,
오른손은 손전등을 쥐고 렌즈는 시선 방향, 손바닥은 하는 일에 맞게(쥐기=안쪽, 누르기=앞, 들기=아래).
"""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
import math

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / 'Saved/Automation/Review/FirstPersonActions/reference.png'
W, H = 480, 270
FONT = ImageFont.truetype('C:/Windows/Fonts/malgun.ttf', 15)
SMALL = ImageFont.truetype('C:/Windows/Fonts/malgun.ttf', 12)

# 화면 좌표는 NDC(-1~1, 위가 +). 팔: (손목, 팔뚝이 들어오는 화면 가장자리 점, 손 방향(도, 화면에서 0=오른쪽, 90=위), 손 모양, 손전등)
P = {
    'FP_Idle': ('가만히: 손전등 앞으로, 왼손은 거의 화면 밖',
                [((0.42, -0.62), (0.95, -1.15), 115, 'grip', True), ((-0.62, -0.92), (-0.95, -1.2), 70, 'relax', False)]),
    'FP_Swim': ('헤엄: 손전등 흔들림 작게, 왼손이 바깥으로 물 젓기',
                [((0.40, -0.60), (0.95, -1.15), 112, 'grip', True), ((-0.45, -0.55), (-0.85, -1.2), 150, 'flat', False)]),
    'FP_LightToggle': ('손전등 딸깍: 가운데로 들어 엄지로 누름',
                       [((0.22, -0.40), (0.85, -1.2), 118, 'grip', True)]),
    'FP_OpenChest': ('상자: 두 손으로 뚜껑 앞 모서리 잡고 위로 젖힘',
                     [((0.30, -0.55), (0.80, -1.2), 95, 'hook', False), ((-0.30, -0.55), (-0.80, -1.2), 85, 'hook', False)]),
    'FP_OpenSafe': ('금고: 오른손 손전등으로 비추고, 왼손이 다이얼 돌린 뒤 당김',
                    [((0.30, -0.45), (0.90, -1.2), 125, 'grip', True), ((-0.10, -0.30), (-0.80, -1.2), 70, 'pinch', False)]),
    'FP_Pickup': ('줍기: 오른손은 바닥을 비추고, 왼손을 앞 아래로 뻗어 집음',
                  [((0.36, -0.70), (0.95, -1.2), 130, 'grip', True), ((-0.18, -0.85), (-0.75, -1.2), 80, 'hook', False)]),
    'FP_Repair': ('수리: 왼손이 부품을 붙잡고, 오른손 손전등이 비추며 떨림',
                  [((0.28, -0.45), (0.85, -1.2), 125, 'grip', True), ((-0.28, -0.45), (-0.85, -1.2), 30, 'flat', False)]),
}


def px(n):
    return ((n[0] + 1) * W / 2, (1 - n[1]) * H / 2)


def thick(d, a, b, wa, wb, fill):
    ang = math.atan2(b[1] - a[1], b[0] - a[0]) + math.pi / 2
    ca, sa = math.cos(ang), math.sin(ang)
    d.polygon([(a[0] + ca * wa, a[1] + sa * wa), (b[0] + ca * wb, b[1] + sa * wb),
               (b[0] - ca * wb, b[1] - sa * wb), (a[0] - ca * wa, a[1] - sa * wa)], fill=fill)


def arm(d, wrist, edge, deg, shape, lamp):
    w, e = px(wrist), px(edge)
    thick(d, e, w, 46, 24, (40, 44, 50))                    # 팔뚝(잠수복 검정)
    d.ellipse((w[0] - 22, w[1] - 14, w[0] + 22, w[1] + 14), fill=(235, 235, 235))   # 흰 손목 띠
    a = math.radians(deg); f = (math.cos(a), -math.sin(a))
    L = {'grip': 34, 'relax': 40, 'flat': 46, 'hook': 40, 'pinch': 36}[shape]
    tip = (w[0] + f[0] * L, w[1] + f[1] * L)
    thick(d, w, tip, 22, 17 if shape != 'flat' else 22, (70, 78, 86))   # 장갑 손
    if shape in ('grip', 'pinch', 'hook'):
        d.ellipse((tip[0] - 14, tip[1] - 12, tip[0] + 14, tip[1] + 12), fill=(70, 78, 86))   # 쥔 손가락
    if lamp:
        lb = (w[0] + f[0] * 18, w[1] + f[1] * 18)
        lt = (lb[0] + f[0] * 10 - 70 * (wrist[0]) * 0.6, lb[1] - 46)   # 렌즈는 화면 중앙 쪽(시선 방향)
        thick(d, lb, lt, 11, 15, (150, 155, 160)); d.ellipse((lt[0] - 15, lt[1] - 15, lt[0] + 15, lt[1] + 15), fill=(190, 235, 255))


sheet = Image.new('RGB', (W * 4 + 50, (H + 30) * 2 + 60), (22, 24, 28))
d0 = ImageDraw.Draw(sheet)
d0.text((10, 8), '1인칭 팔 목표 구도 (가로 FOV 85°, 16:9) · 점선 = 화면 아래 1/3 · 십자 = 조준점(가리지 않음)', font=FONT, fill=(230, 230, 230))
for i, (name, (desc, arms)) in enumerate(P.items()):
    img = Image.new('RGB', (W, H), (12, 26, 34)); d = ImageDraw.Draw(img)
    for x in range(0, W, 12): d.line((x, H * 2 / 3, x + 6, H * 2 / 3), fill=(80, 100, 110))
    d.line((W / 2 - 8, H / 2, W / 2 + 8, H / 2), fill=(200, 200, 200)); d.line((W / 2, H / 2 - 8, W / 2, H / 2 + 8), fill=(200, 200, 200))
    for a in arms: arm(d, *a)
    x0, y0 = 10 + (i % 4) * (W + 10), 40 + (i // 4) * (H + 30)
    sheet.paste(img, (x0, y0)); d0.text((x0, y0 + H + 4), f'{name}  {desc}', font=SMALL, fill=(220, 220, 220))
OUT.parent.mkdir(parents=True, exist_ok=True); sheet.save(OUT); print('FP_REFERENCE', OUT)

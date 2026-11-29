# [AI: ChatGPT] 시작 - 시연 영상 콘티·자막·배경음 합성
"""시연 영상 합성: Saved/Automation/Review/Demo의 프레임과 marks.json → 1분 30초 MP4 (콘티 구간별 길이·자막).
이동 구간은 구간 목표 길이에 맞춰 배속, 타이밍 이벤트는 1배속으로 남긴다. 실행: python Tools/Presentation/compose_demo_reel.py
"""
import json, sys
from pathlib import Path
import cv2, numpy as np
cv2.setNumThreads(1)
from PIL import Image, ImageDraw, ImageFont

root = Path(__file__).resolve().parents[2]
demo = root / 'Saved/Automation/Review/Demo'
frames = sorted((demo / 'frames').glob('*.png'))
marks = {}
for m in json.loads((demo / 'marks.json').read_text(encoding='utf-8')):
    marks.setdefault(m['name'], []).append(m['frame'])
first = lambda n: marks[n][0]
last_frame = len(frames)
FPS, W, H = 30, 1280, 720
font = ImageFont.truetype('C:/Windows/Fonts/malgunbd.ttf', 34)
small = ImageFont.truetype('C:/Windows/Fonts/malgun.ttf', 22)

def caption(img, text):
    im = Image.fromarray(cv2.cvtColor(img, cv2.COLOR_BGR2RGB)).convert('RGBA')
    layer = Image.new('RGBA', im.size, (0, 0, 0, 0)); d = ImageDraw.Draw(layer)
    box = d.textbbox((0, 0), text, font=font); tw, th = box[2] - box[0], box[3] - box[1]
    x, y = (W - tw) // 2, H - 118
    d.rounded_rectangle((x - 26, y - 16, x + tw + 26, y + th + 22), 10, fill=(2, 14, 22, 190))
    d.text((x, y), text, font=font, fill=(214, 248, 255, 255))
    return cv2.cvtColor(np.array(Image.alpha_composite(im, layer).convert('RGB')), cv2.COLOR_RGB2BGR)

def load(i):
    img = cv2.imdecode(np.fromfile(str(frames[min(max(i, 0), last_frame - 1)]), np.uint8), cv2.IMREAD_COLOR)  # 한글 경로 대응
    return cv2.resize(img, (W, H)) if img.shape[1] != W else img

# (시작 프레임, 끝 프레임, 목표 초, 자막) — 콘티 순서
qte = marks.get('qte', [])
# 조우 18초: 피격 순간 전후 3.5초는 1배속(피격 화면 변화가 보이게), 접근·도주는 남은 시간에 압축
_cap = '보이면 도망쳐라 — 숨을 곳을 찾아서'
_m, _h = first('monster'), (marks.get('hit') or [None])[0]
encounter = ([(_m, _h - 45, 6, _cap), (_h - 45, _h + 60, 105 / FPS, _cap), (_h + 60, first('salvage'), 18 - 6 - 105 / FPS, _cap)]
             if _h and _m < _h - 45 and _h + 60 < first('salvage') else [(_m, first('salvage'), 18, _cap)])
salvage_start, return_start = first('salvage'), first('return') if 'return' in marks else last_frame
plan = [
    (0, first('topview'), 5, 'Escape Sea — 심해 도시 탈출'),
    (first('topview'), first('gear'), 10, '탑뷰 ↔ 쿼터뷰 전환, 마우스로 자유롭게 각도 조절'),
    (first('gear'), first('welder'), 7, '장비를 모아 탐사 준비'),
    (first('city'), first('monster'), 20, '침수된 사이버펑크 도시를 탐험하세요'),
] + encounter + [
]
# 부품 회수 15초: 각 타이밍 이벤트 전후 3.5초는 1배속, 나머지 이동은 남은 시간에 압축
cursor, pieces = salvage_start, []
for q in qte[:2]:
    a = max(cursor, q - 80)
    pieces.append((cursor, a, None)); pieces.append((a, min(q + 25, return_start), 'real')); cursor = min(q + 25, return_start)
pieces.append((cursor, return_start, None))
real = sum((b - a) / FPS for a, b, k in pieces if k == 'real')
moving = [p for p in pieces if p[2] is None and p[1] > p[0]]
spare = max(15 - real, 1.5); total_move = sum(b - a for a, b, _ in moving) or 1
for a, b, k in pieces:
    if b <= a: continue
    plan.append((a, b, (b - a) / FPS if k == 'real' else spare * (b - a) / total_move, '타이밍 이벤트로 부품 회수'))
if 'repair' in marks and '--with-repair' in sys.argv:
    plan.append((return_start, first('repair'), 4, '미션 1단계 : 전력 복구 완료'))
    plan.append((first('repair'), marks.get('end', [last_frame])[0], 9, '미션 1단계 : 전력 복구 완료'))

from datetime import datetime
out = demo.parent / 'DemoVideos' / ('EscapeSea_Demo_' + datetime.now().strftime('%Y%m%d_%H%M%S_%f') + '.mp4'); out.parent.mkdir(exist_ok=True)
import tempfile, shutil
tmp = Path(tempfile.gettempdir()) / 'EscapeSea_Demo.mp4'  # OpenCV 출력은 ASCII 경로만 지원
writer = None
for code in ('mp4v',):
    writer = cv2.VideoWriter(str(tmp), cv2.VideoWriter_fourcc(*code), FPS, (W, H))
    if writer.isOpened(): break
assert writer.isOpened(),'Could not open the video writer'
prev = None; written = 0
for a, b, seconds, text in plan:
    n = max(1, int(round(seconds * FPS)))
    idx = np.linspace(a, max(a, b - 1), n).round().astype(int)
    for k, i in enumerate(idx):
        img = caption(load(i), text)
        if prev is not None and k < 8: img = cv2.addWeighted(prev, 1 - (k + 1) / 9, img, (k + 1) / 9, 0)
        writer.write(img); written += 1
    prev = img
# 엔딩 카드 2초
card = np.full((H, W, 3), (14, 8, 2), np.uint8)
im = Image.fromarray(card); d = ImageDraw.Draw(im)
for text, f, y in (('다음 : 선체 → 추진기 수리 후 탈출', font, 320), ('Escape Sea · 중간 시연', small, 380)):
    box = d.textbbox((0, 0), text, font=f); d.text(((W - box[2] + box[0]) // 2, y), text, font=f, fill=(214, 248, 255))
card = cv2.cvtColor(np.array(im), cv2.COLOR_RGB2BGR)
for k in range(60):
    writer.write(cv2.addWeighted(prev, 1 - (k + 1) / 9, card, (k + 1) / 9, 0) if k < 8 else card); written += 1
writer.release()
# [AI: ChatGPT] 시작 - 제공된 배경음과 영상 결합
duration=written/FPS
if '--no-audio' in sys.argv:  # 무음 영상: 배경음 결합 없이 그대로 저장
    import shutil; shutil.copy2(tmp, out)
    print(json.dumps({'output': str(out), 'seconds': round(duration, 1), 'source_frames': last_frame, 'qte': len(qte), 'segments': len(plan), 'audio': False}, ensure_ascii=False)); raise SystemExit
import subprocess,imageio_ffmpeg
assert abs(duration-90)<.15, f'Unexpected reel length: {duration}'
music=root/'Content/Audio/EscapeSea/Source/escape-sea-bgm.wav'
assert music.is_file(),music
command=[imageio_ffmpeg.get_ffmpeg_exe(),'-nostdin','-loglevel','error','-i',str(tmp),'-stream_loop','-1','-i',str(music),'-map','0:v:0','-map','1:a:0','-c:v','copy','-c:a','aac','-threads','2','-af',f'volume=0.25,afade=t=in:d=1,afade=t=out:st={max(0,duration-2)}:d=2','-t',str(duration),'-movflags','+faststart',str(out)]
subprocess.run(command,check=True)
assert out.is_file() and out.stat().st_size>100000
# OpenCV's Windows backend needs an ASCII path to read the encoded stream reliably.
verify=cv2.VideoCapture(str(tmp))
assert verify.isOpened() and abs(verify.get(cv2.CAP_PROP_FRAME_COUNT)-written)<2
assert abs(verify.get(cv2.CAP_PROP_FPS)-FPS)<.1
verify.release()
# [AI] 끝
print(json.dumps({'output': str(out), 'seconds': round(written / FPS, 1), 'source_frames': last_frame, 'qte': len(qte), 'segments': len(plan)}, ensure_ascii=False))
# [AI] 끝

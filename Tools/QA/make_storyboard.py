import json, sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
d = Path(sys.argv[1]); out = Path(sys.argv[2]); out.mkdir(parents=True, exist_ok=True)
frames = json.loads((d / "runtime.json").read_text(encoding="utf-8"))["film_frames"]
def pick(phase, t):
    if phase == 0: return frames[-1]["file"]
    c = [f for f in frames if f["phase"] == phase]
    return min(c, key=lambda f: abs(f["phase_time"] - t))["file"]
F = "C:/Windows/Fonts/NotoSansKR-VF.ttf"
def font(s, bold=False):
    f = ImageFont.truetype(F, s)
    try: f.set_variation_by_name("Bold" if bold else "Regular")
    except Exception: pass
    return f
cuts = [
 ("C1", "운전석 대기", "~사용자 입력", (4, 2.5), "1인칭 운전석 · 정면 정비소 문", "탑승 완료 · 출항 준비. [F]로 출항. 계기판 불빛만 켜진 조용한 대기."),
 ("C2", "계류 해제 · 선회", "0.0–2.8초", (1, 1.6), "1인칭 · 운전석 고정", "쿵 하는 계류 해제 진동 → 제자리 180° 선회. 문이 올라가고 차단기가 열리며 문 밖 어두운 도시가 보인다."),
 ("C3", "문 통과", "2.8–3.4초", (1, 3.0), "외부 측면 와이드(정비소 옆)", "검은 컷 0.2초 후, 낮은 높이로 문을 빠져나오는 잠수함. 전조등 빛줄기가 길을 연다. 지붕 통과 없음."),
 ("C4", "상승 · 기척", "3.4–4.3초", (1, 3.8), "외부 · 천천히 밀어 들어감", "꼬리가 지붕을 벗어난 뒤 상승. 아래 어둠 속 크라켄을 키라이트가 서서히 드러낸다. 촉수가 치켜 올라감(예비동작)."),
 ("C5", "강타", "4.3초", (1, 4.4), "외부 · 충격 흔들림", "촉수 한 번에 내리침 → 선체가 밀리며 화면 흔들림. (제안) 0.08초 정지 프레임으로 타격감 강조."),
 ("C6", "포획", "4.3–6.5초", (1, 5.6), "외부 · 서서히 밀착", "촉수가 선체를 감싸 조인다. 자막 '크라켄의 촉수가 선체를 감싸고 있습니다'. 6.25초부터 암전."),
 ("C7", "조타 버티기", "조작 구간", (2, 1.5), "1인칭 · 붉은 경보", "A/D를 번갈아 눌러 떨쳐내기. 실패 시 재시도(C7'), 성공 시 C8."),
 ("C8", "탈출 상승", "0–4.5초", (3, 1.5), "외부 · 크라켄 후퇴", "촉수가 풀리고 크라켄이 어둠으로 물러남. 잠수함은 수면 방향으로 상승, 4.1초부터 암전."),
 ("C9", "엔딩", "2초 영상 + 결과", (0, 4.5), "엔딩 영상 → 결과 화면", "자유 상승 2초 영상 후 '탈출 성공' 화면. [R] 다시 시작."),
]
W, H, PW, PH, TH = 3, 3, 640, 360, 150
sheet = Image.new("RGB", (W * PW + (W + 1) * 16, 90 + H * (PH + TH) + (H + 1) * 16), (12, 20, 22))
dr = ImageDraw.Draw(sheet)
dr.text((16, 18), "ST-051b 후반 영상 콘티 (안) · 이미지는 현재 게임 화면 참고용", font=font(34, True), fill=(220, 235, 230))
for i, (cid, title, time, (ph, pt), cam, desc) in enumerate(cuts):
    x = 16 + (i % W) * (PW + 16); y = 90 + 16 + (i // W) * (PH + TH + 16)
    img = Image.open(d / pick(ph, pt)).convert("RGB").resize((PW, PH))
    sheet.paste(img, (x, y))
    dr.rectangle([x, y, x + 92, y + 40], fill=(20, 120, 110)); dr.text((x + 10, y + 4), cid, font=font(26, True), fill="white")
    dr.text((x, y + PH + 8), f"{title}  ·  {time}", font=font(26, True), fill=(235, 220, 160))
    dr.text((x, y + PH + 44), "카메라: " + cam, font=font(19), fill=(150, 210, 200))
    words, line, lines = desc.split(" "), "", []
    for w_ in words:
        if dr.textlength(line + w_ + " ", font=font(19)) > PW: lines.append(line); line = ""
        line += w_ + " "
    lines.append(line)
    for k, l in enumerate(lines[:3]): dr.text((x, y + PH + 72 + k * 25), l, font=font(19), fill=(215, 225, 225))
sheet.save(out / "storyboard.png")
print(sheet.size)
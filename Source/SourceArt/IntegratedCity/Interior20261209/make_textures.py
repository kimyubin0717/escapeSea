"""ST-054 실내 키트 PBR 텍스처 생성(이음매 없는 주기 노이즈). CUDA venv 파이썬으로 실행.

출력: tex/T_Int_<세트>_{BC,N,ORM}.png (1024). ORM = R:AO G:거칠기 B:금속성, 노멀은 언리얼(DirectX) 규약.
세트: Floor(2 m 판 한 장 = 2x2 철판, 줄무늬 논슬립, 리벳, 이음매 녹), Painted(청록 도장 + 벗겨짐·녹물), Steel(아연도금 강재 + 녹 반점).
"""
import os, sys
import numpy as np
from PIL import Image

N = 1024
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "tex")
os.makedirs(OUT, exist_ok=True)
rng = np.random.default_rng(20261209)


def noise(beta=2.0, lo=2, seed=None):
    """주기(타일링) 1/f^beta 노이즈, 0..1."""
    r = np.random.default_rng(seed) if seed is not None else rng
    f = np.fft.fftfreq(N)[:, None] ** 2 + np.fft.fftfreq(N)[None, :] ** 2
    f = np.sqrt(f) * N
    amp = np.where(f < lo, 0, 1 / np.maximum(f, 1) ** (beta / 2))
    ph = np.exp(2j * np.pi * r.random((N, N)))
    x = np.real(np.fft.ifft2(amp * ph))
    return (x - x.min()) / (x.max() - x.min())


def blur(x, s):
    f = np.fft.fftfreq(N)[:, None] ** 2 + np.fft.fftfreq(N)[None, :] ** 2
    return np.real(np.fft.ifft2(np.fft.fft2(x) * np.exp(-2 * (np.pi * s) ** 2 * f)))


def normal(h, k):
    dx = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * .5 * k
    dy = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * .5 * k
    n = np.stack([-dx, -dy, np.ones_like(h)], -1)  # 행(아래) 방향 기울기를 그대로 → DirectX 녹색
    n /= np.linalg.norm(n, axis=-1, keepdims=True)
    return n * .5 + .5


def save(name, bc, h, k, rough, metal, ao):
    Image.fromarray((np.clip(bc, 0, 1) ** (1 / 2.2) * 255).astype(np.uint8)).save(os.path.join(OUT, f"T_Int_{name}_BC.png"))
    Image.fromarray((normal(h, k) * 255).astype(np.uint8)).save(os.path.join(OUT, f"T_Int_{name}_N.png"))
    orm = np.stack([ao, rough, metal], -1)
    Image.fromarray((np.clip(orm, 0, 1) * 255).astype(np.uint8)).save(os.path.join(OUT, f"T_Int_{name}_ORM.png"))


def lerp(a, b, t): return a + (b - a) * t[..., None]


def C(*rgb): return np.array(rgb, dtype=np.float64)  # 선형 색


yy, xx = np.mgrid[0:N, 0:N] / N
big, mid, fine = noise(2.6, 2), noise(2.0, 6), noise(1.2, 40)

# ---------- Floor: 2x2 철판(각 512px = 1 m) ----------
cell = 512
u, v = (xx * N) % cell, (yy * N) % cell
edge = np.minimum(np.minimum(u, cell - u), np.minimum(v, cell - v))      # 판 가장자리까지 px
seam = np.clip(1 - edge / 3.0, 0, 1)                                     # 이음매 홈
bevel = np.clip(edge / 10.0, 0, 1)
# 논슬립 줄무늬(판마다 방향 교차)
pid = ((xx * N) // cell + (yy * N) // cell) % 2
t = np.where(pid == 0, (xx * N + yy * N), (xx * N - yy * N))
tread = np.clip((np.abs(((t / 22.0) % 1) - .5) - .32) * 9, 0, 1) * (edge > 26)
dash = (np.abs(((np.where(pid == 0, xx * N - yy * N, xx * N + yy * N) / 22.0 / 3) % 1) - .5) < .3)
tread = tread * dash
# 리벳: 가장자리 32px 안쪽, 64px 간격
rv = np.zeros((N, N))
for a in range(32, cell, 64):
    for b in (18, cell - 18):
        for (cx, cy) in ((a, b), (b, a)):
            for ox in (0, cell):
                for oy in (0, cell):
                    d = np.hypot(xx * N - (cx + ox), yy * N - (cy + oy))
                    rv = np.maximum(rv, np.clip(1 - (d / 7.0) ** 2, 0, 1))
h = .55 * bevel + .25 * tread + .5 * np.sqrt(rv) - .8 * seam + .05 * fine
# 녹: 이음매·리벳 주변에서 번짐 + 큰 얼룩
near = np.clip(blur(seam + rv * .6, 6) * 3.0, 0, 1)
rust = np.clip((near * 1.2 + big * .9 + .3 * mid - .78) * 2.6, 0, 1)
algae = np.clip((noise(2.4, 3, 7) - .62) * 4, 0, 1) * (1 - rust)
steel = lerp(C(.09, .1, .1), C(.17, .18, .17), fine * .6 + mid * .4)
bc = lerp(steel, C(.24, .085, .03) * (.7 + .6 * mid[..., None]), rust)
bc = lerp(bc, C(.06, .13, .1), algae * .7)
bc *= (1 - .55 * seam)[..., None] * (1 + .25 * tread)[..., None]
rough = np.clip(.42 + .4 * rust + .15 * algae - .18 * tread + .1 * fine, 0, 1)
metal = np.clip(.85 - .8 * rust - .7 * algae, 0, 1)
ao = np.clip(1 - .7 * seam - .25 * blur(seam, 3), 0, 1)
save("Floor", bc, h, 6.0, rough, metal, ao)

# ---------- Painted: 청록 도장(1 m 반복) ----------
chip = np.clip((noise(1.8, 8, 11) * .7 + big * .5 - .66) * 7, 0, 1)                # 벗겨진 곳
streak = blur(np.clip((noise(1.6, 30, 12) - .55) * 3, 0, 1), 1.5)
streak = np.clip(np.mean([np.roll(streak, k * 9, 0) for k in range(12)], 0) * 4.0, 0, 1) * (.5 + big)   # 아래로 흐른 녹물
scratch = np.clip((np.abs(((xx * 37 + noise(2, 4, 13) * 3) % 1) - .5) < .004) * (noise(1, 20, 14) > .7), 0, 1)
paint = lerp(C(.035, .11, .115), C(.06, .16, .16), mid)
bc = lerp(paint, C(.22, .075, .025) * (.7 + .6 * fine[..., None]), chip)
bc = lerp(bc, C(.16, .06, .02), np.clip(streak * .9, 0, 1))
bc = lerp(bc, C(.25, .26, .25), scratch * .8)
h = -.5 * chip + .08 * fine - .2 * scratch
rough = np.clip(.38 + .45 * chip + .2 * streak + .08 * fine, 0, 1)
metal = np.clip(.05 + .3 * scratch + .2 * chip * (1 - big), 0, 1)
ao = np.clip(1 - .3 * chip, 0, 1)
save("Painted", bc, h, 4.0, rough, metal, ao)

# ---------- Steel: 아연도금 강재(1 m 반복) ----------
spangle = noise(0.6, 60, 21)
spots = np.clip((noise(2.2, 10, 22) + .4 * big - .82) * 6, 0, 1)
bc = lerp(C(.2, .21, .21), C(.32, .33, .32), spangle * .6 + .4 * mid)
bc = lerp(bc, C(.23, .08, .03) * (.7 + .6 * fine[..., None]), spots)
bc = lerp(bc, C(.15, .07, .03), np.clip(streak * .35, 0, 1))
h = .3 * spots * fine + .04 * spangle
rough = np.clip(.3 + .15 * spangle + .5 * spots, 0, 1)
metal = np.clip(.95 - .85 * spots, 0, 1)
ao = np.ones_like(h)
save("Steel", bc, h, 3.0, rough, metal, ao)
print("TEXTURES", sorted(os.listdir(OUT)))

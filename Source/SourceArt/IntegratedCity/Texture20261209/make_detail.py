"""ST-055 세부 텍스처 생성(이음매 없는 타일). CUDA venv 파이썬으로 실행.

T_Detail_Scales_N  : 겹친 물고기 비늘(몬스터 피부용 디테일 노멀, DirectX)
T_Detail_Scales_M  : 비늘 마스크(R=비늘 가장자리 홈, G=비늘 중앙 광택) — 머티리얼에서 거칠기·색 강조
T_Detail_Wear_N/M  : 건물·구조물 마모(긁힘·패임·녹 번짐) 디테일 노멀과 마스크(R=녹/때, G=물때 줄, B=모서리 마모 대체 잡음)
"""
import os
import numpy as np
from PIL import Image

N = 1024
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "tex"); os.makedirs(OUT, exist_ok=True)
rng = np.random.default_rng(55)
yy, xx = np.mgrid[0:N, 0:N].astype(np.float64)


def noise(beta, lo, seed):
    r = np.random.default_rng(seed)
    f = np.sqrt(np.fft.fftfreq(N)[:, None] ** 2 + np.fft.fftfreq(N)[None, :] ** 2) * N
    amp = np.where(f < lo, 0, 1 / np.maximum(f, 1) ** (beta / 2))
    x = np.real(np.fft.ifft2(amp * np.exp(2j * np.pi * r.random((N, N)))))
    return (x - x.min()) / (x.max() - x.min())


def normal(h, k):
    dx = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * .5 * k
    dy = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * .5 * k
    n = np.stack([-dx, -dy, np.ones_like(h)], -1); n /= np.linalg.norm(n, axis=-1, keepdims=True)
    return ((n * .5 + .5) * 255).astype(np.uint8)


def save(name, arr): Image.fromarray(arr).save(os.path.join(OUT, name + ".png"))


# ---- 비늘: 가로 16개, 세로 반 칸씩 엇갈린 32줄. 아래 줄이 위 줄을 덮는다. ----
S = N / 16; R = S * .62
height = np.zeros((N, N)); rim = np.zeros((N, N)); top = np.zeros((N, N))
jit = noise(1.0, 30, 3)
for j in reversed(range(32)):   # 위 줄을 나중에 칠해 각 비늘의 둥근 아래 가장자리가 보이게
    cy = j * S * .5
    for i in range(16):
        cx = i * S + (j % 2) * S * .5
        dx = (xx - cx + N / 2) % N - N / 2; dy = (yy - cy + N / 2) % N - N / 2
        d = np.hypot(dx, dy * 1.15) / R
        inside = d < 1
        dome = np.sqrt(np.clip(1 - d ** 2, 0, 1)) * .55 + .45 * np.clip(dy / R + .2, 0, 1)
        height = np.where(inside, dome, height)
        rim = np.where(inside, np.clip((d - .78) / .22, 0, 1), rim)
        top = np.where(inside, np.clip(1 - d * 1.3, 0, 1), top)
height = height + .04 * jit
save("T_Detail_Scales_N", normal(height, 9.0))
save("T_Detail_Scales_M", (np.stack([rim, top, jit], -1) * 255).astype(np.uint8))

# ---- 마모: 패임·긁힘·물때 ----
big, mid, fine = noise(2.6, 2, 11), noise(2.0, 8, 12), noise(1.2, 60, 13)
pits = np.clip((noise(1.4, 40, 14) - .72) * 5, 0, 1)
scratch = np.zeros((N, N))
for k in range(60):
    a = rng.uniform(0, np.pi); x0, y0 = rng.uniform(0, N, 2); L = rng.uniform(40, 220)
    t = ((xx - x0 + N / 2) % N - N / 2) * np.cos(a) + ((yy - y0 + N / 2) % N - N / 2) * np.sin(a)
    s = -((xx - x0 + N / 2) % N - N / 2) * np.sin(a) + ((yy - y0 + N / 2) % N - N / 2) * np.cos(a)
    scratch = np.maximum(scratch, np.clip(1 - np.abs(s) / 1.2, 0, 1) * (np.abs(t) < L))
streak = np.clip(np.mean([np.roll(np.clip((noise(1.6, 30, 15) - .55) * 3, 0, 1), k * 7, 0) for k in range(16)], 0) * 3.5, 0, 1)
h = -.6 * pits - .35 * scratch + .15 * mid + .05 * fine
grime = np.clip((big * .8 + mid * .5 - .55) * 2.5, 0, 1)
save("T_Detail_Wear_N", normal(h, 5.0))
save("T_Detail_Wear_M", (np.stack([grime, streak, np.clip(pits + scratch * .7, 0, 1)], -1) * 255).astype(np.uint8))
print("DETAIL", sorted(os.listdir(OUT)))

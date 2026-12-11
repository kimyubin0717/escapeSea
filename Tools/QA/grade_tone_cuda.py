"""ST-049: 내보낸 색 텍스처(Original/)를 GPU에서 오프닝 톤으로 보정해 Graded/에 쓴다.

실행: C:/Users/pkt10/venvs/cuda/Scripts/python.exe Tools/QA/grade_tone_cuda.py
apply_tone.py의 grade()와 같은 변환(선형 공간): 환경은 채도 0.62·녹회색 틴트, 분홍/보라 네온은 청록으로,
강조(아이템·장비·잠수함·생물)는 채도 0.88, 발광은 채도만 0.8. 알파는 그대로 둔다. 원본 PNG는 덮어쓰지 않는다.
"""
import json, math
from pathlib import Path
import numpy as np, torch
from PIL import Image

work = Path(__file__).resolve().parents[2] / "Source/SourceArt/Tone20261208"
dev = torch.device("cuda")


def to_linear(c): return torch.where(c <= .04045, c / 12.92, ((c + .055) / 1.055) ** 2.4)
def to_srgb(c): c = c.clamp(0, 1); return torch.where(c <= .0031308, c * 12.92, 1.055 * c ** (1 / 2.4) - .055)


def hue_sat(rgb):
    mx, _ = rgb.max(-1); mn, _ = rgb.min(-1); d = mx - mn; l = (mx + mn) / 2
    s = torch.where(d < 1e-6, torch.zeros_like(d), d / (1 - (2 * l - 1).abs()).clamp_min(1e-6))
    r, g, b = rgb.unbind(-1); dd = d.clamp_min(1e-6)
    h = torch.where(mx == r, ((g - b) / dd) % 6, torch.where(mx == g, (b - r) / dd + 2, (r - g) / dd + 4)) / 6
    return h, s, l


def grade(lin, kind):
    lum = (lin * torch.tensor([.2126, .7152, .0722], device=dev)).sum(-1, keepdim=True)
    if kind == "env":
        h, s, l = hue_sat(lin)
        neon = ((s > .4) & (h > .72) & (h < .96)).unsqueeze(-1)
        teal = torch.tensor([.12, .60, .52], device=dev) * (lum / .492)  # same luminance, teal hue
        mix = (s * .55).unsqueeze(-1)
        lin = torch.where(neon, lum + (teal - lum) * mix, lin)
        lum = (lin * torch.tensor([.2126, .7152, .0722], device=dev)).sum(-1, keepdim=True)
        sat, tint = .62, torch.tensor([.90, 1.0, .90], device=dev)
    elif kind == "accent": sat, tint = .88, torch.tensor([.97, 1.0, .96], device=dev)
    else: sat, tint = .80, torch.tensor([1.0, 1.0, 1.0], device=dev)
    return (lum + (lin - lum) * sat) * tint


def main():
    man = json.loads((work / "manifest.json").read_text(encoding="utf-8"))
    out = work / "Graded"; out.mkdir(exist_ok=True); rows = []
    for t in man["textures"]:
        if not t.get("file"): continue
        img = Image.open(work / "Original" / t["file"]); mode = img.mode
        arr = np.asarray(img.convert("RGBA") if mode not in ("RGBA", "I;16") else img).astype(np.float32)
        scale = 65535. if arr.max() > 255 else 255.
        x = torch.from_numpy(arr / scale).to(dev)
        rgb, alpha = x[..., :3], x[..., 3:]
        with torch.no_grad():
            res = to_srgb(grade(to_linear(rgb), t["kind"]))
        before, after = rgb.mean((0, 1)).tolist(), res.mean((0, 1)).tolist()
        y = torch.cat([res, alpha], -1).cpu().numpy()
        Image.fromarray((y * 255 + .5).clip(0, 255).astype(np.uint8), "RGBA").save(out / t["file"])
        rows.append(dict(file=t["file"], kind=t["kind"], size=list(arr.shape[:2]), mean_before=[round(v, 3) for v in before], mean_after=[round(v, 3) for v in after]))
    (work / "graded.json").write_text(json.dumps(dict(gpu=torch.cuda.get_device_name(0), count=len(rows), rows=rows), indent=1), encoding="utf-8")
    print(json.dumps(dict(gpu=torch.cuda.get_device_name(0), graded=len(rows))))


if __name__ == "__main__":
    main()

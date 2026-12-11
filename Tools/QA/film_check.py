"""검수 촬영 프레임을 FFmpeg로 실제 시간 영상과 타일 시트로 묶는다(연출 확인용, 배포물 아님).

사용: python Tools/QA/film_check.py [촬영 폴더] [--phase N] [--every 초]
  촬영 폴더 기본값: Saved/Automation/Review/FinaleReview (runtime.json의 film_frames 사용)
결과: Saved/Automation/Review/FilmCheck/<폴더명>.mp4, <폴더명>_tile.png (같은 이름은 덮어쓴다)
FFmpeg는 winget Gyan.FFmpeg 설치본을 찾아 -threads 2로 실행한다.
"""
import json, os, subprocess, sys
from pathlib import Path

root = Path(__file__).resolve().parents[2]
args = [a for a in sys.argv[1:]]
phase = None; every = .5
if "--phase" in args: i = args.index("--phase"); phase = int(args[i + 1]); del args[i:i + 2]
if "--every" in args: i = args.index("--every"); every = float(args[i + 1]); del args[i:i + 2]
src = (Path(args[0]).resolve() if args else root / "Saved/Automation/Review/FinaleReview")
rows = json.loads((src / "runtime.json").read_text(encoding="utf-8"))["film_frames"]
if phase is not None: rows = [r for r in rows if r["phase"] == phase]
if len(rows) < 2: raise SystemExit("FILM_CHECK FAIL: 프레임이 2장 미만")

def tool(name):
    pkg = Path(os.environ["LOCALAPPDATA"]) / "Microsoft/WinGet/Packages/Gyan.FFmpeg_Microsoft.Winget.Source_8wekyb3d8bbwe"
    found = sorted(pkg.rglob(name), key=lambda p: p.stat().st_mtime, reverse=True)
    if not found: raise SystemExit(f"FILM_CHECK FAIL: {name} 없음")
    return str(found[0])
ffmpeg = tool("ffmpeg.exe")

out = root / "Saved/Automation/Review/FilmCheck"; out.mkdir(parents=True, exist_ok=True)
name = src.name + (f"_p{phase}" if phase is not None else "")
lines = []
for a, b in zip(rows, rows[1:] + [None]):
    lines.append(f"file '{(src / a['file']).as_posix()}'")
    lines.append(f"duration {max(.02, (b['time'] - a['time']) if b else .2):.3f}")
lines.append(f"file '{(src / rows[-1]['file']).as_posix()}'")
concat = out / f"{name}_concat.txt"; concat.write_text("\n".join(lines) + "\n", encoding="utf-8")  # BOM 없음
video = out / f"{name}.mp4"; tile = out / f"{name}_tile.png"
run = lambda *a: subprocess.run([ffmpeg, "-nostdin", "-hide_banner", "-loglevel", "error", "-y", *a], check=True)
run("-f", "concat", "-safe", "0", "-i", str(concat), "-vf", "fps=30,scale=960:-2", "-c:v", "libx264", "-threads", "2", "-preset", "fast", "-crf", "23", "-pix_fmt", "yuv420p", str(video))
length = rows[-1]["time"] - rows[0]["time"]
n = max(1, min(30, int(length / every) + 1)); cols = 5 if n > 9 else 3
run("-i", str(video), "-vf", f"fps={1 / every},scale=384:-2,tile={cols}x{(n + cols - 1) // cols}", "-frames:v", "1", "-threads", "2", str(tile))
print(f"FILM_CHECK PASS frames={len(rows)} seconds={length:.2f} video={video} tile={tile}")

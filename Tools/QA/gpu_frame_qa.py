"""GPU(CUDA) 화면 검수: 프레임 폴더에서 빈 화면·과노출·정지(끼임) 구간을 찾는다.
실행: C:/Users/pkt10/venvs/cuda/Scripts/python.exe Tools/QA/gpu_frame_qa.py <프레임 폴더> [marks.json]
- 빈 화면: HUD를 피한 화면 중앙 영역의 밝기 표준편차가 매우 낮음(카메라가 메시 안·대상 없음)
- 과노출: 중앙 영역 픽셀의 98% 밝기 이상 비율
- 끼임: 게임이 1초마다 남긴 잠수부 위치(positions.json)로 판정. 어두운 장면에서는 화면 변화만으로 구분되지 않음(보정 결과)
임계값(2026-11-28 보정): 빈 화면 std<0.012 그리고 윤곽<0.008 / 정상 어두운 장면 std≥0.025·윤곽≥0.014
"""
import json, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import cv2, numpy as np, torch

folder = Path(sys.argv[1]); marks_path = Path(sys.argv[2]) if len(sys.argv) > 2 else None
files = sorted(folder.glob('*.png'))
assert files, f'no frames in {folder}'
dev = torch.device('cuda')
torch.set_num_threads(2);cv2.setNumThreads(1)
SW, SH = 320, 180  # 축소 해상도

def read(p):  # 한글 경로 대응
    img = cv2.imdecode(np.fromfile(str(p), np.uint8), cv2.IMREAD_GRAYSCALE)
    return cv2.resize(img, (SW, SH), interpolation=cv2.INTER_AREA)

# [AI: ChatGPT] 시작 - 프레임 검수 GPU·메모리 사용 제한
lap = torch.tensor([[[[0, 1, 0], [1, -4, 1], [0, 1, 0]]]], device=dev, dtype=torch.float32)
statistics=[]
with torch.inference_mode(), ThreadPoolExecutor(2) as pool:
    for start in range(0,len(files),2000):
        gray=np.stack(list(pool.map(read,files[start:start+2000])))
        x=torch.from_numpy(gray).to(dev,torch.float16)/255.0
        center=x[:,int(SH*.28):int(SH*.78),int(SW*.32):int(SW*.68)]
        flat=center.flatten(1).float()
        edge=torch.cat([torch.nn.functional.conv2d(c[:,None].float(),lap).abs().flatten(1).mean(1) for c in center.split(256)])
        statistics.append(torch.stack([flat.std(1),flat.mean(1),(flat>.98).float().mean(1),edge],1).cpu())
        del gray,x,center,flat,edge
std,mean,over,edge=torch.cat(statistics).unbind(1)
blank = (std < .012) & (edge < .008)
# [AI] 끝
overexp = over > .25

def runs(mask, min_len):
    m = mask.cpu().numpy().astype(np.int8); out = []; i = 0
    while i < len(m):
        if m[i]:
            j = i
            while j < len(m) and m[j]: j += 1
            if j - i >= min_len: out.append([i, j - 1])
            i = j
        else: i += 1
    return out

stages = []
if marks_path and marks_path.exists():
    stages = sorted((m['frame'], m['name']) for m in json.loads(marks_path.read_text(encoding='utf-8')) if m['name'] != 'qte')
def stage_of(f):
    name = 'start'
    for start, n in stages:
        if f >= start: name = n
    return name

report = {'frames': len(files), 'device': torch.cuda.get_device_name(0),
          'cuda_tensor_peak_mb': round(torch.cuda.max_memory_allocated()/1024**2,1),
          'blank_runs': [{'frames': r, 'stage': stage_of(r[0]), 'seconds': round((r[1] - r[0] + 1) / 30, 1)} for r in runs(blank, 15)],
          'overexposed_runs': [{'frames': r, 'stage': stage_of(r[0]), 'seconds': round((r[1] - r[0] + 1) / 30, 1)} for r in runs(overexp, 30)],
          'mean_luma': round(float(mean.mean()), 3)}
stuck = []
pos_path = folder.parent / 'positions.json'
if pos_path.exists():
    pos = json.loads(pos_path.read_text(encoding='utf-8'))  # [[frame, x, y], ...] 1초 간격
    i = 0
    while i < len(pos):
        j = i
        while j + 1 < len(pos) and ((pos[j + 1][1] - pos[i][1]) ** 2 + (pos[j + 1][2] - pos[i][2]) ** 2) ** .5 < 150: j += 1
        if j - i >= 8: stuck.append({'frames': [pos[i][0], pos[j][0]], 'stage': stage_of(pos[i][0]), 'seconds': j - i})
        i = j + 1
report['stuck_runs'] = stuck  # 8초 이상 1.5m 안에 머무름
report['ok'] = not report['blank_runs'] and not report['overexposed_runs'] and not [s for s in stuck if s['stage'] not in ('start', 'menu', 'tutorial', 'topview', 'orbit', 'inventory', 'lobby', 'repair', 'end')]
(folder.parent / 'gpu_frame_qa.json').write_text(json.dumps(report, ensure_ascii=False, indent=1), encoding='utf-8')
print(json.dumps(report, ensure_ascii=False))
raise SystemExit(0 if report['ok'] else 1)

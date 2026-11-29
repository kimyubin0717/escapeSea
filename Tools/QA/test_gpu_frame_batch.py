# [AI: ChatGPT] 시작 - CUDA 프레임 배치 경계 검사
import json,shutil,runpy,sys,tempfile
from pathlib import Path
import cv2,numpy as np
root=Path(__file__).resolve().parents[2]
record=root/'Saved/Automation/Review'
folder=Path(tempfile.mkdtemp(prefix='GpuBatchProbe_',dir=record))/'frames';folder.mkdir()
pixels=(((np.indices((180,320)).sum(axis=0)//8)%2)*100+80).astype(np.uint8)
seed=folder/'00000.png';assert cv2.imencode('.png',pixels)[1].tofile(str(seed)) is None
for i in range(1,2001):shutil.copyfile(seed,folder/f'{i:05d}.png')
sys.argv=[str(root/'Tools/QA/gpu_frame_qa.py'),str(folder)]
try:runpy.run_path(sys.argv[0],run_name='__main__')
except SystemExit as e:assert e.code==0,e.code
report=json.loads((folder.parent/'gpu_frame_qa.json').read_text(encoding='utf-8'))
assert report['frames']==2001 and report['ok'] and not report['overexposed_runs']
print('GPU_CHECK PASS: 2001 frames crossed the 2000-frame CUDA batch boundary')
# [AI] 끝

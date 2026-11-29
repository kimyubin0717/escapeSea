"""Second pass: soften underwater cues while retaining clear menu feedback."""
from pathlib import Path
import json
import shutil
import numpy as np
import soundfile as sf
from scipy.signal import butter,sosfiltfilt

project=Path(__file__).resolve().parents[2]
audio=project/'Content/Audio/EscapeSea'
first=Path.home()/'SeaPresentation20261127/SoundFirstPass'
first.mkdir(parents=True,exist_ok=True)
for cue in json.loads((audio/'cues.json').read_text(encoding='utf8')):
    p=audio/cue['file']
    before=first/p.name
    if not before.exists():shutil.copy2(p,before)
    x,sr=sf.read(str(before),always_2d=True)
    if cue['name'] not in ['ui_confirm','escape','repair_complete']:
        cutoff=2800 if cue['name'] in ['cache_open','qte_fail','diver_hurt','hide'] else 4200
        x=sosfiltfilt(butter(2,cutoff,fs=sr,btype='lowpass',output='sos'),x,axis=0)
    # Remove DC and gently seal both edges after filtering.
    x-=np.mean(x,axis=0,keepdims=True)
    n=min(int(sr*.004),len(x)//3)
    ramp=np.sin(np.linspace(0,np.pi/2,n))**2
    x[:n]*=ramp[:,None];x[-n:]*=ramp[::-1,None]
    sf.write(str(p),x,sr,subtype='PCM_16')
with (audio/'CUES.md').open('a',encoding='utf8') as f:
    f.write('\n2차 제작: 수중 장비·충격음의 고역을 완화하고 DC·경계 클릭을 제거했다. 첫 제작본은 작업 기록의 `SoundFirstPass`에 보존했다.\n')

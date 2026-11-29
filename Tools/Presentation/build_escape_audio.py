"""Offline layered submarine encounter effects. Listening/metrics deferred by user."""
import json,zipfile
from pathlib import Path
import numpy as np
import soundfile as sf
from scipy.signal import butter,sosfilt

project=Path(__file__).resolve().parents[2];audio=project/'Content/Audio/EscapeSea';out=audio/'Source';sr=48000
rng=np.random.default_rng(411)
def noise(n,lo,hi):return sosfilt(butter(2,[lo,hi],btype='bandpass',fs=sr,output='sos'),rng.normal(0,1,n))
def write(name,x,peak=.28):
    x=x-np.mean(x);edge=min(1200,len(x)//8);x[:edge]*=np.linspace(0,1,edge);x[-edge:]*=np.linspace(1,0,edge)
    x=x/max(np.max(np.abs(x)),.001)*peak;sf.write(out/(name+'.wav'),x,sr,subtype='PCM_16')
cues=[('emergency_alarm',2.4,'교대하는 잠수함 경보음. 완만한 어택과 짧은 선실 잔향으로 위험을 알린다.'),('hull_strain',2.6,'촉수 압박으로 선체가 휘는 저음 금속 마찰과 두 차례 충격.'),('steering_turn',.23,'핸들을 꺾을 때 나는 작은 기계 래칫과 유압 마찰.'),('tentacle_release',1.5,'촉수 흡착이 떨어지는 연속 파열과 물살.'),('departure_engine',4.5,'잠수함 전동 추진기의 상승하는 회전음과 물살.'),('emergency_voice',0,'한국어 선내 방송: 비상, 외부 공격 및 좌우 조타 안내.')]
ledger=audio/'CUES.md'
with ledger.open('a',encoding='utf8') as f:
    f.write('\n## 크라켄 탈출 연출 · 적용 / 검증 보류\n')
    for name,dur,brief in cues:f.write(f'- `{name}.wav`: {brief}\n')
for name,dur,brief in cues:
    if name=='emergency_voice':continue
    t=np.arange(round(sr*dur))/sr;n=len(t)
    if name=='emergency_alarm':
        beat=(np.sin(2*np.pi*t/1.2)>0).astype(float);freq=510+beat*140
        phase=2*np.pi*np.cumsum(freq)/sr;env=.35+.65*np.sin(np.pi*(t% .6)/.6)**2
        x=env*(np.sin(phase)+.2*np.sin(phase*2)+.08*noise(n,400,1800))
    elif name=='hull_strain':
        x=.35*noise(n,80,650)*(np.sin(np.pi*t/dur)**2)+np.sin(2*np.pi*(55*t+7*t*t))*np.exp(-t*1.5)
        for start in [.15,1.15]:
            a=np.maximum(t-start,0);x+=(t>=start)*np.exp(-a*6)*(np.sin(2*np.pi*118*a)+.3*np.sin(2*np.pi*263*a))
    elif name=='steering_turn':
        x=noise(n,600,4200)*np.exp(-t*18)*.2
        for start in [0,.045,.09]:
            a=np.maximum(t-start,0);x+=(t>=start)*np.exp(-a*80)*(np.sin(2*np.pi*740*a)+.4*np.sin(2*np.pi*1711*a))
    elif name=='tentacle_release':
        x=noise(n,150,2300)*np.sin(np.pi*t/dur)**2*.5
        for start in [0,.13,.3,.52]:
            a=np.maximum(t-start,0);x+=(t>=start)*np.exp(-a*20)*np.sin(2*np.pi*(95*a+140*a*a))
    else:
        phase=2*np.pi*(48*t+15*t*t);x=(.25+.75*np.minimum(t/2,1))*(np.sin(phase)+.35*np.sin(phase*2)+.3*noise(n,70,1400))
    # Short, quiet cabin reflection preserves the transient while adding metal volume.
    delay=int(.073*sr);x[delay:]+=x[:-delay].copy()*.15
    write(name,x,.2 if name=='steering_turn' else .3)
voice=out/'emergency_voice_raw.wav'
if voice.exists():
    x,rate=sf.read(voice);x=x.mean(axis=1) if x.ndim>1 else x
    from scipy.signal import resample_poly
    from math import gcd
    g=gcd(sr,rate);x=resample_poly(x,sr//g,rate//g)
    x=sosfilt(butter(2,[280,3200],btype='bandpass',fs=sr,output='sos'),x)
    delay=int(.045*sr);x[delay:]+=x[:-delay].copy()*.12;write('emergency_voice',x,.48)
else:raise RuntimeError('Korean speech source has not been generated')
manifest=json.loads((audio/'cues.json').read_text(encoding='utf8'))
manifest=[c for c in manifest if c['name'] not in {x[0] for x in cues}]
manifest.extend({'name':name,'file':'Source/'+name+'.wav','event':brief} for name,_,brief in cues)
(audio/'cues.json').write_text(json.dumps(manifest,ensure_ascii=False,indent=2),encoding='utf8')
archive=Path.home()/'SeaPresentation20261127/EscapeSea_Audio.zip'
with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED) as z:
    for p in audio.rglob('*'):
        if p.is_file() and p.suffix.lower() in ['.wav','.md','.json'] and p.name!='emergency_voice_raw.wav':z.write(p,p.relative_to(audio))
print('6 encounter cues generated and audio bundle updated; no listening or QA executed.')

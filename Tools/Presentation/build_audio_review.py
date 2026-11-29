"""Audition the actual default game mix; does not alter production sound files."""
from pathlib import Path
import json
import numpy as np
import soundfile as sf
from scipy.signal import resample_poly

project=Path(__file__).resolve().parents[2]
source=project/'Content/Audio/EscapeSea/Source'
output=Path.home()/'SeaQA20261127/ModelFixes'
names=['ui_confirm','pickup','oxygen_use','battery_charge','flashlight','cache_open','qte_fail','repair_start','repair_complete','diver_hurt','hide','escape','failure']
music,rate=sf.read(source/'escape-sea-bgm.wav',always_2d=True)
if rate!=48000:music=resample_poly(music,48000,rate)
mix=music[:len(names)*4*48000].copy()*.25
rows=[]
for index,name in enumerate(names):
    sound,rate=sf.read(source/(name+'.wav'),always_2d=True)
    assert rate==48000
    if sound.shape[1]==1:sound=np.repeat(sound,2,axis=1)
    at=(index*4+1)*48000
    gain=.7 if name=='ui_confirm' else .7*.8
    mix[at:at+len(sound)]+=sound*gain
    rows.append({'at_seconds':index*4+1,'cue':name,'gain':gain})
mix[-48000:]*=np.linspace(1,0,48000)[:,None]
peak=float(np.max(np.abs(resample_poly(mix,4,1))))
assert peak<10**(-1/20),'Default mix exceeds -1dBTP'
sf.write(output/'AudioMixReview.wav',mix,48000,subtype='PCM_16')
report={'seconds':len(mix)/48000,'default_music':.25,'default_effects':.7,'true_peak_db':20*np.log10(peak),'cues':rows}
(output/'AudioMixReview.json').write_text(json.dumps(report,indent=2))
print(json.dumps(report))

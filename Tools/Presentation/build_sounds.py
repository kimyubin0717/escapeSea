"""Rebuild Escape Sea effects with the installed sound skill, one cue at a time."""
from pathlib import Path
import json
import os
import shutil
import subprocess

project=Path(__file__).resolve().parents[2]
runtime=Path.home()/'.sound-skill'
audio=project/'Content/Audio/EscapeSea'
source=audio/'Source'
source.mkdir(parents=True,exist_ok=True)
cues=[
    ('ui_confirm','click',.12,-3,-20,'시작·설정·조작안내·돌아가기 메뉴 버튼'),
    ('pickup','pickup',.45,-5,-12,'부품 QTE 성공, 오리발·용접기 획득'),
    ('oxygen_use','magic',.65,-14,-15,'Q 산소통 사용, 산소 보급품 획득'),
    ('battery_charge','electric',.55,-8,-14,'손전등 배터리 보급'),
    ('flashlight','click',.14,-9,-16,'F 손전등 켜기·끄기'),
    ('cache_open','collision',.45,-6,-13,'상자·부품 회수 QTE 시작'),
    ('qte_fail','collision',.65,-11,-10,'QTE 실패·시간 초과'),
    ('repair_start','electric',.7,-6,-14,'잠수함 수리 시작'),
    ('repair_complete','sell',.85,-5,-12,'잠수함 수리 단계 완료'),
    ('diver_hurt','hit',.4,-7,-12,'잠수부 피격'),
    ('hide','cave',.6,0,-20,'은신 시작·해제'),
    ('escape','sell',1.4,0,-10,'잠수함 탈출 성공'),
    ('failure','magic',1.2,-20,-14,'잠수 실패'),
]
manifest=[]
for name,preset,duration,pitch,volume,event in cues:
    manifest.append(dict(name=name,file='Source/'+name+'.wav',preset=preset,
                         duration=duration,pitch=pitch,volume_db=volume,event=event))
audio.joinpath('CUES.md').write_text(
    '# Escape Sea 음향 배치\n\n'
    '제공된 음악은 음량을 낮춘 반복 배경음으로 사용한다. 효과음은 수중 장비의 짧은 기계 반응과 낮은 공명으로 구성하고, 잔향은 짧게 유지한다. 메뉴 피드백은 작고 짧게, 실패·피격은 낮고 둔하게, 획득·수리 완료는 상승하는 장비 신호로 구별한다. 반복 입력은 동일 소리를 겹치지 않도록 제한한다.\n\n'
    '| 파일 | 재생 위치 | 설계 |\n|---|---|---|\n'+
    ''.join(f'| `{name}.wav` | {event} | {preset}, {duration}초, {pitch:+}반음, {volume}dB |\n'
            for name,preset,duration,pitch,volume,event in cues)+
    '\n배경음악: `Source/escape-sea-bgm.wav` (사용자 제공 MP3의 음량 조정본). 기본 음량: 음악 25%, 효과음 70%.\n',encoding='utf8')
audio.joinpath('cues.json').write_text(json.dumps(manifest,ensure_ascii=False,indent=2),encoding='utf8')
previous=project/'Content/UI/audio/escape-sea-bgm.wav'
if previous.exists():shutil.copy2(previous,source/'escape-sea-bgm.wav')
env=os.environ.copy()
env.update(OMP_NUM_THREADS='1',OPENBLAS_NUM_THREADS='1',MKL_NUM_THREADS='1')
for cue in manifest:
    subprocess.run([str(runtime/'.venv/Scripts/python.exe'),str(runtime/'scripts/sfx.py'),
                    cue['preset'],'-o',str(audio/cue['file']),'--dur',str(cue['duration']),
                    '--pitch',str(cue['pitch']),'--volume',str(cue['volume_db']),
                    '--seed',str(27+manifest.index(cue))],check=True,env=env)

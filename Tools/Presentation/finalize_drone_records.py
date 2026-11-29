# [AI: ChatGPT] 시작 - 탐사 보조 드론 기능 구현
"""Update cue placement records and the existing audio bundle without regenerating sound."""
from pathlib import Path
import json,re,zipfile

project=Path(__file__).resolve().parents[2]
audio=project/'Content/Audio/EscapeSea'
ledger=audio/'CUES.md'
sections=re.split(r'(?=^## )',ledger.read_text(encoding='utf8'),flags=re.MULTILINE)
seen=set();unique=[]
for section in sections:
    key=section.strip()
    if key and key not in seen:unique.append(section);seen.add(key)
text=''.join(unique).rstrip()+'\n'
heading='## 탐사 보조 드론 · 기존 효과음 재사용'
if heading not in text:
    text+='\n'+heading+'\n'
    text+='- `pickup.wav`: 잔해 회수. 후보 생성은 한 번만 진행합니다.\n'
    text+='- `repair_complete.wav`: 기능 선택 확정·드론 복구 완료.\n'
    text+='- `qte_fail.wav`: 시야가 통하는 가까운 적의 드론 위험 경보. 재알림 간격 8초.\n'
    text+='- `cache_open.wav`: 소음 유인 지점 도착 및 6초간 주기적 소음. 적은 드론의 지점을 조사합니다.\n'
ledger.write_text(text,encoding='utf8')
manifest=audio/'cues.json';cues=json.loads(manifest.read_text(encoding='utf8'))
placements={'pickup':'드론 잔해 회수','repair_complete':'드론 기능 선택 확정·복구 완료','qte_fail':'드론 근거리 위험 경보','cache_open':'드론 소음 유인'}
for cue in cues:
    extra=placements.get(cue['name'])
    if extra and extra not in cue.get('event',''):cue['event']=cue.get('event','')+' / '+extra
manifest.write_text(json.dumps(cues,ensure_ascii=False,indent=2),encoding='utf8')
archive=Path.home()/'SeaPresentation20261127/EscapeSea_Audio.zip'
with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED) as z:
    for file in audio.rglob('*'):
        if file.is_file() and file.suffix.lower() in {'.wav','.md','.json'} and file.name!='emergency_voice_raw.wav':
            z.write(file,file.relative_to(audio))
print('Updated cue placement ledger and existing audio bundle. Sound files were not regenerated.')
# [AI] 끝

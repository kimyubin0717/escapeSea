"""Preserve user saves around the explicitly requested manual game review."""
from pathlib import Path
import json
import subprocess
import sys

project=Path(__file__).resolve().parents[2]
record=Path(sys.argv[2]) if len(sys.argv)>2 else Path.home()/'SeaQA20261127'
record.mkdir(exist_ok=True)
manifest=record/'session.json'
names=['AbyssRun.json','AbyssCityRun.json','AbyssCompactRun.json']
if sys.argv[1]=='start':
    if manifest.exists():raise SystemExit('Existing QA session must be restored first.')
    backup=record/'OriginalSaves';backup.mkdir(exist_ok=True)
    present=[]
    for name in names:
        p=project/'Saved/SaveGames'/name
        if p.exists():
            (backup/name).write_bytes(p.read_bytes());present.append(name)
    state={'present':present}
    manifest.write_text(json.dumps(state))
    p=subprocess.Popen(['C:/Program Files/Epic Games/UE_5.7/Engine/Binaries/Win64/UnrealEditor.exe',
        str(project/'mama.uproject'),'-game','-windowed','-ResX=1280','-ResY=800',
        '-ExecCmds=t.MaxFPS 60','-abslog='+str(record/'manual-play.log')],
        creationflags=subprocess.BELOW_NORMAL_PRIORITY_CLASS)
    state['pid']=p.pid;manifest.write_text(json.dumps(state))
    print('Manual QA game PID:',p.pid)
elif sys.argv[1]=='restart':
    state=json.loads(manifest.read_text())
    number=state.get('restart',0)+1
    p=subprocess.Popen(['C:/Program Files/Epic Games/UE_5.7/Engine/Binaries/Win64/UnrealEditor.exe',
        str(project/'mama.uproject'),'-game','-windowed','-ResX=1280','-ResY=800',
        '-ExecCmds=t.MaxFPS 60','-abslog='+str(record/f'manual-play-{number}.log')],
        creationflags=subprocess.BELOW_NORMAL_PRIORITY_CLASS)
    state.update(pid=p.pid,restart=number);manifest.write_text(json.dumps(state))
    print('Restarted manual QA game PID:',p.pid)
elif sys.argv[1]=='restore':
    state=json.loads(manifest.read_text())
    captured=record/'ReviewedSaves';captured.mkdir(exist_ok=True)
    for name in names:
        p=project/'Saved/SaveGames'/name
        if p.exists():(captured/name).write_bytes(p.read_bytes())
        if name in state['present']:p.write_bytes((record/'OriginalSaves'/name).read_bytes())
        elif p.exists():p.unlink()
    manifest.rename(record/'session-restored.json')
    print('Preserved reviewed run separately and restored original saves.')

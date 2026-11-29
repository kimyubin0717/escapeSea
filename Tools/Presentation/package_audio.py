"""Collect the final audio sources and placement ledger in one ZIP."""
from pathlib import Path
import filecmp
import zipfile

project=Path(__file__).resolve().parents[2]
folder=project/'Content/Audio/EscapeSea'
destination=Path.home()/'SeaPresentation20261127/EscapeSea_Audio.zip'
with zipfile.ZipFile(destination,'w',compression=zipfile.ZIP_DEFLATED,compresslevel=3) as out:
    for p in sorted((folder/'Source').glob('*.wav')):
        out.write(p,p.relative_to(folder))
    for name in ['CUES.md','cues.json']:
        out.write(folder/name,name)
print(destination)
old=project/'Content/UI/audio/escape-sea-bgm.wav'
if old.exists() and filecmp.cmp(old,folder/'Source/escape-sea-bgm.wav',shallow=False):
    old.unlink()
    if not any(old.parent.iterdir()):old.parent.rmdir()

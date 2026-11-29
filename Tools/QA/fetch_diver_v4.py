"""Fetch only the two changed diver assets from the reviewed, pinned public commit."""
import hashlib
import json
from pathlib import Path
import urllib.request

commit='1d2b00cc6ee7c05730e25bb08fdb52b7cb6651ce'
folder=Path(__file__).resolve().parents[2]/'Saved/Automation/Review/DiverV4/Incoming'
folder.mkdir(parents=True,exist_ok=True)
manifest=[]
for path,magic in [('SK_Diver.fbx',b'Kaydara FBX Binary'),('Source/Diver.blend',b'BLENDER')]:
    output=folder/Path(path).name
    url=f'https://raw.githubusercontent.com/kevin53202-crypto/UnderwaterHideSeek_Assets/{commit}/{path}'
    if not output.exists():
        with urllib.request.urlopen(url,timeout=60) as response,output.with_suffix(output.suffix+'.download').open('wb') as handle:
            while block:=response.read(1024*1024):handle.write(block)
        output.with_suffix(output.suffix+'.download').replace(output)
    data=output.read_bytes()
    # Blender also supports gzip/zstd compressed .blend files.
    assert data.startswith(magic) or (path.endswith('.blend') and data[:4] in (b'\x28\xb5\x2f\xfd',b'\x1f\x8b\x08\x00')), path
    manifest.append(dict(path=path,commit=commit,url=url,bytes=len(data),sha256=hashlib.sha256(data).hexdigest()))
(folder.parent/'source-manifest.json').write_text(json.dumps(manifest,indent=2),encoding='utf-8')
print(json.dumps(manifest))

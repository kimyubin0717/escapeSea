"""Repair moved texture references without changing approved mesh or rig geometry."""
import bpy
import json
import shutil
import sys
from pathlib import Path

project=Path(__file__).resolve().parents[2]
species=SPECIES
source=project/'Source/SourceArt/IntegratedCity/Monsters'/species/(species+'.blend')
record=Path.home()/'SeaQA20261127'
backup=record/'SourceBeforeRelink'/source.name
backup.parent.mkdir(exist_ok=True)
if not backup.exists():shutil.copy2(source,backup)
bpy.ops.wm.open_mainfile(filepath=str(source))
fixed=[]
for image in bpy.data.images:
    if not image.name.startswith('T_'+species+'_'):continue
    local=source.parent/'Textures'/(image.name.split('.')[0]+'.png')
    if not local.exists():
        downloaded=Path.home()/'Downloads/UnderwaterHideSeek_Assets/Textures'/local.name
        if downloaded.exists():
            local.parent.mkdir(exist_ok=True);shutil.copy2(downloaded,local)
    if local.exists():
        image.filepath=bpy.path.relpath(str(local))
        image.reload();fixed.append(image.name)
# Some approved sources were authored in Blender 5.3; inspect in memory without
# saving them back from the installed 5.2 editor.
meshes=[o for o in bpy.context.scene.objects if o.type=='MESH']
preferred=[o for o in meshes if o.name.startswith('SK_'+species+'_Body')]
body=preferred[0] if preferred else max(meshes,key=lambda o:len(o.data.vertices))
sys.path.insert(0,str(Path.home()/'.codex/skills/blender-asset-qa/scripts'))
import qa_check
r=qa_check.run(objects=[body.name],profile='game',max_tris=100000)
r.update(species=species,body=body.name,inspection_texture_relinks=fixed,original_preserved=True,max_influences=max((len(v.groups) for v in body.data.vertices),default=0))
(record/('model_'+species+'.json')).write_text(json.dumps(r,indent=2))
print(json.dumps({'species':species,'body':body.name,'relinked':fixed,'errors':r['errors'][:10],
                  'warnings':r['warnings'][:5],'triangles':r['objects'][body.name]['tris'],'max_influences':r['max_influences']}))

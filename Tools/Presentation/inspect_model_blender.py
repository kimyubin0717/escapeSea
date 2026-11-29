import bpy
import json
import sys
from pathlib import Path

project=Path(__file__).resolve().parents[2]
species=SPECIES
source=project/'Source/SourceArt/IntegratedCity/Monsters'/species/(species+'.blend')
if not source.exists():source=Path.home()/'Downloads/UnderwaterHideSeek_Assets/Source'/(species+'.blend')
col=bpy.data.collections.new('QA_'+species);bpy.context.scene.collection.children.link(col)
with bpy.data.libraries.load(str(source),link=False) as (src,dst):
    dst.objects=list(src.objects);dst.actions=list(src.actions)
for ob in dst.objects:
    if ob is not None:col.objects.link(ob)
meshes=[o for o in col.objects if o.type=='MESH']
body=max(meshes,key=lambda o:len(o.data.vertices))
preferred=[o for o in meshes if o.name.startswith('SK_'+species+'_Body')]
if preferred:body=preferred[0]
for ob in bpy.context.scene.objects:
    ob.hide_set(ob not in list(col.all_objects));ob.hide_render=ob not in list(col.all_objects)
sys.path.insert(0,str(Path.home()/'.codex/skills/blender-asset-qa/scripts'))
import qa_check
report=qa_check.run(objects=[body.name],profile='game',max_tris=100000)
report['species']=species
report['body']=body.name
report['max_influences']=max((len(v.groups) for v in body.data.vertices),default=0)
report['rigs']=[{'name':o.name,'bones':len(o.data.bones)} for o in col.objects if o.type=='ARMATURE']
(Path.home()/'SeaQA20261127'/('model_'+species+'.json')).write_text(json.dumps(report,indent=2))
print(json.dumps({'species':species,'body':body.name,'pass':report['pass'],'errors':report['errors'][:8],
                  'warnings':report['warnings'][:5],'max_influences':report['max_influences'],'rigs':report['rigs'],
                  'triangles':report['objects'][body.name]['tris']}))

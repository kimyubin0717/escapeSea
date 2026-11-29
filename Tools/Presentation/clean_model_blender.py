"""Conservative mesh cleanup; keep UVs, rig names and animation data."""
import bpy
import bmesh
import json
import sys
from pathlib import Path

species=SPECIES
project=Path.home()/'OneDrive/문서/Unreal Projects/mama'
source=project/'Source/SourceArt/IntegratedCity/Monsters'/species/(species+'.blend')
if species=='Diver':source=Path.home()/'Downloads/UnderwaterHideSeek_Assets/Source/Diver.blend'
assert source.is_file()
bpy.ops.wm.open_mainfile(filepath=str(source))
body=max((ob for ob in bpy.context.scene.objects if ob.type=='MESH' and ob.name.startswith('SK_'+species)),key=lambda ob:len(ob.data.vertices))
bpy.context.view_layer.objects.active=body
for image in bpy.data.images:
    if image.name.startswith('T_'+species+'_'):
        local=source.parent/'Textures'/(image.name.split('.')[0]+'.png')
        fallback=project/'Source/SourceArt/IntegratedCity/Monsters'/species/'Textures'/(image.name.split('.')[0]+'.png')
        downloaded=Path.home()/'Downloads/UnderwaterHideSeek_Assets/Textures'/(image.name.split('.')[0]+'.png')
        local=next((p for p in [local,fallback,downloaded] if p.is_file()),None)
        if local:image.filepath=str(local);image.reload()
for modifier in body.modifiers:
    if modifier.type=='ARMATURE':modifier.object.data.pose_position='REST'
before=[len(body.data.vertices),len(body.data.polygons)]
bm=bmesh.new();bm.from_mesh(body.data)
bmesh.ops.remove_doubles(bm,verts=list(bm.verts),dist=.000001)
bmesh.ops.dissolve_degenerate(bm,edges=list(bm.edges),dist=.000001)
bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
bm.to_mesh(body.data);bm.free();body.data.update()
weight_changes=0
for vertex in body.data.vertices:
    groups=sorted([(g.group,g.weight) for g in vertex.groups if g.weight>0.0001],key=lambda pair:-pair[1])
    if len(groups)>4:
        weight_changes+=1
        for index,weight in groups[4:]:body.vertex_groups[index].remove([vertex.index])
        total=sum(weight for index,weight in groups[:4])
        for index,weight in groups[:4]:body.vertex_groups[index].add([vertex.index],weight/total,'REPLACE')
sys.path.insert(0,str(Path.home()/'.codex/skills/blender-asset-qa/scripts'))
import qa_check
sys.path.insert(0,str(project/'Tools/Presentation'))
from model_mesh_utils import orient_outward
bm=bmesh.new();bm.from_mesh(body.data);orient_outward(bm);bm.to_mesh(body.data);bm.free();body.data.update()
report=qa_check.run(objects=[body.name],max_tris=200000)
report['cleanup']={'before':before,'after':[len(body.data.vertices),len(body.data.polygons)],'weight_changes':weight_changes}
record=Path.home()/'SeaQA20261127/ModelFixes';record.mkdir(exist_ok=True)
(record/(species+'_clean.json')).write_text(json.dumps(report,indent=2))
print(json.dumps({'species':species,'body':body.name,'cleanup':report['cleanup'],'errors':report['errors'][:8],'warnings':report['warnings'][:5]}))

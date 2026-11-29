import bpy
import bmesh
import json
import shutil
import sys
from pathlib import Path

project=Path(__file__).resolve().parents[2]
folder=project/'Source/SourceArt/IntegratedCity/StreetLighting'
source=folder/'StreetLighting.blend'
record=Path.home()/'SeaQA20261127'
before=record/'StreetLighting_before_QA.blend'
if not before.exists():shutil.copy2(source,before)
with bpy.data.libraries.load(str(source),link=False) as (src,dst):
    dst.collections=['EscapeSea_StreetLighting_Source','EscapeSea_StreetLighting_Export']
for col in dst.collections:bpy.context.scene.collection.children.link(col)
col=dst.collections[1]
lamp=next(o for o in col.objects if o.name.startswith('SM_EscapeSea_StreetLamp'))
proxy=next(o for o in col.objects if o.name.startswith('UCX_'))
bm=bmesh.new();bm.from_mesh(lamp.data);visited=set()
for seed in bm.verts:
    if seed in visited:continue
    group=[];stack=[seed];visited.add(seed)
    while stack:
        v=stack.pop();group.append(v)
        for edge in v.link_edges:
            other=edge.other_vert(v)
            if other not in visited:visited.add(other);stack.append(other)
    if max(v.co.z for v in group)-min(v.co.z for v in group)>2.5 and max(abs(v.co.x) for v in group)<.12:
        for v in group:
            if v.co.z>2.98:v.co.z=2.98
bmesh.ops.triangulate(bm,faces=[f for f in bm.faces if len(f.verts)>4])
bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces));bm.to_mesh(lamp.data);bm.free()
for name in ['Cube','Camera','Light']:
    ob=bpy.data.objects.get(name)
    if ob is not None:bpy.data.objects.remove(ob,do_unlink=True)
sys.path.insert(0,str(Path.home()/'.codex/skills/blender-asset-qa/scripts'))
import qa_check
report=qa_check.run(objects=[lamp.name],profile='game')
(record/'lamp_qa_after.json').write_text(json.dumps(report,indent=2))
if not report['pass']:raise RuntimeError(str(report['errors']))
bpy.ops.object.select_all(action='DESELECT')
for ob in [lamp,proxy]:ob.hide_set(False);ob.select_set(True)
bpy.context.view_layer.objects.active=lamp
bpy.ops.export_scene.fbx(filepath=str(folder/'SM_EscapeSea_StreetLamp.fbx'),use_selection=True,
    object_types={'MESH'},axis_forward='-Y',axis_up='Z',apply_scale_options='FBX_SCALE_UNITS',
    mesh_smooth_type='FACE',use_triangles=True,bake_anim=False)
bpy.ops.wm.save_as_mainfile(filepath=str(folder/'StreetLighting_Reviewed.blend'))
print('LAMP_FIXED_AND_SAVED',report['warnings'])

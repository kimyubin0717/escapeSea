"""Bounded local separation of overlapping surfaces, using the QA detector itself."""
import bpy
import bmesh
import inspect
import json
from pathlib import Path
from mathutils import Vector
import qa_check
import sys
sys.path.insert(0,str(Path.home()/'OneDrive/문서/Unreal Projects/mama/Tools/Presentation'))
from model_mesh_utils import orient_outward,anchor_small_gaps

ob=bpy.context.active_object
assert ob and ob.type=='MESH'
source=inspect.getsource(qa_check.run).replace('zf = _describe(zf_pairs)',
    'global detail_zf\n    detail_zf=[(list(tris[i]),list(tris[j]),list(tri_meta[i][2])) for i,j in sorted(zf_pairs)]\n    zf = _describe(zf_pairs)')
namespace=dict(qa_check.__dict__)
exec(source,namespace)
initial=[v.co.copy() for v in ob.data.vertices]
rounds=[]
for iteration in range(3):
    report=namespace['run'](objects=[ob.name],max_tris=200000)
    pairs=namespace.get('detail_zf',[])
    rounds.append(len(pairs))
    if not pairs:break
    offsets={}
    for a,b,normal in pairs:
        n=ob.matrix_world.to_3x3().inverted()@Vector(normal)
        n.normalize()
        ac=sum((ob.data.vertices[i].co for i in a),Vector())/3
        bc=sum((ob.data.vertices[i].co for i in b),Vector())/3
        distance=(bc-ac).dot(n)
        for i in b:
            change=n*(.0025-distance)
            if i not in offsets or change.length>offsets[i].length:offsets[i]=change
    for i,delta in offsets.items():
        candidate=ob.data.vertices[i].co+delta
        assert (candidate-initial[i]).length<.015,'Local separation exceeded 15mm'
        ob.data.vertices[i].co=candidate
    ob.data.update()
    bm=bmesh.new();bm.from_mesh(ob.data)
    orient_outward(bm)
    bm.to_mesh(ob.data);bm.free();ob.data.update()
report=namespace['run'](objects=[ob.name],max_tris=200000)
anchors=anchor_small_gaps(ob,report)
if anchors:report=namespace['run'](objects=[ob.name],max_tris=200000)
record=Path.home()/'SeaQA20261127/ModelFixes'
report['separation_rounds']=rounds
report['anchors']=anchors
report['max_vertex_displacement']=max((v.co-initial[i]).length for i,v in enumerate(ob.data.vertices))
(record/(ob.name+'_separation.json')).write_text(json.dumps(report,indent=2))
print(json.dumps({'rounds':rounds,'max_move_m':report['max_vertex_displacement'],'errors':report['errors'][:12],'warnings':report['warnings'][:5]}))

import bmesh
from collections import defaultdict
from mathutils import Vector
from mathutils.bvhtree import BVHTree
import qa_check

def orient_outward(bm):
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    bm.verts.ensure_lookup_table();bm.verts.index_update()
    islands=qa_check._islands(bm)
    closed=defaultdict(lambda:True)
    for edge in bm.edges:
        if len(edge.link_faces)!=2:closed[islands[edge.verts[0].index]]=False
    tri=bm.copy();bmesh.ops.triangulate(tri,faces=list(tri.faces))
    volume=defaultdict(float);origins={}
    for vertex in bm.verts:origins.setdefault(islands[vertex.index],vertex.co.copy())
    for face in tri.faces:
        key=islands[face.verts[0].index];origin=origins[key]
        a,b,c=[v.co-origin for v in face.verts]
        volume[key]+=a.dot(b.cross(c))/6
    tri.free()
    flipped={key for key,v in volume.items() if closed[key] and v < -1e-9}
    for face in bm.faces:
        if islands[face.verts[0].index] in flipped:face.normal_flip()
    return len(flipped)

def anchor_small_gaps(body,report,max_gap=.01,use_any_surface=False):
    bm=bmesh.new();bm.from_mesh(body.data);bm.verts.ensure_lookup_table()
    islands=qa_check._islands(bm);groups=defaultdict(list)
    for vertex in bm.verts:groups[islands[vertex.index]].append(vertex.index)
    main=max(groups,key=lambda k:len(groups[k]))
    coords=[v.co.copy() for v in bm.verts]
    bvh=BVHTree.FromPolygons(coords,[[v.index for v in f.verts] for f in bm.faces if islands[f.verts[0].index]==main])
    changes=[]
    for issue in report['floating']:
        candidates=[]
        for key,indices in groups.items():
            if len(indices)!=issue['island_verts']:continue
            lo=Vector(tuple(min(coords[i][a] for i in indices) for a in range(3)))
            hi=Vector(tuple(max(coords[i][a] for i in indices) for a in range(3)))
            candidates.append(((Vector(issue['center'])-(lo+hi)/2).length,key))
        if not candidates:continue
        key=min(candidates)[1]
        if use_any_surface:
            bvh=BVHTree.FromPolygons(coords,[[v.index for v in f.verts] for f in bm.faces if islands[f.verts[0].index]!=key])
        distance,index,point=min((bvh.find_nearest(coords[i])[3],i,bvh.find_nearest(coords[i])[0]) for i in groups[key])
        if distance>max_gap:continue
        delta=point-coords[index]
        if delta.length:delta+=delta.normalized()*.0005
        for i in groups[key]:body.data.vertices[i].co+=delta
        changes.append({'island':key,'move_m':delta.length})
    bm.free();body.data.update()
    return changes

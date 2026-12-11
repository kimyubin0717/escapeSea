import bpy, bmesh, json, sys
from collections import Counter

def run(**kw):
    ob = next(o for o in bpy.data.objects if o.type == "MESH")
    bm = bmesh.new(); bm.from_mesh(ob.data); bm.faces.ensure_lookup_table()
    seen, islands = set(), []
    for f in bm.faces:
        if f.index in seen: continue
        stack, isl = [f], []
        seen.add(f.index)
        while stack:
            c = stack.pop(); isl.append(c)
            for e in c.edges:
                for n in e.link_faces:
                    if n.index not in seen: seen.add(n.index); stack.append(n)
        vs = {v for q in isl for v in q.verts}
        xs = [v.co.x for v in vs]; ys = [v.co.y for v in vs]; zs = [v.co.z for v in vs]
        mats = Counter(ob.data.materials[q.material_index].name for q in isl)
        islands.append(dict(faces=len(isl), x=[round(min(xs), 2), round(max(xs), 2)], y=[round(min(ys), 2), round(max(ys), 2)], z=[round(min(zs), 2), round(max(zs), 2)], mats=dict(mats.most_common(3))))
    rear = [i for i in islands if i["x"][0] < -3.3]
    return dict(obj=ob.name, islands=len(islands), rear=rear)

if __name__ == "__main__":
    print("@@JSON@@" + json.dumps(run(), ensure_ascii=False))

import bpy, json, sys
from collections import Counter

def run(**kw):
    out = {"file": bpy.data.filepath, "objects": []}
    for ob in bpy.data.objects:
        row = {"name": ob.name, "type": ob.type, "dims": [round(v, 2) for v in ob.dimensions], "loc": [round(v, 2) for v in ob.location]}
        if ob.type == "MESH":
            me = ob.data
            row["mesh"] = me.name
            row["polys"] = len(me.polygons)
            mats = Counter(me.materials[p.material_index].name if me.materials and me.materials[p.material_index] else "-" for p in me.polygons)
            row["mats"] = dict(mats)
        out["objects"].append(row)
    return out

if __name__ == "__main__":
    print("@@JSON@@" + json.dumps(run(), ensure_ascii=False))

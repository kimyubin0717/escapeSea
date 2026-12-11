"""두 FBX의 메시 구성(면/삼각형/스무딩/커스텀 법선/UV/재질)을 비교한다(Blender 헤드리스)."""
import bpy, json, sys

def info(path):
    before = set(bpy.data.objects)
    assert bpy.ops.import_scene.fbx(filepath=path) == {"FINISHED"}
    rows = []
    for o in bpy.data.objects:
        if o in before or o.type != "MESH": continue
        me = o.data
        rows.append(dict(name=o.name, polys=len(me.polygons), tris=sum(len(p.vertices) - 2 for p in me.polygons),
                         quads=sum(len(p.vertices) == 4 for p in me.polygons), smooth=sum(p.use_smooth for p in me.polygons),
                         custom_normals=me.has_custom_normals, uvs=[u.name for u in me.uv_layers], mats=len(me.materials),
                         sharp_edges=sum(1 for e in me.edges if e.use_edge_sharp)))
    for o in [o for o in bpy.data.objects if o not in before]: bpy.data.objects.remove(o, do_unlink=True)
    return rows

if __name__ == "__main__":
    a = sys.argv[sys.argv.index("--") + 1:]
    print("@@JSON@@" + json.dumps({p: info(p) for p in a}))

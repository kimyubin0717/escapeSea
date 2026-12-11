"""기존 FBX와 같은 축·스케일로 다시 출력되는지 비교한다(Blender 헤드리스, 읽기 전용 비교)."""
import bpy, json, sys, tempfile
from pathlib import Path

def bounds(objs):
    pts = [o.matrix_world @ v.co for o in objs if o.type == "MESH" for v in o.data.vertices]
    return [[round(min(p[i] for p in pts), 3) for i in range(3)], [round(max(p[i] for p in pts), 3) for i in range(3)]]

def load(path):
    before = set(bpy.data.objects)
    assert bpy.ops.import_scene.fbx(filepath=str(path)) == {"FINISHED"}
    new = [o for o in bpy.data.objects if o not in before]
    info = dict(bounds=bounds(new), meshes=[(o.name, o.data.name) for o in new if o.type == "MESH"],
                empties=sorted(o.name for o in new if o.type == "EMPTY")[:4], scale=[list(map(lambda x: round(x, 4), o.scale)) for o in new if o.type == "MESH"])
    for o in new: bpy.data.objects.remove(o, do_unlink=True)
    return info

def run(old, presets):
    src = [o for o in bpy.data.objects]
    out = dict(blend=bounds(src), old=load(old), presets={})
    for name, kw in presets.items():
        tmp = Path(tempfile.gettempdir()) / f"rt_{name}.fbx"
        for o in bpy.data.objects: o.select_set(o in src)
        assert bpy.ops.export_scene.fbx(filepath=str(tmp), use_selection=True, bake_anim=False, **kw) == {"FINISHED"}
        out["presets"][name] = load(tmp)
    return out

if __name__ == "__main__":
    old = sys.argv[sys.argv.index("--") + 1]
    presets = {
        "default": dict(),
        "units": dict(apply_scale_options="FBX_SCALE_UNITS", mesh_smooth_type="FACE"),
        "units_unit": dict(apply_unit_scale=True, apply_scale_options="FBX_SCALE_UNITS", mesh_smooth_type="FACE"),
        "yz_units": dict(axis_forward="-Y", axis_up="Z", apply_scale_options="FBX_SCALE_UNITS", mesh_smooth_type="FACE"),
    }
    print("@@JSON@@" + json.dumps(run(old, presets), ensure_ascii=False))

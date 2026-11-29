"""잠수부 메시·스켈레톤을 cm 실값 FBX(Source/SourceArt/IntegratedCity/Player/SK_Diver.fbx, bake_cm_fbx_blender.py 결과)로 같은 경로에 재임포트.
예전 SK_Diver_Reviewed.fbx는 Armature 배율 100 + 미터 뼈라 스켈레톤 root 배율이 100이었다(수영 클립을 cm로 바꾸자 100배로 보임).
이후 repair_ground_actions.py → fix_ground_pickup.py로 서기·줍기 클립을 새 단위로 다시 만든다.
"""
from pathlib import Path
import unreal as u
lib = u.EditorAssetLibrary
u.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.FBX 0')
project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
path = '/Game/IntegratedCity/Player/Meshes/SK_Diver'
mesh = lib.load_asset(path); skel = mesh.get_editor_property('skeleton'); materials = mesh.get_editor_property('materials')
physics = mesh.get_editor_property('physics_asset')
d = mesh.get_editor_property('asset_import_data')
for k, v in [('convert_scene', True), ('convert_scene_unit', True), ('import_uniform_scale', 1.0)]: d.set_editor_property(k, v)
o = u.FbxImportUI(); o.automated_import_should_detect_type = False
o.mesh_type_to_import = u.FBXImportType.FBXIT_SKELETAL_MESH; o.import_as_skeletal = True; o.import_mesh = True
o.import_animations = False; o.import_materials = False; o.import_textures = False; o.create_physics_asset = False; o.skeleton = skel
s = o.skeletal_mesh_import_data
for k, v in [('convert_scene', True), ('convert_scene_unit', True), ('import_uniform_scale', 1.0), ('update_skeleton_reference_pose', True)]: s.set_editor_property(k, v)
t = u.AssetImportTask(); t.filename = str(project / 'Source/SourceArt/IntegratedCity/Player/SK_Diver.fbx')
t.destination_path = path.rsplit('/', 1)[0]; t.destination_name = 'SK_Diver'
t.automated = True; t.replace_existing = True; t.replace_existing_settings = True; t.options = o; t.factory = u.FbxFactory(); t.save = False
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
mesh = lib.load_asset(path)
assert mesh.get_editor_property('skeleton') == skel
mesh.set_editor_property('materials', materials); mesh.set_editor_property('physics_asset', physics)
P = u.AnimPoseExtensions; ref = P.get_reference_pose(skel)
root = P.get_bone_pose(ref, 'root', u.AnimPoseSpaces.LOCAL); pelvis = P.get_bone_pose(ref, 'pelvis', u.AnimPoseSpaces.LOCAL)
u.log('DIVER_MESH_CM extent=%s root_scale=%s pelvis_local=%s pelvis_world=%s' % (mesh.get_bounds().box_extent, root.scale3d, pelvis.translation, P.get_bone_pose(ref, 'pelvis', u.AnimPoseSpaces.WORLD).translation))
assert abs(root.scale3d.x - 1) < 1e-3, 'root scale still not 1'
assert lib.save_loaded_asset(mesh, False) and lib.save_loaded_asset(skel, False)
u.log('DIVER_MESH_CM_DONE')

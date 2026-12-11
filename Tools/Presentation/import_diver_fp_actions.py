"""Import the articulated first-person mesh and its own animation set."""
from pathlib import Path

import unreal as u


project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
src = project / 'Source/SourceArt/IntegratedCity/Player/Actions/FirstPerson'
dest = '/Game/IntegratedCity/Player/FirstPerson/Articulated'
lib = u.EditorAssetLibrary
assets = u.AssetToolsHelpers.get_asset_tools()
u.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.FBX 0')


def import_task(path, options):
    task = u.AssetImportTask()
    task.filename = str(path)
    task.destination_path = dest
    task.destination_name = path.stem
    task.automated = True
    task.replace_existing = True
    task.replace_existing_settings = True
    task.options = options
    task.factory = u.FbxFactory()
    return task


def options(kind):
    data = u.FbxImportUI()
    data.automated_import_should_detect_type = False
    data.mesh_type_to_import = kind
    data.import_as_skeletal = True
    data.import_materials = False
    data.import_textures = False
    data.create_physics_asset = False
    return data


mesh_path = f'{dest}/SK_Diver_FP'
mesh_options = options(u.FBXImportType.FBXIT_SKELETAL_MESH)
mesh_options.import_mesh = True
mesh_options.import_animations = False
if lib.does_asset_exist(mesh_path):
    mesh_options.skeleton = u.load_asset(mesh_path).get_editor_property('skeleton')
mesh_settings = mesh_options.skeletal_mesh_import_data
for key,value in (('convert_scene',True),('convert_scene_unit',True),('import_uniform_scale',1.0),
                  ('update_skeleton_reference_pose',True),('normal_import_method',u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)):
    mesh_settings.set_editor_property(key,value)
assets.import_asset_tasks([import_task(src/'SK_Diver_FP.fbx',mesh_options)])
mesh = u.load_asset(mesh_path)
assert isinstance(mesh,u.SkeletalMesh)
skeleton = mesh.get_editor_property('skeleton')
approved = u.load_asset('/Game/IntegratedCity/Player/Meshes/SK_Diver')
assert skeleton and skeleton != approved.get_editor_property('skeleton')

pose = u.AnimPoseExtensions
ref = pose.get_reference_pose(skeleton)
original = pose.get_reference_pose(approved.get_editor_property('skeleton'))
for name in ('root','head','upperarm_l','hand_l','hand_r'):
    actual = pose.get_bone_pose(ref,name,u.AnimPoseSpaces.WORLD)
    expected = pose.get_bone_pose(original,name,u.AnimPoseSpaces.WORLD)
    assert (actual.translation-expected.translation).length()<1.0, (name,actual.translation,expected.translation)
root = pose.get_bone_pose(ref,'root',u.AnimPoseSpaces.LOCAL)
assert 'pickup_grip_l' in [str(name) for name in pose.get_bone_names(ref)]


def glove_material(name,color,roughness):
    path = f'{dest}/{name}'
    if lib.does_asset_exist(path):
        return u.load_asset(path)
    material = assets.create_asset(name,dest,u.Material,u.MaterialFactoryNew())
    editor = u.MaterialEditingLibrary
    tint = editor.create_material_expression(material,u.MaterialExpressionConstant3Vector,-300,0)
    tint.set_editor_property('constant',u.LinearColor(*color,1))
    matte = editor.create_material_expression(material,u.MaterialExpressionConstant,-300,175)
    matte.set_editor_property('r',roughness)
    editor.connect_material_property(tint,'',u.MaterialProperty.MP_BASE_COLOR)
    editor.connect_material_property(matte,'',u.MaterialProperty.MP_ROUGHNESS)
    editor.recompile_material(material)
    assert lib.save_loaded_asset(material,False)
    return material


palette = {
    'M_FP_Neoprene': ((.032,.039,.046),.77),
    'M_FP_PalmRubber': ((.014,.018,.023),.89),
    'M_FP_GloveTrim': ((.055,.064,.071),.65),
}
materials = mesh.get_editor_property('materials')
wetsuit = approved.get_editor_property('materials')[0].get_editor_property('material_interface')
used = set()
for slot in materials:
    name = str(slot.get_editor_property('imported_material_slot_name'))
    found = next((key for key in palette if name.startswith(key)),None)
    used.add(found)
    slot.set_editor_property('material_interface',glove_material(found,*palette[found]) if found else wetsuit)
assert used == {None,*palette}, [m.get_editor_property('imported_material_slot_name') for m in materials]
mesh.set_editor_property('materials',materials)
assert lib.save_loaded_asset(mesh,False) and lib.save_loaded_asset(skeleton,False)

tasks = []
for fbx in sorted(src.glob('FP_*.fbx')):
    o = options(u.FBXImportType.FBXIT_ANIMATION)
    o.import_mesh = False
    o.import_animations = True
    o.skeleton = skeleton
    settings = o.anim_sequence_import_data
    for key,value in [('convert_scene',True),('convert_scene_unit',True),('import_uniform_scale',100.0),
                      ('animation_length',u.FBXAnimationLengthImportType.FBXALIT_EXPORTED_TIME),('remove_redundant_keys',False)]:
        settings.set_editor_property(key,value)
    tasks.append(import_task(fbx,o))
assert len(tasks)==7
assets.import_asset_tasks(tasks)
made = []
for task in tasks:
    name = Path(task.filename).stem
    animation = u.load_asset(f'{dest}/{name}')
    assert isinstance(animation,u.AnimSequence) and animation.get_editor_property('skeleton')==skeleton
    controller = animation.get_editor_property('controller')
    count = animation.get_editor_property('number_of_sampled_keys')
    controller.open_bracket('FP root to reference',False)
    assert controller.set_bone_track_keys('root',[root.translation]*count,[root.rotation]*count,[root.scale3d]*count,False)
    controller.close_bracket(False)
    sample = pose.get_anim_pose_at_time(animation,.5,u.AnimPoseEvaluationOptions())
    bones = {str(bone) for bone in pose.get_bone_names(sample)}
    for side in ('l','r'):
        assert {f'{digit}_{index:02d}_{side}' for digit in ('thumb','index','middle','ring','pinky') for index in range(1,4)} <= bones
        wrist = pose.get_bone_pose(sample,f'hand_{side}',u.AnimPoseSpaces.WORLD).translation
        assert 85<wrist.z<180, (name,side,wrist)
    assert lib.save_loaded_asset(animation,False)
    made.append(f'{name}:{animation.get_play_length():.2f}s')
u.log('FP_IMPORT_CHECK PASS ' + ' '.join(made))

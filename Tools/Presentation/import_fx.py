from pathlib import Path
import unreal as u

project=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
lib=u.EditorAssetLibrary;tools=u.AssetToolsHelpers.get_asset_tools();root='/Game/IntegratedCity/Effects'
u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0')
for name in ['SM_FX_Glint','SM_FX_GroundHalo']:
    options=u.FbxImportUI();options.automated_import_should_detect_type=False
    options.mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH
    options.import_materials=False;options.import_textures=False
    options.static_mesh_import_data.combine_meshes=True
    options.static_mesh_import_data.convert_scene_unit=True
    options.static_mesh_import_data.auto_generate_collision=False
    options.static_mesh_import_data.generate_lightmap_u_vs=False
    task=u.AssetImportTask();task.filename=str(project/'Source/SourceArt/IntegratedCity/Effects'/(name+'.fbx'))
    task.destination_path=root;task.automated=True;task.replace_existing=True;task.save=True
    task.options=options;task.factory=u.FbxFactory();tools.import_asset_tasks([task])
def node(mat,cls,**values):
    result=u.MaterialEditingLibrary.create_material_expression(mat,cls)
    for k,v in values.items():result.set_editor_property(k,v)
    return result
def wire(a,b,input_name,output=''):u.MaterialEditingLibrary.connect_material_expressions(a,output,b,input_name)
def output(a,mat,prop):u.MaterialEditingLibrary.connect_material_property(a,'',prop)
for name,bubble in [('M_FXHalo',False),('M_FXGlint',False),('M_FXBubble',True)]:
    path=root+'/'+name
    mat=lib.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset(name,root,u.Material,u.MaterialFactoryNew())
    u.MaterialEditingLibrary.delete_all_material_expressions(mat)
    mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT if bubble else u.BlendMode.BLEND_ADDITIVE)
    mat.set_editor_property('two_sided',not bubble)
    tint=node(mat,u.MaterialExpressionVectorParameter,parameter_name='Tint',default_value=u.LinearColor(.18,.65,.45,1))
    alpha=node(mat,u.MaterialExpressionScalarParameter,parameter_name='Alpha',default_value=.35 if name=='M_FXHalo' else 1.)
    strength=node(mat,u.MaterialExpressionScalarParameter,parameter_name='Strength',default_value=.25 if name=='M_FXHalo' else .7)
    glow=node(mat,u.MaterialExpressionMultiply);wire(tint,glow,'A');wire(strength,glow,'B')
    output(glow,mat,u.MaterialProperty.MP_EMISSIVE_COLOR)
    opacity=node(mat,u.MaterialExpressionMultiply,const_b=.5);wire(alpha,opacity,'A')
    if bubble:
        fresnel=node(mat,u.MaterialExpressionFresnel,exponent=4.,base_reflect_fraction=.02)
        edge=node(mat,u.MaterialExpressionMultiply,const_b=.35);wire(fresnel,edge,'A')
        opacity=node(mat,u.MaterialExpressionAdd,const_b=.025);wire(edge,opacity,'A')
        strength.set_editor_property('default_value',.12)
    output(opacity,mat,u.MaterialProperty.MP_OPACITY)
    u.MaterialEditingLibrary.recompile_material(mat)
    if not lib.save_loaded_asset(mat,False):raise RuntimeError('Could not save '+path)
for name,material in [('SM_FX_Glint','M_FXGlint'),('SM_FX_GroundHalo','M_FXHalo')]:
    mesh=lib.load_asset(root+'/'+name);mesh.set_material(0,lib.load_asset(root+'/'+material))
    if not lib.save_loaded_asset(mesh,False):raise RuntimeError('Could not save '+name)
u.log('ESCAPESEA_FX_IMPORTED')

"""Apply only Escape Sea presentation, material and audio changes to existing assets."""
from pathlib import Path
import hashlib
import json
import math
import shutil
import unreal as u

project=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
record=Path.home()/'SeaPresentation20261127'
record.mkdir(exist_ok=True)
lib=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
level='/Game/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2'
changed=[]
def backup(path,extension='.uasset'):
    package=str(path).split('.')[0]
    relative=Path(package.removeprefix('/Game/')+extension)
    original=project/'Content'/relative
    target=record/'Before/Content'/relative
    if original.exists() and not target.exists():
        target.parent.mkdir(parents=True,exist_ok=True)
        shutil.copy2(original,target)
    changed.append(package)
def save(asset):
    if not lib.save_loaded_asset(asset,False):
        raise RuntimeError('Asset could not be saved: '+asset.get_path_name())
def material(path):
    backup(path)
    asset=lib.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset(path.rsplit('/',1)[1],path.rsplit('/',1)[0],u.Material,u.MaterialFactoryNew())
    u.MaterialEditingLibrary.delete_all_material_expressions(asset)
    return asset
def expression(mat,cls,**values):
    node=u.MaterialEditingLibrary.create_material_expression(mat,cls)
    for name,value in values.items():node.set_editor_property(name,value)
    return node
def connect(node,output,mat,prop):u.MaterialEditingLibrary.connect_material_property(node,output,prop)
def solid(path,color,metallic=0,roughness=.6,emission=0):
    mat=material(path)
    node=expression(mat,u.MaterialExpressionConstant3Vector,constant=u.LinearColor(*color))
    connect(node,'',mat,u.MaterialProperty.MP_BASE_COLOR)
    for prop,value in [(u.MaterialProperty.MP_METALLIC,metallic),(u.MaterialProperty.MP_ROUGHNESS,roughness)]:
        connect(expression(mat,u.MaterialExpressionConstant,r=value),'',mat,prop)
    if emission:
        glow=expression(mat,u.MaterialExpressionMultiply)
        glow.set_editor_property('const_b',emission)
        u.MaterialEditingLibrary.connect_material_expressions(node,'',glow,'A')
        connect(glow,'',mat,u.MaterialProperty.MP_EMISSIVE_COLOR)
    u.MaterialEditingLibrary.recompile_material(mat);save(mat)
    return mat

if '-presentationsceneonly' not in u.SystemLibrary.get_command_line().lower():
    # Repair both existing mesh/material paths; no skeletal geometry or asset identifiers change.
    textures={}
    for suffix in ['BaseColor','Normal','Roughness','Emissive']:
        tex=lib.load_asset('/Game/IntegratedCity/Player/Textures/T_Diver_'+suffix)
        backup(tex.get_path_name())
        tex.set_editor_property('srgb',suffix in ['BaseColor','Emissive'])
        if suffix=='Normal':tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_NORMALMAP)
        save(tex);textures[suffix]=tex
    for folder in ['/Game/IntegratedCity/Player','/Game/IntegratedCity/Player/Meshes']:
        mat=material(folder+'/M_Diver')
        u.MaterialEditingLibrary.set_material_usage(mat,u.MaterialUsage.MATUSAGE_SKELETAL_MESH)
        for suffix,prop in [('BaseColor',u.MaterialProperty.MP_BASE_COLOR),('Normal',u.MaterialProperty.MP_NORMAL),('Roughness',u.MaterialProperty.MP_ROUGHNESS),('Emissive',u.MaterialProperty.MP_EMISSIVE_COLOR)]:
            sample=expression(mat,u.MaterialExpressionTextureSample,texture=textures[suffix])
            sample.set_editor_property('sampler_type',u.MaterialSamplerType.SAMPLERTYPE_NORMAL if suffix=='Normal' else u.MaterialSamplerType.SAMPLERTYPE_COLOR if suffix in ['BaseColor','Emissive'] else u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
            if suffix=='Emissive':
                gain=expression(mat,u.MaterialExpressionMultiply,const_b=.18)
                u.MaterialEditingLibrary.connect_material_expressions(sample,'RGB',gain,'A');sample=gain
            connect(sample,'',mat,prop)
        connect(expression(mat,u.MaterialExpressionConstant,r=.25),'',mat,u.MaterialProperty.MP_SPECULAR)
        u.MaterialEditingLibrary.recompile_material(mat);save(mat)
        mesh=lib.load_asset(folder+'/SK_Diver');backup(mesh.get_path_name())
        slots=mesh.get_editor_property('materials')
        for i,slot in enumerate(slots):
            slot.set_editor_property('material_interface',mat)
            slots[i]=slot
        mesh.set_editor_property('materials',slots);save(mesh)

    # Keep source references for the already imported latest monster rigs inside the project.
    rigs=[]
    download=Path.home()/'Downloads/UnderwaterHideSeek_Assets'
    for species in ['DeepSeaEel','GiantIsopod','Gigantura','Kraken','BobbitWorm']:
        local=project/'Source/SourceArt/IntegratedCity/Monsters'/species
        local.mkdir(exist_ok=True)
        fbx=local/('SK_'+species+'.fbx')
        if not fbx.exists():shutil.copy2(download/fbx.name,fbx)
        blend=local/(species+'.blend')
        if not blend.exists() and (download/'Source'/blend.name).exists():shutil.copy2(download/'Source'/blend.name,blend)
        mesh=lib.load_asset('/Game/IntegratedCity/Monsters/'+species+'/SK_'+species)
        backup(mesh.get_path_name())
        mesh.get_editor_property('asset_import_data').scripted_add_filename(str(fbx),0,'');save(mesh)
        rigs.append({'species':species,'source':str(fbx),'sha256':hashlib.sha256(fbx.read_bytes()).hexdigest()})

    # Import only the new lamp and sound effects.
    u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0')
    lamp_source=project/'Source/SourceArt/IntegratedCity/StreetLighting/SM_EscapeSea_StreetLamp.fbx'
    options=u.FbxImportUI();options.automated_import_should_detect_type=False
    options.mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH
    options.import_materials=False;options.import_textures=False
    options.static_mesh_import_data.combine_meshes=True
    options.static_mesh_import_data.convert_scene_unit=True
    options.static_mesh_import_data.auto_generate_collision=False
    options.static_mesh_import_data.generate_lightmap_u_vs=False
    task=u.AssetImportTask();task.filename=str(lamp_source)
    task.destination_path='/Game/IntegratedCity/Presentation';task.destination_name='SM_EscapeSea_StreetLamp'
    task.automated=True;task.replace_existing=True;task.replace_existing_settings=True
    task.options=options;task.factory=u.FbxFactory();task.save=True
    tools.import_asset_tasks([task])
    lamp=lib.load_asset('/Game/IntegratedCity/Presentation/SM_EscapeSea_StreetLamp')
    palette=json.loads(lamp_source.with_name('palette.json').read_text())
    for i,slot in enumerate(lamp.get_editor_property('static_materials')):
        name=str(slot.get_editor_property('imported_material_slot_name'))
        data=palette[name]
        mat=solid('/Game/IntegratedCity/Presentation/'+name,data['color'],data['metallic'],data['roughness'],.35 if 'Lens' in name else 0)
        lamp.set_material(i,mat)
    save(lamp)
    audio=project/'Content/Audio/EscapeSea'
    cues=json.loads((audio/'cues.json').read_text(encoding='utf8'))
    for cue in cues:
        task=u.AssetImportTask();task.filename=str(audio/cue['file'])
        task.destination_path='/Game/Audio/EscapeSea/SFX';task.destination_name=cue['name']
        task.automated=True;task.replace_existing=True;task.save=True;task.factory=u.SoundFactory()
        tools.import_asset_tasks([task])

else:
    lamp_source=project/'Source/SourceArt/IntegratedCity/StreetLighting/SM_EscapeSea_StreetLamp.fbx'
    lamp=lib.load_asset('/Game/IntegratedCity/Presentation/SM_EscapeSea_StreetLamp')
    rigs=[]
    cues=json.loads((project/'Content/Audio/EscapeSea/cues.json').read_text(encoding='utf8'))

# A faint disc and three small glints replace broad point lights at interaction sites.
for name,spark in [('M_InteractionGround',False),('M_InteractionSpark',True)]:
    mat=material('/Game/IntegratedCity/Presentation/'+name)
    mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property('blend_mode',u.BlendMode.BLEND_ADDITIVE)
    mat.set_editor_property('two_sided',True)
    uv=expression(mat,u.MaterialExpressionTextureCoordinate)
    time=expression(mat,u.MaterialExpressionTime)
    code='float pulse=0.55+0.45*pow(sin(T*1.3)*0.5+0.5,3);'
    code+=('return pulse*0.5;' if spark else 'float r=length(UV-0.5)*2; return pow(saturate(1-r),3)*pulse*0.15;')
    node=expression(mat,u.MaterialExpressionCustom,code=code,output_type=u.CustomMaterialOutputType.CMOT_FLOAT1)
    inputs=[]
    for input_name,source in [('UV',uv),('T',time)]:
        item=u.CustomInput();item.set_editor_property('input_name',input_name);inputs.append(item)
    node.set_editor_property('inputs',inputs)
    u.MaterialEditingLibrary.connect_material_expressions(uv,'',node,'UV')
    u.MaterialEditingLibrary.connect_material_expressions(time,'',node,'T')
    color=expression(mat,u.MaterialExpressionConstant3Vector,constant=u.LinearColor(.2,.65,.48,1))
    multiply=expression(mat,u.MaterialExpressionMultiply)
    u.MaterialEditingLibrary.connect_material_expressions(color,'',multiply,'A')
    u.MaterialEditingLibrary.connect_material_expressions(node,'',multiply,'B')
    connect(multiply,'',mat,u.MaterialProperty.MP_EMISSIVE_COLOR)
    connect(node,'',mat,u.MaterialProperty.MP_OPACITY)
    u.MaterialEditingLibrary.recompile_material(mat);save(mat)

backup(level,'.umap')
editor=u.get_editor_subsystem(u.LevelEditorSubsystem)
editor.load_level(level)
actors=u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
actor_system=u.get_editor_subsystem(u.EditorActorSubsystem)
roads=[];disabled=[];sun=[]
for a in actors:
    label=a.get_actor_label()
    if label.startswith(('Pod_','Light_Pod_','Streetlamp_')):
        a.set_actor_hidden_in_game(True)
        for mesh in a.get_components_by_class(u.StaticMeshComponent):mesh.set_editor_property('visible',False)
        for light in a.get_components_by_class(u.LightComponent):light.set_editor_property('intensity',0.0)
        disabled.append(label)
        a.tags=list(a.tags)+[u.Name('EscapeSeaDisabledDecor')]
    for light in a.get_components_by_class(u.DirectionalLightComponent):
        a.set_actor_rotation(u.Rotator(pitch=-90,yaw=0,roll=0),False)
        light.set_editor_property('cast_shadows',False)
        sun.append(label)
    for mesh in a.get_components_by_class(u.StaticMeshComponent):
        if not mesh.static_mesh:continue
        name=mesh.static_mesh.get_name().lower()
        if any(word in (label+' '+name).lower() for word in ['building','facade','tower','sm_block','bank','market','warehouse','upperstorey','lobby']):
            mesh.set_editor_property('cast_shadow',False)
        if 'streetgrid' in name or 'streetmarkings' in name:
            mesh.set_editor_property('lighting_channels',u.LightingChannels(channel0=True,channel1=True,channel2=False))
            roads.append(a.get_actor_label())

# Read actual asphalt spans from the authored source, then put lamps 35cm outside its edge.
faces=json.loads((record/'road_faces.json').read_text())
spans=[]
for x0,x1,y0,y1,z in faces:
    if z<.04:continue
    dx,dy=x1-x0,y1-y0
    if max(dx,dy)<25 or min(dx,dy)<5:continue
    # FBX/Unreal keeps X, negates Y for this project's city export.
    spans.append((x0*100,x1*100,-y1*100,-y0*100))
placements=[]
for x0,x1,y0,y1 in spans:
    vertical=(y1-y0)>(x1-x0)
    lo,hi=(y0,y1) if vertical else (x0,x1)
    count=max(1,int((hi-lo)/3000))
    for j in range(count):
        along=lo+(j+.5)*(hi-lo)/count
        side=-1 if j%2==0 else 1
        x,y=(x0-35 if side<0 else x1+35,along) if vertical else (along,y0-35 if side<0 else y1+35)
        if abs(x)>23200 or abs(y)>23200:continue
        if any((x-p[0])**2+(y-p[1])**2<1600**2 for p in placements):continue
        direction=(1 if side<0 else -1,0) if vertical else (0,1 if side<0 else -1)
        placements.append((x,y,*direction))

lamp_bounds=lamp.get_bounds()
base_yaw=math.degrees(math.atan2(lamp_bounds.origin.y,lamp_bounds.origin.x))
scale=1.55
placed=[]
for index,(x,y,dx,dy) in enumerate(placements):
    label=f'ES_RoadLamp_{index:03}'
    # This script is repeatable without touching manually authored unrelated actors.
    previous=next((a for a in actors if a.get_actor_label()==label),None)
    a=previous or actor_system.spawn_actor_from_class(u.StaticMeshActor,u.Vector(x,y,0))
    a.set_actor_label(label);a.set_folder_path('19_EscapeSea_RoadLighting')
    a.tags=[u.Name('EscapeSeaRoadLamp')]
    part=a.static_mesh_component;part.set_static_mesh(lamp)
    part.set_editor_property('cast_shadow',False)
    part.set_editor_property('ld_max_draw_distance',6000.0)
    a.set_actor_scale3d(u.Vector(scale,scale,scale))
    yaw=math.degrees(math.atan2(dy,dx))-base_yaw
    a.set_actor_rotation(u.Rotator(pitch=0,yaw=yaw,roll=0),False)
    ground=5.0
    a.set_actor_location(u.Vector(x,y,ground),False,False)
    light_label=label+'_Light'
    old=next((a for a in actors if a.get_actor_label()==light_label),None)
    light=old or actor_system.spawn_actor_from_class(u.SpotLight,u.Vector(x+dx*121,y+dy*121,ground+314*scale))
    light.set_actor_label(light_label);light.set_folder_path('19_EscapeSea_RoadLighting')
    light.tags=[u.Name('EscapeSeaRoadLight')]
    light.set_actor_location(u.Vector(x+dx*121,y+dy*121,ground+314*scale),False,False)
    light.set_actor_rotation(u.Rotator(pitch=-70,yaw=math.degrees(math.atan2(dy,dx)),roll=0),False)
    c=light.get_component_by_class(u.SpotLightComponent)
    c.set_mobility(u.ComponentMobility.MOVABLE)
    c.set_editor_property('intensity_units',u.LightUnits.LUMENS)
    c.set_editor_property('intensity',550.0)
    c.set_editor_property('attenuation_radius',1100.0)
    c.set_editor_property('inner_cone_angle',12.0)
    c.set_editor_property('outer_cone_angle',23.0)
    c.set_editor_property('cast_shadows',False)
    c.set_editor_property('volumetric_scattering_intensity',0.0)
    c.set_editor_property('max_draw_distance',3000.0)
    c.set_editor_property('max_distance_fade_range',500.0)
    c.set_editor_property('light_color',u.Color(183,213,205,255))
    c.set_editor_property('lighting_channels',u.LightingChannels(channel0=False,channel1=True,channel2=False))
    placed.append({'label':label,'position':[x,y,ground],'direction':[dx,dy]})
editor.save_current_level()
report={'changed':changed,'disabled_decor':disabled,'vertical_suns':sun,'road_receivers':roads,'lamps':placed,'rigs':rigs,'sounds':[c['name'] for c in cues]}
(record/'applied.json').write_text(json.dumps(report,indent=2),encoding='utf8')
u.log('PRESENTATION_APPLIED '+str(len(placed))+' lamps')
u.SystemLibrary.quit_editor()

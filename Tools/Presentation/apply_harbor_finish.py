"""Import and place only the harbor/interior additions. Does not launch any QA."""
from pathlib import Path
import json,shutil,unreal as u

project=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
record=Path.home()/'SeaHarbor20261127';record.mkdir(exist_ok=True)
src=project/'Source/SourceArt/IntegratedCity/RepairBay'
dest='/Game/IntegratedCity/RepairBay';lib=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools();actors=u.get_editor_subsystem(u.EditorActorSubsystem)
u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0')
def save(asset):
    if not lib.save_loaded_asset(asset,False):raise RuntimeError('Save failed: '+asset.get_path_name())
def import_file(file,name,folder,options=None,factory=None):
    task=u.AssetImportTask();task.filename=str(file);task.destination_path=folder;task.destination_name=name
    task.automated=True;task.replace_existing=True;task.replace_existing_settings=True;task.save=True
    if options:task.options=options
    if factory:task.factory=factory
    tools.import_asset_tasks([task])
    return task.get_objects()
palette=json.loads((src/'palette.json').read_text())
mats={}
for name,data in palette.items():
    assetname=name.replace('.','_')
    path=dest+'/Materials/'+assetname
    mat=lib.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset(assetname,dest+'/Materials',u.Material,u.MaterialFactoryNew())
    u.MaterialEditingLibrary.delete_all_material_expressions(mat)
    for prop,value in [(u.MaterialProperty.MP_METALLIC,data['metallic']),(u.MaterialProperty.MP_ROUGHNESS,data['roughness'])]:
        n=u.MaterialEditingLibrary.create_material_expression(mat,u.MaterialExpressionConstant);n.r=value
        u.MaterialEditingLibrary.connect_material_property(n,'',prop)
    n=u.MaterialEditingLibrary.create_material_expression(mat,u.MaterialExpressionConstant3Vector);n.constant=u.LinearColor(*data['color'])
    u.MaterialEditingLibrary.connect_material_property(n,'',u.MaterialProperty.MP_BASE_COLOR)
    u.MaterialEditingLibrary.set_material_usage(mat,u.MaterialUsage.MATUSAGE_SKELETAL_MESH)
    u.MaterialEditingLibrary.recompile_material(mat);save(mat);mats[name]=mat
meshes={}
for name in json.loads((src/'repair_bay.json').read_text())['assets']+['SK_KrakenGrip']:
    skeletal=name.startswith('SK_')
    opt=u.FbxImportUI();opt.automated_import_should_detect_type=False
    opt.mesh_type_to_import=u.FBXImportType.FBXIT_SKELETAL_MESH if skeletal else u.FBXImportType.FBXIT_STATIC_MESH
    opt.import_as_skeletal=skeletal;opt.import_mesh=True;opt.import_animations=False;opt.import_materials=False;opt.import_textures=False
    data=opt.skeletal_mesh_import_data if skeletal else opt.static_mesh_import_data
    data.convert_scene_unit=True
    if skeletal:data.set_editor_property('import_morph_targets',True)
    else:
        data.combine_meshes=True;data.auto_generate_collision=False;data.generate_lightmap_u_vs=False
    objects=[lib.load_asset(dest+'/'+name)] if lib.does_asset_exist(dest+'/'+name) else import_file(src/(name+'.fbx'),name,dest,opt,u.FbxFactory())
    mesh=next((x for x in objects if isinstance(x,u.SkeletalMesh if skeletal else u.StaticMesh)),None)
    if mesh is None:raise RuntimeError('Import failed: '+name)
    slots=mesh.get_editor_property('materials' if skeletal else 'static_materials')
    for i,slot in enumerate(slots):
        slotname=str(slot.get_editor_property('imported_material_slot_name'))
        mat=mats.get(slotname)
        if mat:
            if skeletal:slot.material_interface=mat;slots[i]=slot
            else:mesh.set_material(i,mat)
    if skeletal:mesh.set_editor_property('materials',slots)
    else:
        body=mesh.get_editor_property('body_setup')
        if body:body.set_editor_property('collision_trace_flag',u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    save(mesh);meshes[name]=mesh
for name in ['DV_StandIdle','DV_GroundPickup']:
    opt=u.FbxImportUI();opt.automated_import_should_detect_type=False;opt.mesh_type_to_import=u.FBXImportType.FBXIT_ANIMATION
    opt.import_as_skeletal=True;opt.import_mesh=False;opt.import_animations=True;opt.import_materials=False;opt.import_textures=False
    opt.skeleton=lib.load_asset('/Game/IntegratedCity/Player/Meshes/SK_Diver_Skeleton')
    opt.anim_sequence_import_data.convert_scene_unit=True
    result=import_file(project/'Source/SourceArt/IntegratedCity/Player/Actions'/(name+'.fbx'),name,'/Game/IntegratedCity/Player/Actions',opt,u.FbxFactory())
    anim=next((x for x in result if isinstance(x,u.AnimSequence)),None)
    if anim is None:raise RuntimeError('Animation import failed: '+name)
    target='/Game/IntegratedCity/Player/Actions/'+name
    if anim.get_path_name().split('.')[0]!=target:
        if not lib.rename_asset(anim.get_path_name(),target):raise RuntimeError('Could not name action '+name)
        anim=lib.load_asset(target)
    anim.set_editor_property('force_root_lock',True);anim.set_editor_property('root_motion_root_lock',u.RootMotionRootLock.REF_POSE);save(anim)
for cue in ['emergency_alarm','hull_strain','steering_turn','tentacle_release','departure_engine','emergency_voice']:
    import_file(project/'Content/Audio/EscapeSea/Source'/(cue+'.wav'),cue,'/Game/Audio/EscapeSea/SFX',factory=u.SoundFactory())
level='/Game/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2'
original=project/'Content'/(level.removeprefix('/Game/')+'.umap')
backup=record/'BeforeHarbor.umap'
if not backup.exists():shutil.copy2(original,backup)
u.get_editor_subsystem(u.LevelEditorSubsystem).load_level(level)
allactors=list(actors.get_all_level_actors())
bad={14,15,20,31,34,35,45,47,51,66,81,84,87,88,89}
for a in allactors:
    label=a.get_actor_label()
    if a.actor_has_tag('EscapeSeaHarborFinish') or any(label==f'ES_RoadLamp_{i:03d}' or label==f'ES_RoadLamp_{i:03d}_Light' for i in bad):actors.destroy_actor(a)
origin=u.Vector(-1220,19410,4)
def spawn(name,mesh,loc,rotation=0,tags=(),solid=True,movable=False,scale=None):
    a=actors.spawn_actor_from_class(u.StaticMeshActor,u.Vector(*loc),u.Rotator(0,rotation,0));a.set_actor_label(name)
    a.set_folder_path('EscapeSea/RepairBay' if name.startswith('ES_Bay') else 'EscapeSea/InteriorDressing')
    a.tags=[u.Name('EscapeSeaHarborFinish')]+[u.Name(t) for t in tags]
    c=a.static_mesh_component;c.set_mobility(u.ComponentMobility.MOVABLE if movable else u.ComponentMobility.STATIC)
    c.set_static_mesh(mesh);c.set_cast_shadow(False);c.set_collision_enabled(u.CollisionEnabled.QUERY_AND_PHYSICS if solid else u.CollisionEnabled.NO_COLLISION)
    if scale:a.set_actor_scale3d(u.Vector(*scale))
    return a
def bay(name,x=0,y=0,z=0,rotation=0,**kw):return spawn('ES_Bay_'+name,meshes['SM_RepairBay_'+name],(origin.x+x,origin.y+y,origin.z+z),rotation,**kw)
bay('Deck');bay('Gantry',solid=False)
bay('Walls',tags=['AbyssInteriorWall','AbyssInterior_RepairBay'])
bay('Roof',tags=['AbyssInteriorRoof','AbyssInterior_RepairBay'])
bay('BayDoor',0,-1175,790,tags=['EscapeSeaBayDoor','AbyssInteriorWall','AbyssInterior_RepairBay'],movable=True)
for suffix,x,y,rot in [('Left',-850,-1000,0),('Right',850,-1000,180)]:
    spawn('ES_Bay_Gate_'+suffix,meshes['SM_RepairBay_GateArm'],(origin.x+x,origin.y+y,origin.z+270),rot,['EscapeSeaBayGate'],movable=True,solid=False)
for idx,(mesh,x,y,rot) in enumerate([('Workbench',-800,-300,90),('TankRack',800,400,-90),('Crate',-800,400,0),('Crate',-800,550,15),('WorkLight',720,-900,0)]):
    spawn('ES_Bay_Prop_'+str(idx),meshes['SM_RepairBay_'+mesh],(origin.x+x,origin.y+y,origin.z+14),rot,solid=True)
for i,(x,y,z) in enumerate([(-780,-200,600),(780,300,600),(920,-720,270)]):
    a=actors.spawn_actor_from_class(u.PointLight,u.Vector(origin.x+x,origin.y+y,origin.z+z));a.set_actor_label('ES_Bay_Light_'+str(i));a.tags=[u.Name('EscapeSeaHarborFinish')]
    c=a.point_light_component;c.set_mobility(u.ComponentMobility.MOVABLE);c.set_intensity(650);c.set_attenuation_radius(950);c.set_cast_shadows(False);c.set_light_color(u.LinearColor(.6,.8,.85))
scene=json.loads((record/'scene.json').read_text())
for room in scene['rooms']:
    tags=[t for t in room['tags'] if t.startswith('AbyssInterior_')]
    if not tags or 'AbyssInterior_SeaCave' in tags:continue
    c=room['center'];e=room['extent'];floor=4
    # Existing cache anchors carry each building's actual floor elevation.
    caches=[a for a in room['matching'] if any(t in a['tags'] for t in ['AbyssCacheCrate','AbyssCacheSafe'])]
    if caches:floor=caches[0]['location'][2]
    elif room['matching']:
        floors=[a for a in room['matching'] if 'floor' in a['label'].lower()]
        if floors:floor=min(a['center'][2]+a['extent'][2] for a in floors)
    angle=room['yaw']
    # Side/back walls only; preserve the center and the authored entrance.
    for idx,(kind,dx,dy,rot) in enumerate([('Workbench',-.65*e[0],.6*e[1],90),('TankRack',.65*e[0],.65*e[1],-90),('Crate',-.65*e[0],.15*e[1],0)]):
        spawn('ES_Room_'+tags[0]+'_'+str(idx),meshes['SM_RepairBay_'+kind],(c[0]+dx,c[1]+dy,floor+2),rot,solid=True)
    if not caches:
        closed=lib.load_asset('/Game/Models/AbyssalCity/Interiors/SM_CityMarketCrateClosed')
        opened=lib.load_asset('/Game/Models/AbyssalCity/Interiors/SM_CityMarketCrateOpen')
        # Some installs use the shorter source names.
        if not closed or not opened:
            candidates=scene['interior_meshes']
            closed=next((lib.load_asset(p) for p in candidates if 'CrateClosed' in p),None)
            opened=next((lib.load_asset(p) for p in candidates if 'CrateOpen' in p),None)
        if not closed or not opened:raise RuntimeError('Existing loot crate models missing')
        pos=(c[0],c[1]+.5*e[1],floor)
        spawn('ZZ_ES_PortAuth_Cache',closed,pos,tags=tags+['AbyssCacheCrate','AbyssNewCache'])
        spawn('ZZ_ES_PortAuth_Opened',opened,pos,tags=tags+['AbyssCacheOpened'],solid=False)
if not u.get_editor_subsystem(u.LevelEditorSubsystem).save_current_level():raise RuntimeError('Map save failed')
(record/'applied.json').write_text(json.dumps({'status':'applied, verification deferred by user','assets':list(meshes),'removed_lamp_pairs':sorted(bad)},indent=2))
u.log('HARBOR_FINISH_APPLIED');u.SystemLibrary.quit_editor()

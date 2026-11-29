import json
from pathlib import Path
import unreal as u

record=Path.home()/'SeaHarbor20261127';record.mkdir(exist_ok=True)
u.get_editor_subsystem(u.LevelEditorSubsystem).load_level('/Game/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2')
actors=u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
def vector(v):return [v.x,v.y,v.z]
def row(a):
    c,e=a.get_actor_bounds(False)
    return {'name':a.get_name(),'label':a.get_actor_label(),'tags':[str(t) for t in a.tags],'location':vector(a.get_actor_location()),'center':vector(c),'extent':vector(e),'yaw':a.get_actor_rotation().yaw}
rooms=[];buildings=[];lamps=[];harbor=[]
for a in actors:
    tags=[str(t) for t in a.tags]
    if a.actor_has_tag('AbyssInteriorRoof'):
        room=row(a);room['matching']=[row(b) for b in actors if b!=a and any(t.startswith('AbyssInterior_') and b.actor_has_tag(t) for t in tags)]
        rooms.append(room)
    mesh=a.get_component_by_class(u.StaticMeshComponent)
    if mesh and mesh.static_mesh:
        name=(a.get_actor_label()+' '+mesh.static_mesh.get_name()).lower();c,e=a.get_actor_bounds(False)
        if any(k in name for k in ['building','facade','sm_block','upperstorey','lobby','warehouse','citybank','citymarket']) and e.z>100 and min(e.x,e.y)>100:
            buildings.append(row(a))
    if a.actor_has_tag('EscapeSeaRoadLamp'):lamps.append(row(a))
    if any(t in tags for t in ['AbyssMk2Hull','AbyssMk2Cabin','AbyssPlayerSpawn']) or 'Mk2' in a.get_actor_label():harbor.append(row(a))
assets=[]
for p in u.EditorAssetLibrary.list_assets('/Game/Models/AbyssalCity/Interiors',True):
    d=u.EditorAssetLibrary.find_asset_data(p)
    if str(d.asset_class_path.asset_name)=='StaticMesh':assets.append(str(p))
report={'rooms':rooms,'buildings':buildings,'lamps':lamps,'harbor':harbor,'interior_meshes':assets}
(record/'scene.json').write_text(json.dumps(report,indent=2),encoding='utf8')
u.log('HARBOR_SCENE_AUDIT '+json.dumps({'rooms':len(rooms),'buildings':len(buildings),'lamps':len(lamps),'harbor':harbor,'assets':assets}))
u.SystemLibrary.quit_editor()

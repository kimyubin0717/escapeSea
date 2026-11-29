"""Read the affected presentation assets and authored map before changing them."""
import json
from pathlib import Path
import unreal as u

record=Path.home()/'SeaPresentation20261127'
record.mkdir(exist_ok=True)
lib=u.EditorAssetLibrary
level='/Game/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2'
u.get_editor_subsystem(u.LevelEditorSubsystem).load_level(level)
actors=u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
def xyz(v):return [v.x,v.y,v.z]
report={'actors':[],'characters':[],'materials':[]}
for a in actors:
    label=a.get_actor_label()
    c=a.get_component_by_class(u.StaticMeshComponent)
    sk=a.get_component_by_class(u.SkeletalMeshComponent)
    light=a.get_component_by_class(u.LightComponent)
    name=c.static_mesh.get_name() if c and c.static_mesh else ''
    if light or sk or any(s in (label+' '+name).lower() for s in ['pod_cyber','street','road','neon_road','building','lamp']):
        center,extent=a.get_actor_bounds(False)
        d={'label':label,'tags':[str(t) for t in a.tags],'location':xyz(a.get_actor_location()),'center':xyz(center),'extent':xyz(extent)}
        if c and c.static_mesh:d.update(mesh=c.static_mesh.get_path_name(),materials=[str(m.get_path_name()) if m else None for m in c.get_materials()])
        if sk and sk.skeletal_mesh_asset:d.update(skeletal_mesh=sk.skeletal_mesh_asset.get_path_name(),animation=str(sk.get_editor_property('animation_data')))
        if light:d.update(light=light.get_class().get_name(),intensity=light.get_editor_property('intensity'),rotation=str(a.get_actor_rotation()))
        report['actors'].append(d)
for folder in ['/Game/IntegratedCity/Player','/Game/IntegratedCity/Monsters']:
    for path in lib.list_assets(folder,True):
        data=lib.find_asset_data(path)
        cls=str(data.asset_class_path.asset_name)
        if cls not in ['SkeletalMesh','AnimSequence','Material']:continue
        asset=lib.load_asset(path)
        d={'path':str(path),'class':cls}
        if cls=='SkeletalMesh':
            imp=asset.get_editor_property('asset_import_data')
            d.update(source=imp.get_first_filename() if imp else '',materials=[str(s.material_interface.get_path_name()) if s.material_interface else None for s in asset.get_editor_property('materials')])
        if cls=='Material':d['textures']=[t.get_path_name() for t in u.MaterialEditingLibrary.get_used_textures(asset)]
        report['characters'].append(d)
(record/'scene_before.json').write_text(json.dumps(report,indent=2),encoding='utf8')
u.log('PRESENTATION_INVENTORY_DONE')
u.SystemLibrary.quit_editor()

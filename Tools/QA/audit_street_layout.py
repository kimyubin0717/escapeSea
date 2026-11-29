"""Read current saved actor geometry, tags and paired lights; change nothing."""
import json
from pathlib import Path
import unreal as u

level = '/Game/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2'
assert u.get_editor_subsystem(u.LevelEditorSubsystem).load_level(level)
actors = u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
after = '-abysslayoutafter' in u.SystemLibrary.get_command_line().lower()
record = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir())) / 'Automation/Review/StreetLayout'
record.mkdir(parents=True, exist_ok=True)

def vector(v):
    return [v.x, v.y, v.z]

rows = []
for actor in actors:
    meshes = actor.get_components_by_class(u.StaticMeshComponent)
    lights = actor.get_components_by_class(u.LightComponent)
    if not meshes and not lights and not actor.tags:
        continue
    center, extent = actor.get_actor_bounds(False)
    row = dict(name=actor.get_name(), label=actor.get_actor_label(), tags=list(map(str, actor.tags)),
               location=vector(actor.get_actor_location()), center=vector(center), extent=vector(extent),
               scale=vector(actor.get_actor_scale3d()), yaw=actor.get_actor_rotation().yaw,
               forward=vector(actor.get_actor_forward_vector()), meshes=[], lights=[])
    for component in meshes:
        mesh = component.static_mesh
        if not mesh:
            continue
        bounds = mesh.get_bounds()
        row['meshes'].append(dict(asset=mesh.get_path_name(), center=vector(bounds.origin),
                                  extent=vector(bounds.box_extent), visible=component.is_visible(),
                                  collision=str(component.get_collision_enabled()),
                                  sources=list(mesh.get_editor_property('asset_import_data').extract_filenames())
                                  if mesh.get_editor_property('asset_import_data') else []))
    for light in lights:
        row['lights'].append(dict(visible=light.is_visible(), intensity=light.get_editor_property('intensity'),
                                  location=vector(light.get_world_location()),
                                  color=str(light.get_editor_property('light_color')),
                                  radius=light.get_editor_property('attenuation_radius') if isinstance(light,u.LocalLightComponent) else None,
                                  intensity_units=str(light.get_editor_property('intensity_units')) if isinstance(light,u.LocalLightComponent) else None))
    rows.append(row)
assert rows and any('EscapeSeaRoadLamp' in r['tags'] for r in rows)
(record / ('scene-after.json' if after else 'scene-before.json')).write_text(json.dumps(rows, ensure_ascii=False, indent=2), encoding='utf-8')
if after:
    import shutil
    applied = json.loads((record / 'applied.json').read_text(encoding='utf-8'))
    plan = json.loads((record / 'lamp-plan.json').read_text())
    by_label = {r['label']: r for r in rows}
    def rectangle(row):
        x,y = row['center'][:2]; a,b = row['extent'][:2]
        return x-a,x+a,y-b,y+b
    def overlaps(a,b):
        return a[1]+24>b[0] and a[0]-24<b[1] and a[3]+24>b[2] and a[2]-24<b[3]
    lamps = [r for r in rows if 'EscapeSeaRoadLamp' in r['tags']]
    assert len(lamps)==75
    assert not any(overlaps(rectangle(l),road) for l in lamps for road in plan['road_spans'])
    assert not any(overlaps(rectangle(l),rectangle(by_label['ES_Bay_Walls'])) for l in lamps)
    for change in applied['changes']:
        row = by_label[change['label']]
        assert max(abs(a-b) for a,b in zip(row['location'],change['after_location']))<.02, change['label']
        assert max(abs(a-b) for a,b in zip(row['scale'],change['after_scale']))<.002, change['label']
    before = json.loads((record / 'scene-before.json').read_text(encoding='utf-8'))
    sites = [r for r in before if any(t.startswith(('AbyssSite_','AbyssSiteOrder_','AbyssCacheId_')) for t in r['tags'])]
    for row in sites:
        assert by_label[row['label']]['tags']==row['tags']
        assert max(abs(a-b) for a,b in zip(by_label[row['label']]['location'],row['location']))<.01
    joins = []
    for roof in rows:
        if 'AbyssInteriorRoof' not in roof['tags'] or 'AbyssInterior_SeaCave' in roof['tags']:
            continue
        room_tags = [t for t in roof['tags'] if t.startswith('AbyssInterior_')]
        walls = [r for r in rows if 'AbyssInteriorWall' in r['tags'] and any(t in r['tags'] for t in room_tags)]
        if not walls:
            continue
        if roof['meshes'][0]['asset'].split('/')[-1].startswith(('SM_CityMarketRoof.','SM_CityBankRoof.')):
            underside = roof['location'][2]+331.9*roof['scale'][2]
        else:
            underside = roof['center'][2]-roof['extent'][2]
        wall_top = max(r['center'][2]+r['extent'][2] for r in walls)
        gap = underside-wall_top
        assert gap<2, (roof['label'],gap)
        joins.append(dict(roof=roof['label'],wall_to_roof_gap_cm=gap))
    assert len(joins)==22
    (record / 'verified.json').write_text(json.dumps(dict(lamp_intrusions=0,lamps=75,rooms=joins,
        saved_site_markers_unchanged=len(sites),saved_changes_checked=len(applied['changes'])),ensure_ascii=False,indent=2),encoding='utf-8')
    views=record/'Views'
    if views.exists() and not (record/'BeforeViews').exists():shutil.copytree(views,record/'BeforeViews')
    u.log('LAYOUT_CHECK PASS reloaded lamps=75 roof-wall joins=22 saved site markers=%d' % len(sites))
u.log('LAYOUT_CHECK PASS actor inventory %d' % len(rows))

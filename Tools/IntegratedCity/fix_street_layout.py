"""Adjust only existing lamp, lobby joins, one overlapping barricade and repair-bay actors."""
import json
import math
import shutil
from pathlib import Path
import unreal as u

project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
folder = project / 'Saved/Automation/Review/StreetLayout'
assert not (folder / 'applied.json').exists(), 'Already applied; verify the saved map instead of repeating scaling'
level = '/Game/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2'
editor = u.get_editor_subsystem(u.LevelEditorSubsystem)
assert editor.load_level(level)
actors = u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
by_label = {a.get_actor_label(): a for a in actors}
plan = json.loads((folder / 'lamp-plan.json').read_text())
assert not plan['failures'] and len(plan['plans']) == 75
source = project / 'Content' / (level.removeprefix('/Game/') + '.umap')
backup = folder / 'Before' / source.relative_to(project)
backup.parent.mkdir(parents=True, exist_ok=True)
if not backup.exists():
    shutil.copy2(source, backup)
changes = []

def vec(v):
    return [v.x, v.y, v.z]

def change(actor, location, scale=None):
    before = dict(label=actor.get_actor_label(), location=vec(actor.get_actor_location()), scale=vec(actor.get_actor_scale3d()))
    assert actor.set_actor_location(u.Vector(*location), False, False)
    if scale is not None:
        actor.set_actor_scale3d(u.Vector(*scale))
    before['after_location'] = vec(actor.get_actor_location())
    before['after_scale'] = vec(actor.get_actor_scale3d())
    changes.append(before)

# The roof's first box ends at 350cm; 420cm is rooftop decoration, not the supporting slab.
joins = []
for roof in actors:
    if not roof.actor_has_tag('AbyssInteriorRoof'):
        continue
    tags = [str(t) for t in roof.tags if str(t).startswith('AbyssInterior_Lobby_')]
    for tag in tags:
        upper = next(a for a in actors if a.actor_has_tag(tag) and a.actor_has_tag('AbyssUpperStorey'))
        mesh = upper.get_component_by_class(u.StaticMeshComponent).static_mesh
        bounds = mesh.get_bounds()
        base = (bounds.origin.z-bounds.box_extent.z)*upper.get_actor_scale3d().z
        roof_top = roof.get_actor_location().z+350*roof.get_actor_scale3d().z
        old = upper.get_actor_location()
        # Embed the bottom by 1cm so numerical precision cannot leave a daylight crack.
        change(upper, [old.x, old.y, roof_top-base-1])
        joins.append(dict(label=upper.get_actor_label(), previous_gap_cm=old.z+base-roof_top,
                          remaining_gap_cm=upper.get_actor_location().z+base-roof_top))
assert len(joins) == 16 and all(abs(j['remaining_gap_cm']+1) < .01 for j in joins)

# Enlarge toward the west, keeping the eastern approach and service/save IDs fixed.
for actor in actors:
    name = actor.get_actor_label()
    if not name.startswith('ES_Bay_'):
        continue
    pos, scale = actor.get_actor_location(), actor.get_actor_scale3d()
    location = [-1520+(pos.x+1220)*1.3, 19410+(pos.y-19410)*1.1, pos.z]
    structural = name in ('ES_Bay_Deck','ES_Bay_Walls','ES_Bay_Roof','ES_Bay_Gantry','ES_Bay_BayDoor','ES_Bay_Gate_Left','ES_Bay_Gate_Right')
    if structural:
        angle = math.radians(actor.get_actor_rotation().yaw)
        rx, ry = abs(math.cos(angle))*1.3+abs(math.sin(angle))*1.1, abs(math.sin(angle))*1.3+abs(math.cos(angle))*1.1
        scale = [scale.x*rx, scale.y*ry, scale.z]
        if name == 'ES_Bay_Walls':
            scale[1] = -abs(scale[1])
    else:
        scale = None
    if name == 'ES_Bay_Prop_4':
        location = [-420,17800,18]
    if name == 'ES_Bay_Light_2':
        location = [-420,17800,280]
        for light in actor.get_components_by_class(u.LightComponent):
            light.set_light_color(u.LinearColor(1,.82,.63,1))
    change(actor, location, scale)

# Preserve each light's authored direction and keep the complete lamp outside asphalt.
for item in plan['plans']:
    lamp, light = by_label[item['label']], by_label[item['light']]
    change(lamp, item['location'])
    old = light.get_actor_location()
    change(light, [old.x+item['delta'][0], old.y+item['delta'][1], old.z])

def rectangle(actor, delta=(0,0)):
    c,e = actor.get_actor_bounds(False)
    return c.x-e.x+delta[0], c.x+e.x+delta[0], c.y-e.y+delta[1], c.y+e.y+delta[1]

def overlap(a,b,margin=0):
    return a[1]+margin>b[0] and a[0]-margin<b[1] and a[3]+margin>b[2] and a[2]-margin<b[3]

# Move the assembled barricade as a group; do not pull apart its intentional rubble pieces.
group = [a for a in actors if a.get_actor_label().startswith('Barricade_OuterSW_1_')]
buildings = [a for a in actors if (c:=a.get_component_by_class(u.StaticMeshComponent)) and c.static_mesh
             and c.static_mesh.get_name().startswith('SM_Block_')]
candidates = []
for distance in range(500,3501,250):
    for dx,dy in ((0,distance),(-distance,0),(distance,0),(0,-distance)):
        if not any(overlap(rectangle(a,(dx,dy)),rectangle(b),50) for a in group for b in buildings):
            candidates.append((distance,dx,dy))
assert candidates, 'No safe separation for overlapping barricade'
_, dx, dy = min(candidates)
for actor in group:
    old = actor.get_actor_location()
    change(actor,[old.x+dx,old.y+dy,old.z])

lamps = [a for a in actors if a.actor_has_tag('EscapeSeaRoadLamp')]
intrusions = [a.get_actor_label() for a in lamps if any(overlap(rectangle(a),road,24) for road in plan['road_spans'])]
assert not intrusions, intrusions
assert editor.save_current_level()
report = dict(changes=changes, joins=joins, lamp_intrusions=intrusions,
              berth_size_multiplier=[1.3,1.1], barricade_shift=[dx,dy], saved_map=level)
(folder / 'applied.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
u.log('LAYOUT_CHECK PASS saved targeted map changes=%d joins=%d lamps=%d' % (len(changes),len(joins),len(lamps)))

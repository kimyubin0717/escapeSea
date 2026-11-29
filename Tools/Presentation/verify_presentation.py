"""Final read-only checks of the saved presentation assets and map."""
from pathlib import Path
import json
import math
import unreal as u

project=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
record=Path.home()/'SeaPresentation20261127'
lib=u.EditorAssetLibrary
checks=[]
def check(ok,name):checks.append({'pass':bool(ok),'name':name})
for folder in ['/Game/IntegratedCity/Player','/Game/IntegratedCity/Player/Meshes']:
    mesh=lib.load_asset(folder+'/SK_Diver')
    materials=[slot.material_interface for slot in mesh.get_editor_property('materials')]
    check(all(materials),folder+' material slots')
    mat=lib.load_asset(folder+'/M_Diver')
    properties=[u.MaterialProperty.MP_BASE_COLOR,u.MaterialProperty.MP_NORMAL,u.MaterialProperty.MP_ROUGHNESS,u.MaterialProperty.MP_EMISSIVE_COLOR]
    # NullRHI has no compiled texture usage cache; inspect saved graph connections directly.
    check(all(u.MaterialEditingLibrary.get_material_property_input_node(mat,p) is not None for p in properties),folder+' texture graph wiring')

u.get_editor_subsystem(u.LevelEditorSubsystem).load_level('/Game/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2')
actors=u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
lamps=[]
for a in actors:
    if a.actor_has_tag('EscapeSeaRoadLight'):
        c=a.get_component_by_class(u.SpotLightComponent)
        channels=c.get_editor_property('lighting_channels')
        check(channels.channel1 and not channels.channel0,a.get_actor_label()+' road-only lighting channel')
        check(a.get_actor_rotation().pitch < -60 and not c.get_editor_property('cast_shadows'),a.get_actor_label()+' downlight')
        check(c.get_editor_property('intensity')<=650,a.get_actor_label()+' controlled brightness')
        direction=a.get_actor_forward_vector();p=a.get_actor_location()
        at=p+direction*((p.z-5)/-direction.z)
        lamps.append({'label':a.get_actor_label(),'beam_center':[at.x,at.y,5]})
    if a.get_component_by_class(u.DirectionalLightComponent):
        c=a.get_component_by_class(u.DirectionalLightComponent)
        check(abs(a.get_actor_rotation().pitch+90)<.01 and not c.get_editor_property('cast_shadows'),'Vertical sun without building shadows')
    if a.actor_has_tag('EscapeSeaDisabledDecor'):
        c=a.get_component_by_class(u.LightComponent)
        if c:check(c.get_editor_property('intensity')==0,a.get_actor_label()+' disabled decor light')
check(len(lamps)>20,'Roadside light coverage')
for cue in json.loads((project/'Content/Audio/EscapeSea/cues.json').read_text(encoding='utf8')):
    check(lib.does_asset_exist('/Game/Audio/EscapeSea/SFX/'+cue['name']),'Imported sound '+cue['name'])
for path in ['/Game/IntegratedCity/Presentation/M_InteractionGround','/Game/IntegratedCity/Presentation/M_InteractionSpark']:
    check(lib.does_asset_exist(path),'Interaction effect '+path)
result={'pass':all(c['pass'] for c in checks),'checks':checks,'lamps':lamps}
(record/'assets_verified.json').write_text(json.dumps(result,indent=2),encoding='utf8')
u.log('PRESENTATION_ASSETS '+json.dumps({'pass':result['pass'],'checks':len(checks),'lamps':len(lamps)}))
u.SystemLibrary.quit_editor()

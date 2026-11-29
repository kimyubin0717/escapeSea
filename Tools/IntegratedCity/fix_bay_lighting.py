"""Retune only the measured bay lights; retain legacy actors reversibly with no light contribution."""
import hashlib
import json
import shutil
from datetime import datetime
from pathlib import Path
import unreal as u

level='/Game/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2'
editor=u.get_editor_subsystem(u.LevelEditorSubsystem)
assert editor.load_level(level)
project=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
folder=project/'Saved/Automation/Review/BayLighting'
folder.mkdir(parents=True,exist_ok=True)
verify='-abyssbaylightverify' in u.SystemLibrary.get_command_line().lower()
targets={'ES_Bay_Light_0':(90.,700.),'ES_Bay_Light_1':(90.,700.),'ES_Bay_Light_2':(45.,450.),
         'Comp_Harbor_Light':(0.,1000.),'Light_Escape_Beacon':(0.,1000.)}
actors={a.get_actor_label():a for a in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()}
assert set(targets)<=set(actors)
changes=[]
if not verify:
    assert not (folder/'applied.json').exists(),'Already applied; verify instead'
    current=project/'Content'/(level.removeprefix('/Game/')+'.umap')
    backup=folder/('Before_'+datetime.now().strftime('%Y%m%d_%H%M%S'))/current.name
    backup.parent.mkdir()
    shutil.copy2(current,backup)
    assert hashlib.sha256(current.read_bytes()).digest()==hashlib.sha256(backup.read_bytes()).digest()
for label,(intensity,radius) in targets.items():
    actor=actors[label]
    lights=actor.get_components_by_class(u.PointLightComponent)
    assert len(lights)==1 and not actor.get_components_by_class(u.StaticMeshComponent),label
    light=lights[0]
    if verify:
        assert abs(light.get_editor_property('intensity')-intensity)<.01,label
        assert abs(light.get_editor_property('attenuation_radius')-radius)<.01,label
        assert light.is_visible()==bool(intensity),label
    else:
        changes.append(dict(label=label,before_intensity=light.get_editor_property('intensity'),
                            before_radius=light.get_editor_property('attenuation_radius'),before_visible=light.is_visible(),
                            after_intensity=intensity,after_radius=radius))
        light.set_intensity(intensity)
        light.set_editor_property('attenuation_radius',radius)
        light.set_visibility(bool(intensity))
if not verify:
    assert editor.save_current_level()
    (folder/'applied.json').write_text(json.dumps(dict(backup=str(backup),changes=changes),indent=2),encoding='utf-8')
u.log('BAY_LIGHT_CHECK PASS '+('reloaded' if verify else 'saved')+' bay lights=3 legacy disabled=2; actors retained')

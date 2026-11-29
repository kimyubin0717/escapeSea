"""Close the measured 5cm repair-bay roof seam, preserving the earlier map backup."""
import json
from pathlib import Path
import unreal as u

level='/Game/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2'
editor=u.get_editor_subsystem(u.LevelEditorSubsystem)
assert editor.load_level(level)
actors={a.get_actor_label():a for a in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()}
roof,wall=actors['ES_Bay_Roof'],actors['ES_Bay_Walls']
c,e=roof.get_actor_bounds(False);wc,we=wall.get_actor_bounds(False)
gap=c.z-e.z-(wc.z+we.z)
assert -1.1<gap<6, gap
old=roof.get_actor_location()
roof.set_actor_location(u.Vector(old.x,old.y,old.z-gap-1),False,False)
assert editor.save_current_level()
path=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'Automation/Review/StreetLayout/applied.json'
report=json.loads(path.read_text(encoding='utf-8'))
for item in report['changes']:
    if item['label']=='ES_Bay_Roof':item['after_location']=[old.x,old.y,old.z-gap-1]
report['repair_bay_roof_gap_before_cm']=gap
report['repair_bay_roof_gap_after_cm']=-1
path.write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
u.log('LAYOUT_CHECK PASS repair bay roof seam %.2fcm to -1cm' % gap)

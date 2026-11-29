# [AI: ChatGPT] 시작 - 잠수부 동작 원인 진단
import json
from pathlib import Path
import unreal as u

report=[]
for name in ['DV_StandIdle','DV_GroundPickup']:
    anim=u.load_asset('/Game/IntegratedCity/Player/Actions/'+name)
    rows=[]
    for bone in ['upperarm_l','lowerarm_l','spine_01','pelvis','thigh_l']:
        poses=[u.AnimationLibrary.get_bone_pose_for_time(anim,bone,t,False) for t in [0.,.5,1.]]
        rows.append({'bone':bone,'poses':[str(p) for p in poses]})
    report.append({'asset':name,'poses':rows,'controller':str(anim.get_editor_property('controller'))})
path=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'Automation/Review/ground-actions.json'
path.write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
u.log('GROUND_ACTION_INSPECTION_COMPLETE')
bay=[]
for name in ['Walls','BayDoor']:
    mesh=u.load_asset('/Game/IntegratedCity/RepairBay/SM_RepairBay_'+name)
    bay.append({'mesh':name,'bounds':str(mesh.get_bounding_box()),'collision':str(mesh.get_editor_property('body_setup').get_editor_property('collision_trace_flag'))})
(path.parent/'bay-collision.json').write_text(json.dumps(bay,indent=2),encoding='utf-8')
# [AI] 끝

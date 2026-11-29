# [AI: ChatGPT] 시작 - 정비소 실제 출입구 진단
import json
from pathlib import Path
import unreal as u
u.get_editor_subsystem(u.LevelEditorSubsystem).load_level('/Game/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2')
world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
rows=[]
for label,a,b in [('east_south',(-150,18700,74),(-350,18700,74)),('east_north',(-150,20120,74),(-350,20120,74)),
                  ('west_south',(-2300,18700,74),(-2100,18700,74)),('west_north',(-2300,20120,74),(-2100,20120,74)),
                  ('south',(-1220,18100,74),(-1220,18400,74)),('north',(-1220,20700,74),(-1220,20400,74))]:
    result=u.SystemLibrary.sphere_trace_single(world,u.Vector(*a),u.Vector(*b),36,u.TraceTypeQuery.TRACE_TYPE_QUERY1,False,[],u.DrawDebugTrace.NONE,True)
    rows.append({'probe':label,'result':str(result)})
path=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'Automation/Review/bay-doors.json'
path.write_text(json.dumps(rows,indent=2),encoding='utf-8')
u.log('BAY_DOOR_INSPECTION_COMPLETE')
# [AI] 끝

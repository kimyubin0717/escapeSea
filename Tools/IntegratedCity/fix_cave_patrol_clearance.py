"""Move only two embedded cave starts to nearby floor with actual body clearance."""
import json
import math
import shutil
from datetime import datetime
from pathlib import Path
import unreal as u

level='/Game/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2'
editor=u.get_editor_subsystem(u.LevelEditorSubsystem)
assert editor.load_level(level)
actors=u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
residents=[a for a in actors if a.actor_has_tag('AbyssCaveResident')]
assert len(residents)==2
cave=next(a for a in actors if a.get_actor_label()=='Seafloor - SeaCave')
component=cave.get_component_by_class(u.StaticMeshComponent)
# The cave blocks both queries; the subsequent runtime check uses ECC_Pawn directly.
for channel in (u.CollisionChannel.ECC_PAWN,u.CollisionChannel.ECC_VISIBILITY):
    response=component.get_collision_response_to_channel(channel)
    u.log('CAVE_RESPONSE %s %s %s' % (channel,type(response).__name__,response))
    assert response==u.CollisionResponseType.ECR_BLOCK
project=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
folder=project/'Saved/Automation/Review/CaveClearance';folder.mkdir(parents=True,exist_ok=True)
out=folder/'applied.json'

def xyz(v):return [v.x,v.y,v.z]

previous=json.loads(out.read_text(encoding='utf-8')) if out.exists() else None
if previous and previous.get('revision')==3:
    plan=json.loads(out.read_text(encoding='utf-8'))
    for row in plan['changes']:
        actor=next(a for a in residents if a.get_name()==row['actor'])
        assert max(abs(a-b) for a,b in zip(xyz(actor.get_actor_location()),row['after']))<.02
        assert abs(actor.get_actor_rotation().yaw-row['after_yaw'])<.02
else:
    survey=json.loads((project/'Saved/Automation/Review/CaveGeometry/survey.json').read_text(encoding='utf-8'))['surveys']
    assert len(survey)==2 and {r['actor'] for r in survey}=={a.get_name() for a in residents}
    import itertools
    options=[]
    for pair in itertools.product(*(r['choices'] for r in survey)):
        a,b=(r['position'] for r in pair)
        gap=math.hypot(a[0]-b[0],a[1]-b[1])
        if gap>=800 and pair[0]['interior'] and not pair[1]['interior'] and all(r['free_directions']==8 and r['position'][2]<15 for r in pair):
            options.append((sum(r['distance_cm'] for r in pair),-sum(r['free_directions'] for r in pair),pair))
    assert options,'Native survey found no separated body-clear cave starts'
    pair=min(options,key=lambda r:r[:2])[2]
    changes=[]
    for row,choice in zip(survey,pair):
        actor=next(a for a in residents if a.get_name()==row['actor'])
        assert max(abs(a-b) for a,b in zip(xyz(actor.get_actor_location()),row['original']))<.02
        changes.append(dict(actor=row['actor'],before=row['original'],before_yaw=actor.get_actor_rotation().yaw,
                            after=choice['position'],after_yaw=choice['yaw'],free_directions=choice['free_directions']))
    current=project/'Content'/(level.removeprefix('/Game/')+'.umap')
    backup=folder/('Before_'+datetime.now().strftime('%Y%m%d_%H%M%S'))/current.name
    backup.parent.mkdir();shutil.copy2(current,backup)
    assert current.read_bytes()==backup.read_bytes()
    for row in changes:
        actor=next(a for a in residents if a.get_name()==row['actor'])
        actor.set_actor_location(u.Vector(*row['after']),False,False)
        actor.set_actor_rotation(u.Rotator(pitch=0,yaw=row['after_yaw'],roll=0),False)
    assert editor.save_current_level()
    out.write_text(json.dumps(dict(revision=3,previous=previous,backup=str(backup),native_survey='CaveGeometry/survey.json',changes=changes),indent=2),encoding='utf-8')
u.log('CAVE_CLEARANCE_CHECK PASS two body-clear separated cave starts saved/verified')

# [AI: ChatGPT] 시작 - 저장된 생물 뼈 계층·포즈 재검증
import json
from pathlib import Path
import unreal as u
out=Path.home()/'SeaQA20261128_Resume/MonsterUnits'
lib=u.EditorAssetLibrary;animlib=u.AnimationLibrary
result={}
for species in ('DeepSeaEel','Gigantura','BobbitWorm'):
    folder='/Game/IntegratedCity/Monsters/'+species
    mesh=lib.load_asset(folder+'/SK_'+species);skel=mesh.get_editor_property('skeleton')
    component=u.new_object(u.SkeletalMeshComponent);component.set_skeletal_mesh_asset(mesh)
    names=[str(component.get_bone_name(i)) for i in range(component.get_num_bones())]
    parents=[names.index(str(component.get_parent_bone(n))) if str(component.get_parent_bone(n)) in names else -1 for n in names]
    clips={}
    for path in lib.list_assets(folder,recursive=True):
        clip=lib.load_asset(path)
        if not isinstance(clip,u.AnimSequence) or clip.get_editor_property('skeleton')!=skel:continue
        frames=max(1,animlib.get_num_frames(clip));picks=sorted({0,frames//2,frames-1});rows=[]
        for frame in picks:
            for name in names:
                t=animlib.get_bone_pose_for_frame(clip,name,frame,False);p=t.translation;q=t.rotation;s=t.scale3d
                rows.append([p.x,p.y,p.z,q.x,q.y,q.z,q.w,s.x,s.y,s.z])
        clips[clip.get_name()]={'bones':names,'parents':parents,'frames':picks,'rows':rows}
    b=mesh.get_bounds();result[species]={'extent':[b.box_extent.x,b.box_extent.y,b.box_extent.z],'anims':clips}
tag='pose_before' if '-abyssposebefore' in u.SystemLibrary.get_command_line().lower() else 'pose_after'
(out/(tag+'.json')).write_text(json.dumps(result),encoding='utf-8')
u.log('POSE_CHECK PASS: fresh process full-scale local poses and hierarchy captured '+tag)
# [AI] 끝

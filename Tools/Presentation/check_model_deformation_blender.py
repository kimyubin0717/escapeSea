import bpy
import json
import numpy as np
from pathlib import Path

project=Path.home()/'OneDrive/문서/Unreal Projects/mama'
results=[]
for species in ['DeepSeaEel','Gigantura','GiantIsopod','Kraken','BobbitWorm','Diver']:
    folder=project/'Source/SourceArt/IntegratedCity'/('Player' if species=='Diver' else 'Monsters/'+species)
    bpy.ops.wm.open_mainfile(filepath=str(folder/(species+'_Reviewed.blend')))
    with bpy.context.temp_override(window=bpy.context.window_manager.windows[0]):
        body=bpy.data.objects['SK_'+species+'_Body']
        rig=next(m.object for m in body.modifiers if m.type=='ARMATURE')
        rig.data.pose_position='REST';bpy.context.view_layer.update()
        size=max(body.dimensions)
        rig.data.pose_position='POSE';rig.animation_data_create()
        for action in list(bpy.data.actions):
            if action.name.startswith('Armature|'):continue
            rig.animation_data.action=action
            if action.slots:rig.animation_data.action_slot=action.slots[0]
            lo,hi=action.frame_range
            for frame in np.linspace(lo,hi,5):
                bpy.context.scene.frame_set(int(frame));bpy.context.view_layer.update()
                evaluated=body.evaluated_get(bpy.context.evaluated_depsgraph_get())
                mesh=evaluated.to_mesh()
                coords=np.empty(len(mesh.vertices)*3,dtype=np.float32)
                mesh.vertices.foreach_get('co',coords);coords=coords.reshape(-1,3)
                dimensions=np.ptp(coords,axis=0)
                assert np.isfinite(coords).all(),(species,action.name,frame,'nonfinite')
                assert .1*size<max(dimensions)<5*size,(species,action.name,frame,'collapsed or exploded')
                evaluated.to_mesh_clear()
            results.append({'species':species,'action':action.name,'frames':5,'pass':True})
(Path.home()/'SeaQA20261127/ModelFixes/deformation.json').write_text(json.dumps(results,indent=2))
print(json.dumps({'actions':len(results),'samples':len(results)*5,'passed':all(r['pass'] for r in results)}))

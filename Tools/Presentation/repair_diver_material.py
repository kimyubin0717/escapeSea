from pathlib import Path
import json
import unreal as u

lib=u.EditorAssetLibrary
report=[]
for folder in ['/Game/IntegratedCity/Player','/Game/IntegratedCity/Player/Meshes']:
    mat=lib.load_asset(folder+'/M_Diver')
    u.MaterialEditingLibrary.delete_all_material_expressions(mat)
    for i,(suffix,prop) in enumerate([('BaseColor',u.MaterialProperty.MP_BASE_COLOR),('Normal',u.MaterialProperty.MP_NORMAL),('Roughness',u.MaterialProperty.MP_ROUGHNESS),('Emissive',u.MaterialProperty.MP_EMISSIVE_COLOR)]):
        sample=u.MaterialEditingLibrary.create_material_expression(mat,u.MaterialExpressionTextureSample,-400,i*160)
        sample.set_editor_property('texture',lib.load_asset('/Game/IntegratedCity/Player/Textures/T_Diver_'+suffix))
        sample.set_editor_property('sampler_type',u.MaterialSamplerType.SAMPLERTYPE_NORMAL if suffix=='Normal' else u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR if suffix=='Roughness' else u.MaterialSamplerType.SAMPLERTYPE_COLOR)
        channel='R' if suffix=='Roughness' else 'RGB'
        if suffix=='Emissive':
            gain=u.MaterialEditingLibrary.create_material_expression(mat,u.MaterialExpressionMultiply,-180,i*160)
            gain.set_editor_property('const_b',.12)
            if not u.MaterialEditingLibrary.connect_material_expressions(sample,'RGB',gain,'A'):raise RuntimeError('Emissive input failed')
            sample=gain;channel=''
        if not u.MaterialEditingLibrary.connect_material_property(sample,channel,prop):raise RuntimeError('Connection failed '+suffix)
    u.MaterialEditingLibrary.set_material_usage(mat,u.MaterialUsage.MATUSAGE_SKELETAL_MESH)
    u.MaterialEditingLibrary.recompile_material(mat)
    if not lib.save_loaded_asset(mat,False):raise RuntimeError('Material save failed')
    mesh=lib.load_asset(folder+'/SK_Diver')
    slots=mesh.get_editor_property('materials')
    for i in range(len(slots)):
        slot=slots[i];slot.set_editor_property('material_interface',mat);slots[i]=slot
    mesh.set_editor_property('materials',slots)
    if not lib.save_loaded_asset(mesh,False):raise RuntimeError('Mesh save failed')
    report.append({'folder':folder,'slots':[str(s.material_interface) for s in mesh.get_editor_property('materials')],
                   'textures':[t.get_path_name() for t in u.MaterialEditingLibrary.get_used_textures(mat)]})
(Path.home()/'SeaQA20261127/diver-repair.json').write_text(json.dumps(report,indent=2))
u.log('DIVER_MATERIAL_REPAIRED')

"""전체 톤 통일(ST-049) 전 읽기 전용 조사: 모든 재질의 부모·색 파라미터·텍스처 연결과 텍스처 형식을 기록한다."""
import json
from pathlib import Path
import unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
reg=u.AssetRegistryHelpers.get_asset_registry()
mel=u.MaterialEditingLibrary
def assets(cls):
    f=u.ARFilter(class_paths=[u.TopLevelAssetPath('/Script/Engine',cls)],package_paths=['/Game'],recursive_paths=True)
    return [a for a in reg.get_assets(f) if not str(a.package_name).startswith('/Game/Developers')]
mats=[]
for a in assets('MaterialInstanceConstant')+assets('Material'):
    m=a.get_asset();row=dict(path=str(a.package_name),cls=m.get_class().get_name())
    try:
        if isinstance(m,u.MaterialInstanceConstant):
            row['parent']=m.parent.get_path_name() if m.parent else None
            row['vectors']={str(n):str(mel.get_material_instance_vector_parameter_value(m,n)) for n in mel.get_vector_parameter_names(m)}
            row['textures']={str(n):(lambda t:t.get_path_name() if t else None)(mel.get_material_instance_texture_parameter_value(m,n)) for n in mel.get_texture_parameter_names(m)}
            row['scalars']={str(n):mel.get_material_instance_scalar_parameter_value(m,n) for n in mel.get_scalar_parameter_names(m)}
        else:
            row['vectors']={str(n):str(mel.get_material_default_vector_parameter_value(m,n)) for n in mel.get_vector_parameter_names(m)}
            row['textures']=[t.get_path_name() for t in mel.get_used_textures(m)]
            row['expressions']=mel.get_num_material_expressions(m)
    except Exception as e:row['error']=str(e)
    mats.append(row)
texs=[]
for a in assets('Texture2D'):
    t=a.get_asset()
    texs.append(dict(path=str(a.package_name),size=[t.blueprint_get_size_x(),t.blueprint_get_size_y()],srgb=t.srgb,group=str(t.lod_group),comp=str(t.compression_settings),source=str(t.get_editor_property('asset_import_data').get_first_filename()) if t.get_editor_property('asset_import_data') else None))
folder=root/'Saved/Automation/Review/Tone20261208';folder.mkdir(parents=True,exist_ok=True)
(folder/'inspection.json').write_text(json.dumps(dict(materials=mats,textures=texs),ensure_ascii=False,indent=1),encoding='utf-8')
u.log('TONE_INSPECT_CHECK PASS materials=%d textures=%d'%(len(mats),len(texs)))

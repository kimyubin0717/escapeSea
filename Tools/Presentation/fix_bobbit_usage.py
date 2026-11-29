# [AI: ChatGPT] 시작 - 반복 셰이더 컴파일 원인 수정
"""Persist the missing skeletal usage flag; preserve material nodes and textures."""
import json
import shutil
from pathlib import Path
import unreal as u

root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
record=root/'Saved/Automation/Review/BobbitUsage'
record.mkdir(parents=True,exist_ok=True)
package='/Game/IntegratedCity/Monsters/BobbitWorm/M_BobbitWorm'
verify='-abyssmaterialverify' in u.SystemLibrary.get_command_line().lower()
material=u.EditorAssetLibrary.load_asset(package)
assert isinstance(material,u.Material),package
before=bool(material.get_editor_property('used_with_skeletal_mesh'))
def bindings():
    result={}
    for name in ('BASE_COLOR','NORMAL','ROUGHNESS','EMISSIVE_COLOR'):
        node=u.MaterialEditingLibrary.get_material_property_input_node(material,getattr(u.MaterialProperty,'MP_'+name))
        result[name]=node.get_editor_property('texture').get_path_name() if isinstance(node,u.MaterialExpressionTextureSample) else node.get_path_name() if node else None
    return result
textures=bindings()
if not verify and not before:
    source=root/'Content/IntegratedCity/Monsters/BobbitWorm/M_BobbitWorm.uasset'
    backup=record/source.name
    if not backup.exists():shutil.copy2(source,backup)
    u.MaterialEditingLibrary.set_material_usage(material,u.MaterialUsage.MATUSAGE_SKELETAL_MESH)
    assert material.get_editor_property('used_with_skeletal_mesh')
    assert u.EditorAssetLibrary.save_loaded_asset(material,False)
assert material.get_editor_property('used_with_skeletal_mesh')
assert textures==bindings()
(record/('verified.json' if verify else 'applied.json')).write_text(json.dumps({'package':package,'before':before,'skeletal_usage':True,'textures':textures,'fresh_process_verify':verify},indent=2),encoding='utf-8')
u.log('MATERIAL_CHECK PASS: Bobbit skeletal usage persisted; texture bindings preserved')
# [AI] 끝

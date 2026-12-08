import unreal as u,json
from pathlib import Path
r=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()));u.load_module('StaticMeshEditor');rows={}
for name in ('SM_ServiceHub_SaveBeacon','SM_ServiceHub_EntryPortal','SM_ServiceHub_DroneBench'):
 m=u.load_asset('/Game/IntegratedCity/ServiceHubFinal/'+name);rows[name]=[]
 for slot in m.static_materials:
  mat=slot.material_interface
  row={'slot':str(slot.material_slot_name),'material':mat.get_path_name() if mat else '', 'type':mat.get_class().get_name() if mat else ''}
  if mat and isinstance(mat,u.Material):
   for prop in ('MP_BASE_COLOR','MP_EMISSIVE_COLOR'):
    node=u.MaterialEditingLibrary.get_material_property_input_node(mat,getattr(u.MaterialProperty,prop));row[prop]=node.get_class().get_name() if node else ''
    if node and isinstance(node,u.MaterialExpressionConstant3Vector):row[prop+'_color']=str(node.get_editor_property('constant'))
  rows[name].append(row)
(r/'Saved/Automation/Review/ServiceHub20261202/material-inspect.json').write_text(json.dumps(rows,indent=2),encoding='utf-8')
u.log('SERVICE_HUB_INSPECT_CHECK PASS material inspection')

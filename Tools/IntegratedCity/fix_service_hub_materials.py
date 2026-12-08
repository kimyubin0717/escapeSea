import unreal as u,json,re
from pathlib import Path
r=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()));u.load_module('StaticMeshEditor');rows={}
for name in ('SM_RepairBay_Deck','SM_RepairBay_Walls','SM_RepairBay_Roof','SM_ServiceHub_SaveBeacon','SM_ServiceHub_EntryPortal','SM_ServiceHub_DroneBench'):
 m=u.load_asset('/Game/IntegratedCity/ServiceHubFinal/'+name);rows[name]=[]
 for i,slot in enumerate(m.static_materials):
  mat=u.load_asset('/Game/IntegratedCity/RepairBay/Materials/'+re.sub(r'_[0-9]+$','',str(slot.material_slot_name).split('.')[0]));assert mat
  m.set_material(i,mat);assert m.get_material(i)==mat
  row={'slot':str(slot.material_slot_name),'material':mat.get_path_name() if mat else '', 'type':mat.get_class().get_name() if mat else ''}
  if mat and isinstance(mat,u.Material):
   for prop in ('MP_BASE_COLOR','MP_EMISSIVE_COLOR'):
    node=u.MaterialEditingLibrary.get_material_property_input_node(mat,getattr(u.MaterialProperty,prop));row[prop]=node.get_class().get_name() if node else ''
    if node and isinstance(node,u.MaterialExpressionConstant3Vector):row[prop+'_color']=str(node.get_editor_property('constant'))
  rows[name].append(row)
 u.EditorAssetLibrary.save_loaded_asset(m)
(r/'Saved/Automation/Review/ServiceHub20261202/materials-fixed.json').write_text(json.dumps(rows,indent=2),encoding='utf-8')
u.log('SERVICE_HUB_INSPECT_CHECK PASS native material assignments saved')

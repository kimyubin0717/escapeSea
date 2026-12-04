import unreal as u,json
from pathlib import Path
r=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()));folder='/Game/IntegratedCity/ServiceHubFinal';name='M_ServiceHub_Signal';mat=u.load_asset(folder+'/'+name)
if not mat:
 mat=u.AssetToolsHelpers.get_asset_tools().create_asset(name,folder,u.Material,u.MaterialFactoryNew());mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
 c=u.MaterialEditingLibrary.create_material_expression(mat,u.MaterialExpressionConstant3Vector,0,0);c.set_editor_property('constant',u.LinearColor(.12,1.5,1.05,1));u.MaterialEditingLibrary.connect_material_property(c,'',u.MaterialProperty.MP_EMISSIVE_COLOR);u.MaterialEditingLibrary.recompile_material(mat);u.EditorAssetLibrary.save_loaded_asset(mat)
checks={}
for n in ('SM_ServiceHub_SaveBeacon','SM_ServiceHub_EntryPortal','SM_ServiceHub_DroneBench'):
 mesh=u.load_asset(folder+'/'+n)
 for i,s in enumerate(mesh.static_materials):
  if str(s.material_slot_name)=='M_BaySignal':mesh.set_material(i,mat)
 assert any(mesh.get_material(i)==mat for i in range(len(mesh.static_materials)));u.EditorAssetLibrary.save_loaded_asset(mesh);checks[n]=mat.get_path_name()
(r/'Saved/Automation/Review/ServiceHub20261202/signal-glow.json').write_text(json.dumps(checks,indent=2),encoding='utf-8');u.log('SERVICE_HUB_GLOW_CHECK PASS three local signal slots emit teal')

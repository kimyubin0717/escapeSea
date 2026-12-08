import unreal as u,json
from pathlib import Path
m=u.load_asset('/Game/IntegratedCity/RepairBay/Materials/M_KrakenGripSkin_001')
assert m
usage=next(getattr(u.MaterialUsage,n) for n in dir(u.MaterialUsage) if 'SPLINE' in n.upper())
u.MaterialEditingLibrary.set_material_usage(m,usage)
r=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))/'Saved/Automation/Review/FinalePolish20261202/skin-polish.json'
if not r.exists():
 color=u.MaterialEditingLibrary.create_material_expression(m,u.MaterialExpressionConstant3Vector,-300,-200);color.constant=u.LinearColor(.045,.006,.009,1)
 rough=u.MaterialEditingLibrary.create_material_expression(m,u.MaterialExpressionConstant,-300,0);rough.r=.78
 assert u.MaterialEditingLibrary.connect_material_property(color,'',u.MaterialProperty.MP_BASE_COLOR)
 assert u.MaterialEditingLibrary.connect_material_property(rough,'',u.MaterialProperty.MP_ROUGHNESS)
 u.MaterialEditingLibrary.recompile_material(m)
 assert u.EditorAssetLibrary.save_loaded_asset(m,False)
 r.write_text(json.dumps({'base_color':[.045,.006,.009],'roughness':.78}),encoding='utf-8')
u.MaterialEditingLibrary.recompile_material(m)
assert u.EditorAssetLibrary.save_loaded_asset(m,False)
assert m.get_editor_property('used_with_spline_meshes')
u.log('ESCAPE_ARM_CHECK PASS existing skin material supports connected spline arms')


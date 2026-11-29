"""Enable morph-target usage on the two KrakenGrip materials only (the Release morph otherwise falls back to the default material)."""
import unreal as u
lib=u.EditorAssetLibrary
for path in ['/Game/IntegratedCity/RepairBay/Materials/M_KrakenGripSkin_001','/Game/IntegratedCity/RepairBay/Materials/M_KrakenGripSuckers_001']:
    m=lib.load_asset(path)
    u.MaterialEditingLibrary.set_material_usage(m,u.MaterialUsage.MATUSAGE_MORPH_TARGETS)
    u.MaterialEditingLibrary.set_material_usage(m,u.MaterialUsage.MATUSAGE_SKELETAL_MESH)
    u.MaterialEditingLibrary.recompile_material(m)
    if not lib.save_loaded_asset(m,False):raise RuntimeError('Save failed: '+path)
    u.log('KRAKEN_GRIP_MATERIAL %s morph=%s'%(path,m.get_editor_property('used_with_morph_targets')))

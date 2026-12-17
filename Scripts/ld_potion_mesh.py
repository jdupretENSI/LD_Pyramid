"""BP_Potion: Potion Mesh = Sasha's SM_HealthPotion (scale 1); Potion Material left empty unless you set one.
  py "D:/Unreal/LD_Pyramid/Scripts/ld_potion_mesh.py"
"""
import unreal
PATH = "/Game/Gameplay/Pickups/BP_Potion"
bp = unreal.load_asset(PATH)
cdo = unreal.get_default_object(bp.generated_class())
cdo.set_editor_property("potion_mesh", unreal.load_asset("/Game/Assets/FBX_Sasha/SM_HealthPotion"))
sds = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
lib = unreal.SubobjectDataBlueprintFunctionLibrary
for h in sds.k2_gather_subobject_data_for_blueprint(bp):
    o = lib.get_associated_object(lib.get_data(h))
    if isinstance(o, unreal.StaticMeshComponent) and o.get_name().startswith("Body"):
        o.set_editor_property("override_materials", [])
unreal.BlueprintEditorLibrary.compile_blueprint(bp)
unreal.EditorAssetLibrary.save_asset(PATH, only_if_is_dirty=False)
unreal.log("[ld_potion] Potion Mesh set, saved")

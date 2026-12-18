"""Creates /Game/Gameplay/Pickups/BP_Star (child of LDStar) using Sasha's SM_Star.
  py "C:/Users/j.dupret/UnrealProjects/LD_Pyramid/Scripts/ld_star_setup.py"
Run after the C++ rebuild (the LDStar class must exist).
"""
import unreal
FOLDER, NAME = "/Game/Gameplay/Pickups", "BP_Star"
PATH = FOLDER + "/" + NAME
parent = unreal.load_class(None, "/Script/LD_Pyramid.LDStar")
if not parent:
    raise RuntimeError("LDStar class not found: rebuild the C++ first")
if unreal.EditorAssetLibrary.does_asset_exist(PATH):
    bp = unreal.load_asset(PATH)
else:
    f = unreal.BlueprintFactory()
    f.set_editor_property("parent_class", parent)
    bp = unreal.AssetToolsHelpers.get_asset_tools().create_asset(NAME, FOLDER, unreal.Blueprint, f)
cdo = unreal.get_default_object(bp.generated_class())
cdo.set_editor_property("star_mesh", unreal.load_asset("/Game/Assets/FBX_Sasha/SM_Star"))
unreal.BlueprintEditorLibrary.compile_blueprint(bp)
unreal.EditorAssetLibrary.save_asset(PATH, only_if_is_dirty=False)
unreal.log("[ld_star] BP_Star ready at " + PATH)

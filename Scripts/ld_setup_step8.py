"""
Step 8 setup (swing poles), run after the C++ rebuild:
  py "C:/Users/j.dupret/UnrealProjects/LD_Pyramid/Scripts/ld_setup_step8.py"
"""
import unreal

ASSETS = unreal.AssetToolsHelpers.get_asset_tools()
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
log = unreal.log
DIR = "/Game/Gameplay/Traversal"
LEVEL_PATH = "/Game/Gameplay/Maps/Lvl_FeatureTest"


def create(path, cls, factory):
    if EAL.does_asset_exist(path):
        return unreal.load_asset(path)
    folder, name = path.rsplit("/", 1)
    return ASSETS.create_asset(name, folder, cls, factory)


parent = unreal.load_asset("/Game/LevelPrototyping/Materials/M_FlatCol")
mi = create(DIR + "/MI_LD_SwingPole", unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
mi.set_editor_property("parent", parent)
names = MEL.get_vector_parameter_names(parent)
if names:
    MEL.set_material_instance_vector_parameter_value(mi, names[0], unreal.LinearColor(0.85, 0.6, 0.1, 1.0))
MEL.update_material_instance(mi)
EAL.save_loaded_asset(mi)

factory = unreal.BlueprintFactory()
factory.set_editor_property("parent_class", unreal.LDSwingPole)
bp = create(DIR + "/BP_SwingPole", unreal.Blueprint, factory)
cdo = unreal.get_default_object(bp.generated_class())
cdo.set_editor_property("pole_mesh", unreal.load_asset("/Engine/BasicShapes/Cylinder"))
cdo.set_editor_property("pole_material", mi)
unreal.BlueprintEditorLibrary.compile_blueprint(bp)
EAL.save_asset(DIR + "/BP_SwingPole", only_if_is_dirty=False)
log("[ld_setup8] BP_SwingPole ready")

les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
if world.get_path_name().split(".")[0] != LEVEL_PATH:
    les.load_level(LEVEL_PATH)
existing = [a.get_actor_label() for a in actors.get_all_level_actors()]

# Two poles ahead of the start, launching forward (+X): grab the first, fly to the second.
for label, loc in (("SwingPole_1", unreal.Vector(900, 0, 300)), ("SwingPole_2", unreal.Vector(1700, 0, 380))):
    if label not in existing:
        actors.spawn_actor_from_class(bp.generated_class(), loc).set_actor_label(label)

les.save_current_level()
log("[ld_setup8] step 8 setup done")

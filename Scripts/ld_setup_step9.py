"""
Steps 9-10 setup (enemies, gates, enemy zones, navmesh), run after the C++ rebuild:
  py "C:/Users/j.dupret/UnrealProjects/LD_Pyramid/Scripts/ld_setup_step9.py"
"""
import unreal

ASSETS = unreal.AssetToolsHelpers.get_asset_tools()
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
log = unreal.log
DIR = "/Game/Gameplay/Enemies"
LEVEL_PATH = "/Game/Gameplay/Maps/Lvl_FeatureTest"


def create(path, cls, factory):
    if EAL.does_asset_exist(path):
        return unreal.load_asset(path)
    folder, name = path.rsplit("/", 1)
    return ASSETS.create_asset(name, folder, cls, factory)


def templates(bp):
    sds = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
    lib = unreal.SubobjectDataBlueprintFunctionLibrary
    return [o for o in (lib.get_associated_object(lib.get_data(h))
                        for h in sds.k2_gather_subobject_data_for_blueprint(bp)) if o]


def first_of(objs, cls):
    return next((o for o in objs if isinstance(o, cls)), None)


def make_bp(path, parent):
    f = unreal.BlueprintFactory()
    f.set_editor_property("parent_class", parent)
    return create(path, unreal.Blueprint, f)


def flat_mi(path, color):
    parent = unreal.load_asset("/Game/LevelPrototyping/Materials/M_FlatCol")
    mi = create(path, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mi.set_editor_property("parent", parent)
    names = MEL.get_vector_parameter_names(parent)
    if names:
        MEL.set_material_instance_vector_parameter_value(mi, names[0], color)
    MEL.update_material_instance(mi)
    EAL.save_loaded_asset(mi)
    return mi


# --- Flash overlay material: unlit, translucent, "Color" parameter -------------
flash_path = DIR + "/M_LD_EnemyFlash"
if not EAL.does_asset_exist(flash_path):
    mat = ASSETS.create_asset("M_LD_EnemyFlash", DIR, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    col = MEL.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -400, 0)
    col.set_editor_property("parameter_name", "Color")
    col.set_editor_property("default_value", unreal.LinearColor(1, 0, 0, 1))
    MEL.connect_material_property(col, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    op = MEL.create_material_expression(mat, unreal.MaterialExpressionConstant, -400, 200)
    op.set_editor_property("r", 0.55)
    MEL.connect_material_property(op, "", unreal.MaterialProperty.MP_OPACITY)
    MEL.recompile_material(mat)
    EAL.save_loaded_asset(mat)
flash = unreal.load_asset(flash_path)


# --- Enemies ------------------------------------------------------------------
def make_enemy(name, mesh_path, attack_path, health, radius, half_height, tuning):
    path = DIR + "/" + name
    bp = make_bp(path, unreal.LDEnemy)
    t = templates(bp)
    cap = first_of(t, unreal.CapsuleComponent)
    cap.set_editor_property("capsule_radius", radius)
    cap.set_editor_property("capsule_half_height", half_height)
    mesh = first_of(t, unreal.SkeletalMeshComponent)
    mesh.set_editor_property("skeletal_mesh_asset", unreal.load_asset(mesh_path))
    mesh.set_editor_property("relative_location", unreal.Vector(0, 0, -half_height))
    mesh.set_editor_property("relative_rotation", unreal.Rotator(roll=0, pitch=0, yaw=-90))
    first_of(t, unreal.LDHealthComponent).set_editor_property("max_health", health)
    move = first_of(t, unreal.CharacterMovementComponent)
    move.set_editor_property("max_walk_speed", tuning.pop("walk_speed"))
    cdo = unreal.get_default_object(bp.generated_class())
    cdo.set_editor_property("attack_anim", unreal.load_asset(attack_path))
    cdo.set_editor_property("flash_material", flash)
    for k, v in tuning.items():
        cdo.set_editor_property(k, v)
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    EAL.save_asset(path, only_if_is_dirty=False)
    return bp


minion = make_enemy("BP_Minion", "/Game/Characters/Enemies/Minions/SkeletalMeshes/Parasite",
                    "/Game/Characters/Enemies/Minions/Mutant_Punch", 2, 42, 96,
                    {"walk_speed": 300.0, "attack_range": 150.0, "wind_up_time": 0.5, "attack_interval": 2.0})
boss = make_enemy("BP_Boss", "/Game/Characters/Enemies/Boss/SkeletalMeshes/Boss",
                  "/Game/Characters/Enemies/Boss/Mutant_Punch", 6, 60, 110,
                  {"walk_speed": 250.0, "attack_range": 230.0, "wind_up_time": 0.7, "attack_interval": 2.5,
                   "hit_knockback": unreal.Vector2D(800, 450), "knockback_taken": 150.0, "start_active": False})
log("[ld_setup9] enemies ready")

# --- Gate and zone ------------------------------------------------------------
gate_bp = make_bp(DIR + "/BP_Gate", unreal.LDGate)
gcdo = unreal.get_default_object(gate_bp.generated_class())
gcdo.set_editor_property("wall_mesh", unreal.load_asset("/Engine/BasicShapes/Cube"))
gcdo.set_editor_property("wall_material", flat_mi(DIR + "/MI_LD_Gate", unreal.LinearColor(0.15, 0.12, 0.1, 1)))
unreal.BlueprintEditorLibrary.compile_blueprint(gate_bp)
EAL.save_asset(DIR + "/BP_Gate", only_if_is_dirty=False)

zone_bp = make_bp(DIR + "/BP_EnemyZone", unreal.LDEnemyZone)
unreal.get_default_object(zone_bp.generated_class()).set_editor_property("minion_class", minion.generated_class())
unreal.BlueprintEditorLibrary.compile_blueprint(zone_bp)
EAL.save_asset(DIR + "/BP_EnemyZone", only_if_is_dirty=False)
log("[ld_setup9] gate and zone ready")

# --- Level: navmesh + two zones to the right (+Y) of the start ----------------
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
if world.get_path_name().split(".")[0] != LEVEL_PATH:
    les.load_level(LEVEL_PATH)
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
existing = {a.get_actor_label(): a for a in actors.get_all_level_actors()}


def place(label, cls, loc, yaw=0.0):
    if label in existing:
        return existing[label]
    a = actors.spawn_actor_from_class(cls, loc, unreal.Rotator(roll=0, pitch=0, yaw=yaw))
    a.set_actor_label(label)
    existing[label] = a
    return a


nav = place("NavMeshBounds", unreal.NavMeshBoundsVolume, unreal.Vector(0, 0, 200))
nav.set_actor_scale3d(unreal.Vector(40, 40, 4))  # brush is 200 cm: covers 8000 x 8000 x 800

# Zone 1: minions only.
gate1 = place("Gate_Zone1", gate_bp.generated_class(), unreal.Vector(0, 2050, 0), 90.0)
cp1 = place("Checkpoint_Zone1", unreal.LDCheckpoint, unreal.Vector(0, 2250, 0), 90.0)
cp1.set_editor_property("activate_on_touch", False)
z1 = place("EnemyZone_1", zone_bp.generated_class(), unreal.Vector(0, 1500, 150))
z1.set_editor_property("zone_extent", unreal.Vector(450, 400, 200))
z1.set_editor_property("total_enemies", 2)
z1.set_editor_property("enemies_per_wave", 2)
z1.set_editor_property("gate", gate1)
z1.set_editor_property("checkpoint_marker", cp1)

# Zone 2: boss zone, boss pre-placed, minions still spawn.
gate2 = place("Gate_Zone2", gate_bp.generated_class(), unreal.Vector(0, 3450, 0), 90.0)
cp2 = place("Checkpoint_Zone2", unreal.LDCheckpoint, unreal.Vector(0, 3650, 0), 90.0)
cp2.set_editor_property("activate_on_touch", False)
boss_actor = place("Boss", boss.generated_class(), unreal.Vector(0, 3150, 120), -90.0)
boss_actor.set_editor_property("start_active", False)
sp_a = place("BossZone_Spawn_A", unreal.TargetPoint, unreal.Vector(-350, 3000, 50))
sp_b = place("BossZone_Spawn_B", unreal.TargetPoint, unreal.Vector(350, 3000, 50))
z2 = place("EnemyZone_Boss", zone_bp.generated_class(), unreal.Vector(0, 2950, 150))
z2.set_editor_property("zone_extent", unreal.Vector(450, 400, 200))
z2.set_editor_property("total_enemies", 4)
z2.set_editor_property("enemies_per_wave", 2)
z2.set_editor_property("wave_delay", 6.0)
z2.set_editor_property("gate", gate2)
z2.set_editor_property("checkpoint_marker", cp2)
z2.set_editor_property("preplaced_enemies", [boss_actor])
z2.set_editor_property("spawn_points", [sp_a, sp_b])

unreal.SystemLibrary.execute_console_command(world, "RebuildNavigation")
les.save_current_level()
log("[ld_setup9] steps 9-10 setup done")

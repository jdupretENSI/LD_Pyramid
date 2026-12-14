"""
Rebuild the player after Maria's re-import:
  - anim BP + blend space for the new skeleton (copied from the template, then pointed at the Mixamo clips)
  - punch montage from Standing_Melee_Attack_Downward
  - BP_LDCharacter (camera, input, punch, double jump) and the game mode's pawn class
  py "C:/Users/j.dupret/UnrealProjects/LD_Pyramid/Scripts/ld_rebuild_maria.py"
"""
import unreal

ASSETS = unreal.AssetToolsHelpers.get_asset_tools()
EAL = unreal.EditorAssetLibrary
log = unreal.log
warn = unreal.log_warning

PLAYER = "/Game/Gameplay/Player"
ANIMS = PLAYER + "/Animations/"
OUT = PLAYER + "/AnimBP"
MESH = PLAYER + "/Maria_WProp_J_J_Ong"
CHAR_PATH = PLAYER + "/BP_LDCharacter"
GM_PATH = "/Game/Gameplay/BP_LDGameMode"
MANNY_MESH = "/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple"
MANNY_ABP = "/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed"
TEMPLATE_CHAR = "/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter"
SUFFIX = "_Maria"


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


def clip(name):
    return unreal.load_asset(ANIMS + name)


# Save the freshly imported clips so they exist on disk.
for p in EAL.list_assets(PLAYER, recursive=True, include_folder=False):
    EAL.save_asset(p.split(".")[0], only_if_is_dirty=True)

# --- 1. Template anim BP copied onto Maria's skeleton -------------------------
abp_path = OUT + "/ABP_Unarmed" + SUFFIX
if not EAL.does_asset_exist(abp_path):
    def rig(name, mesh_path):
        r = create(OUT + "/" + name, unreal.IKRigDefinition, unreal.IKRigDefinitionFactory())
        c = unreal.IKRigController.get_controller(r)
        c.set_skeletal_mesh(unreal.load_asset(mesh_path))
        c.apply_auto_generated_retarget_definition()
        return r

    src_rig, tgt_rig = rig("IK_Manny_tmp", MANNY_MESH), rig("IK_Maria_tmp", MESH)
    rtg = create(OUT + "/RTG_tmp", unreal.IKRetargeter, unreal.IKRetargetFactory())
    rc = unreal.IKRetargeterController.get_controller(rtg)
    rc.remove_all_ops()
    rc.set_ik_rig(unreal.RetargetSourceOrTarget.SOURCE, src_rig)
    rc.set_ik_rig(unreal.RetargetSourceOrTarget.TARGET, tgt_rig)
    rc.add_default_ops()
    rc.auto_map_chains(unreal.AutoMapChainType.FUZZY, True)

    reg = unreal.AssetRegistryHelpers.get_asset_registry()
    abp_data = reg.get_asset_by_object_path(MANNY_ABP + ".ABP_Unarmed")
    new_assets = unreal.IKRetargetBatchOperation.duplicate_and_retarget(
        [abp_data], unreal.load_asset(MANNY_MESH), unreal.load_asset(MESH), rtg, "", "", "", SUFFIX, True)
    log("[rebuild] retargeted %d template assets" % len(new_assets))
    for ad in new_assets:
        src = str(ad.package_name)
        dst = OUT + "/" + src.rsplit("/", 1)[1]
        if src != dst and not EAL.does_asset_exist(dst):
            EAL.rename_asset(src, dst)


# Anything the batch left at the content root (the anim BP tends to stay there) moves into OUT.
for p in EAL.list_assets("/Game", recursive=False, include_folder=False):
    pkg = p.split(".")[0]
    if pkg.endswith(SUFFIX):
        dst = OUT + "/" + pkg.rsplit("/", 1)[1]
        if not EAL.does_asset_exist(dst):
            log("[rebuild] moved %s -> %s : %s" % (pkg, dst, EAL.rename_asset(pkg, dst)))


def target_for(old_name):
    n = old_name.replace(SUFFIX, "")
    if n in ("MM_Idle", "MM_Land"):
        return "Great_Sword_Idle"
    if n in ("MM_Jump", "MM_Fall_Loop"):
        return "Great_Sword_Jump"
    if "_Walk_" in n:
        return {"Left": "Left_Strafe_Walk", "Right": "Right_Strafe_Walk"}.get(n.rsplit("_", 1)[1], "Walking")
    if "_Jog_" in n:
        return {"Left": "Left_Strafe", "Right": "Right_Strafe"}.get(n.rsplit("_", 1)[1], "Fast_Run")
    return None


# Point the anim BP and blend space at the Mixamo clips (consolidate repoints every reference).
groups = {}
for p in EAL.list_assets(OUT, recursive=False, include_folder=False):
    a = unreal.load_asset(p)
    if isinstance(a, unreal.AnimSequence) and a.get_name().endswith(SUFFIX):
        t = target_for(a.get_name())
        if t:
            groups.setdefault(t, []).append(a)
        else:
            warn("[rebuild] no replacement for " + a.get_name())
for t, olds in groups.items():
    names = [o.get_name() for o in olds]
    log("[rebuild] %s <- %s : %s" % (t, names, EAL.consolidate_assets(clip(t), olds)))

for name in ("Great_Sword_Idle", "Walking", "Fast_Run", "Left_Strafe", "Right_Strafe",
             "Left_Strafe_Walk", "Right_Strafe_Walk"):
    a = clip(name)
    a.set_editor_property("enable_root_motion", False)
    EAL.save_loaded_asset(a)

# Remove the temporary retarget helpers and leftover redirectors.
reg = unreal.AssetRegistryHelpers.get_asset_registry()
for folder in (OUT, "/Game"):
    for ad in reg.get_assets_by_path(folder, recursive=False):
        if str(ad.asset_class_path.asset_name) == "ObjectRedirector" and (folder == OUT or SUFFIX in str(ad.asset_name)):
            EAL.delete_asset(str(ad.package_name))
for tmp in ("RTG_tmp", "IK_Manny_tmp", "IK_Maria_tmp"):
    if EAL.does_asset_exist(OUT + "/" + tmp):
        EAL.delete_asset(OUT + "/" + tmp)

abp = unreal.load_asset(abp_path)
if not abp:
    raise RuntimeError("anim BP missing at " + abp_path)
unreal.BlueprintEditorLibrary.compile_blueprint(abp)
for p in EAL.list_assets(OUT, recursive=False, include_folder=False):
    EAL.save_asset(p.split(".")[0], only_if_is_dirty=False)

# --- 2. Punch montage ---------------------------------------------------------
mf = unreal.AnimMontageFactory()
mf.set_editor_property("source_animation", clip("Standing_Melee_Attack_Downward"))
montage = create(PLAYER + "/AM_Maria_Punch", unreal.AnimMontage, mf)
EAL.save_loaded_asset(montage)

# --- 3. Player Blueprint ------------------------------------------------------
factory = unreal.BlueprintFactory()
factory.set_editor_property("parent_class", unreal.LDCharacter)
char_bp = create(CHAR_PATH, unreal.Blueprint, factory)
t = templates(char_bp)

mesh = first_of(t, unreal.SkeletalMeshComponent)
mesh.set_editor_property("skeletal_mesh_asset", unreal.load_asset(MESH))
mesh.set_editor_property("anim_class", abp.generated_class())

src_boom = first_of(templates(unreal.load_asset(TEMPLATE_CHAR)), unreal.SpringArmComponent)
boom = first_of(t, unreal.SpringArmComponent)
for prop in ("target_arm_length", "relative_rotation"):
    boom.set_editor_property(prop, src_boom.get_editor_property(prop))

move = first_of(t, unreal.CharacterMovementComponent)
move.set_editor_property("gravity_scale", 1.0)
move.set_editor_property("jump_z_velocity", 600.0)
move.set_editor_property("air_control", 0.8)

cdo = unreal.get_default_object(char_bp.generated_class())
cdo.set_editor_property("move_action", unreal.load_asset("/Game/Input/Actions/IA_Move"))
cdo.set_editor_property("jump_action", unreal.load_asset("/Game/Input/Actions/IA_Jump"))
cdo.set_editor_property("default_mapping_context", unreal.load_asset("/Game/Input/IMC_Default"))
cdo.set_editor_property("punch_action", unreal.load_asset("/Game/Gameplay/Input/IA_Punch"))
cdo.set_editor_property("gameplay_mapping_context", unreal.load_asset("/Game/Gameplay/Input/IMC_LDGameplay"))
cdo.set_editor_property("punch_montage", montage)
cdo.set_editor_property("jump_max_count", 2)
unreal.BlueprintEditorLibrary.compile_blueprint(char_bp)
EAL.save_asset(CHAR_PATH, only_if_is_dirty=False)

gm = unreal.load_asset(GM_PATH)
unreal.get_default_object(gm.generated_class()).set_editor_property("default_pawn_class", char_bp.generated_class())
unreal.BlueprintEditorLibrary.compile_blueprint(gm)
EAL.save_asset(GM_PATH, only_if_is_dirty=False)

log("[rebuild] left in AnimBP: %s" % [p.rsplit("/", 1)[1].split(".")[0]
                                      for p in EAL.list_assets(OUT, recursive=False, include_folder=False)])
log("[rebuild] done (boom %s / %s)" % (boom.get_editor_property("target_arm_length"),
                                       boom.get_editor_property("relative_rotation")))

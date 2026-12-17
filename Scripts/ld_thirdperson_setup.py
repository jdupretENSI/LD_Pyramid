"""
Tank controls with ZQSD + framework setup in Lvl_ThirdPerson. Run after the C++ rebuild:
  py "C:/Users/j.dupret/UnrealProjects/LD_Pyramid/Scripts/ld_thirdperson_setup.py"

1. Adds Z (forward) and Q (turn left) to IMC_LDGameplay, next to the template's W/A/S/D.
   The shared IMC_Default is not touched.
2. Lvl_ThirdPerson: game mode override -> BP_LDGameMode (Maria, hearts HUD, respawn),
   and a NavMeshBoundsVolume fitted to the level's geometry if it has none.
   No gameplay actors are placed.
"""
import unreal

EAL = unreal.EditorAssetLibrary
AR = unreal.AssetRegistryHelpers.get_asset_registry()
log = unreal.log
TAG = "[ld_tp]"


def find_asset(name, under="/Game"):
    f = unreal.ARFilter(package_paths=[under], recursive_paths=True)
    for d in AR.get_assets(f):
        if str(d.asset_name) == name:
            return str(d.package_name)
    raise RuntimeError(TAG + " asset not found: " + name)


# --- 1. ZQSD -------------------------------------------------------------------
def mappings_of(imc):
    try:
        return list(imc.get_editor_property("default_key_mappings").get_editor_property("mappings")), "dkm"
    except Exception:
        return list(imc.get_editor_property("mappings")), "old"


def set_mappings(imc, maps, kind):
    if kind == "dkm":
        dkm = imc.get_editor_property("default_key_mappings")
        dkm.set_editor_property("mappings", maps)
        imc.set_editor_property("default_key_mappings", dkm)
    else:
        imc.set_editor_property("mappings", maps)


def key_name(m):
    return str(m.get_editor_property("key").get_editor_property("key_name"))


char_bp = unreal.load_asset(find_asset("BP_LDCharacter"))
char_cdo = unreal.get_default_object(char_bp.generated_class())
move_action = char_cdo.get_editor_property("move_action")
imc_path = find_asset("IMC_LDGameplay")
imc = unreal.load_asset(imc_path)
maps, kind = mappings_of(imc)
have = {key_name(m) for m in maps if m.get_editor_property("action") == move_action}

for new_key, mods in (("Z", [unreal.InputModifierSwizzleAxis]), ("Q", [unreal.InputModifierNegate])):
    if new_key in have:
        continue
    m = unreal.EnhancedActionKeyMapping()
    m.set_editor_property("action", move_action)
    k = unreal.Key()
    k.set_editor_property("key_name", new_key)
    m.set_editor_property("key", k)
    m.set_editor_property("modifiers", [cls(outer=imc) for cls in mods])
    maps.append(m)
set_mappings(imc, maps, kind)
EAL.save_asset(imc_path, only_if_is_dirty=False)
log(TAG + " move keys on IMC_LDGameplay: " + ", ".join(sorted(key_name(m) for m in mappings_of(imc)[0]
                                                         if m.get_editor_property("action") == move_action)))

# --- 2. Lvl_ThirdPerson framework ----------------------------------------------
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
tp_level = find_asset("Lvl_ThirdPerson")
gm_class = unreal.load_asset(find_asset("BP_LDGameMode")).generated_class()

les.load_level(tp_level)
world = ues.get_editor_world()
tp_actors = actors.get_all_level_actors()
nav = [a for a in tp_actors if isinstance(a, unreal.NavMeshBoundsVolume)]

# Bounds of the level's own geometry, ignoring sky domes and huge backdrops.
lo, hi = None, None
for a in tp_actors:
    if not isinstance(a, unreal.StaticMeshActor):
        continue
    origin, ext = a.get_actor_bounds(True)
    if max(ext.x, ext.y) > 20000:
        continue
    amin, amax = origin - ext, origin + ext
    lo = amin if lo is None else unreal.Vector(min(lo.x, amin.x), min(lo.y, amin.y), min(lo.z, amin.z))
    hi = amax if hi is None else unreal.Vector(max(hi.x, amax.x), max(hi.y, amax.y), max(hi.z, amax.z))

if nav:
    o, e = nav[0].get_actor_bounds(False)
    log(TAG + " level already has a NavMeshBoundsVolume (%.0f x %.0f x %.0f), left as is" % (e.x * 2, e.y * 2, e.z * 2))
elif lo is None:
    unreal.log_warning(TAG + " no static meshes found to fit the navmesh to")
else:
    # Spawning from the class goes through the volume actor factory, which builds the box brush.
    v = actors.spawn_actor_from_object(unreal.NavMeshBoundsVolume.static_class(), (lo + hi) * 0.5)
    if not v:
        unreal.log_warning(TAG + " could not place a NavMeshBoundsVolume: place one by hand")
    else:
        v.set_actor_label("NavMeshBounds_LD")
        _, base = v.get_actor_bounds(False)  # brush half-size at scale 1
        if base.x < 1:
            unreal.log_warning(TAG + " navmesh volume has no brush: delete NavMeshBounds_LD and place one by hand")
        else:
            half = (hi - lo) * 0.5 + unreal.Vector(200, 200, 400)
            v.set_actor_scale3d(unreal.Vector(half.x / base.x, half.y / base.y, half.z / base.z))
            log(TAG + " navmesh volume fitted: %.0f x %.0f x %.0f cm" % (half.x * 2, half.y * 2, half.z * 2))

ues.get_editor_world().get_world_settings().set_editor_property("default_game_mode", gm_class)
log(TAG + " Lvl_ThirdPerson game mode -> BP_LDGameMode")

starts = [a for a in actors.get_all_level_actors() if isinstance(a, unreal.PlayerStart)]
if not starts:
    unreal.log_warning(TAG + " Lvl_ThirdPerson has no PlayerStart: the first checkpoint needs one")

unreal.SystemLibrary.execute_console_command(ues.get_editor_world(), "RebuildNavigation")
unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
log(TAG + " done")

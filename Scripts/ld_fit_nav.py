"""Refit NavMeshBounds_LD in the open level to all of its geometry (any actor with a primitive)."""
import unreal

actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
TAG = "[ld_tp]"
skip = (unreal.Volume, unreal.SkyAtmosphere, unreal.ExponentialHeightFog, unreal.SkyLight,
        unreal.DirectionalLight, unreal.WorldDataLayers, unreal.PlayerStart)
lo = hi = None
kinds = {}
for a in actors.get_all_level_actors():
    if isinstance(a, skip) or not a.get_components_by_class(unreal.PrimitiveComponent):
        continue
    o, e = a.get_actor_bounds(True)
    if e.x < 1 and e.y < 1 and e.z < 1:
        continue
    if max(e.x, e.y) > 20000:
        unreal.log(TAG + " skipped huge actor: " + a.get_actor_label())
        continue
    kinds[a.get_class().get_name()] = kinds.get(a.get_class().get_name(), 0) + 1
    mn, mx = o - e, o + e
    lo = mn if lo is None else unreal.Vector(min(lo.x, mn.x), min(lo.y, mn.y), min(lo.z, mn.z))
    hi = mx if hi is None else unreal.Vector(max(hi.x, mx.x), max(hi.y, mx.y), max(hi.z, mx.z))

unreal.log(TAG + " geometry classes: " + str(kinds))
unreal.log(TAG + " geometry bounds: %s -> %s" % (lo, hi))
v = next(a for a in actors.get_all_level_actors() if a.get_actor_label() == "NavMeshBounds_LD")
v.set_actor_scale3d(unreal.Vector(1, 1, 1))
v.set_actor_location((lo + hi) * 0.5, False, False)
_, base = v.get_actor_bounds(False)
half = (hi - lo) * 0.5 + unreal.Vector(200, 200, 300)
v.set_actor_scale3d(unreal.Vector(half.x / base.x, half.y / base.y, half.z / base.z))
unreal.log(TAG + " navmesh refit: %.0f x %.0f x %.0f cm" % (half.x * 2, half.y * 2, half.z * 2))
unreal.SystemLibrary.execute_console_command(None, "RebuildNavigation")
unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
unreal.log(TAG + " refit saved")

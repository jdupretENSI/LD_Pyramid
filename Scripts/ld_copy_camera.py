"""
Copy the camera placement from BP_ThirdPersonCharacter onto BP_LDCharacter (the player we actually use).
The camera stays fixed in the world: it keeps the angle you set, and doesn't turn with Maria.
  py "C:/Users/j.dupret/UnrealProjects/LD_Pyramid/Scripts/ld_copy_camera.py"
"""
import unreal

EAL = unreal.EditorAssetLibrary
AR = unreal.AssetRegistryHelpers.get_asset_registry()
TAG = "[ld_cam]"


def find_asset(name):
    for d in AR.get_assets(unreal.ARFilter(package_paths=["/Game"], recursive_paths=True)):
        if str(d.asset_name) == name:
            return str(d.package_name)
    raise RuntimeError(TAG + " not found: " + name)


def templates(bp):
    sds = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
    lib = unreal.SubobjectDataBlueprintFunctionLibrary
    return [o for o in (lib.get_associated_object(lib.get_data(h))
                        for h in sds.k2_gather_subobject_data_for_blueprint(bp)) if o]


def first_of(objs, cls):
    return next((o for o in objs if isinstance(o, cls)), None)


src_path, dst_path = find_asset("BP_ThirdPersonCharacter"), find_asset("BP_LDCharacter")
src, dst = unreal.load_asset(src_path), unreal.load_asset(dst_path)
st, dt = templates(src), templates(dst)
s_boom, s_cam = first_of(st, unreal.SpringArmComponent), first_of(st, unreal.CameraComponent)
d_boom, d_cam = first_of(dt, unreal.SpringArmComponent), first_of(dt, unreal.CameraComponent)

BOOM = ["target_arm_length", "relative_location", "relative_rotation", "socket_offset", "target_offset",
        "do_collision_test", "enable_camera_lag", "camera_lag_speed",
        "enable_camera_rotation_lag", "camera_rotation_lag_speed"]
CAM = ["relative_location", "relative_rotation", "field_of_view"]

for props, a, b, label in ((BOOM, s_boom, d_boom, "boom"), (CAM, s_cam, d_cam, "camera")):
    for p in props:
        try:
            v = a.get_editor_property(p)
            b.set_editor_property(p, v)
            unreal.log("%s %s.%s = %s" % (TAG, label, p, v))
        except Exception as e:
            unreal.log_warning("%s skipped %s.%s: %s" % (TAG, label, p, e))

# Fixed in the world: use the boom's own rotation, not the controller's or Maria's.
d_boom.set_editor_property("use_pawn_control_rotation", False)
d_boom.set_editor_property("inherit_pitch", False)
d_boom.set_editor_property("inherit_yaw", False)
d_boom.set_editor_property("inherit_roll", False)
d_boom.set_editor_property("absolute_rotation", True)
d_cam.set_editor_property("use_pawn_control_rotation", False)

unreal.BlueprintEditorLibrary.compile_blueprint(dst)
EAL.save_asset(dst_path, only_if_is_dirty=False)
unreal.log(TAG + " BP_LDCharacter camera updated and saved")

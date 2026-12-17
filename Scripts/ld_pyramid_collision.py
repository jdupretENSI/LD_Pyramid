"""
Switch every static mesh under Content/Assets/Pyramid to "Use Complex Collision As Simple",
so collision follows the visible triangles (holes and openings stay open).
Rebuilds each mesh so its collision data is regenerated, and makes sure every section has collision on.
Writes a report to Saved/ld_col_report.txt.
  py "C:/Users/j.dupret/UnrealProjects/LD_Pyramid/Scripts/ld_pyramid_collision.py"
"""
import unreal

ROOT = "/Game/Assets/Pyramid"
EAL = unreal.EditorAssetLibrary
AR = unreal.AssetRegistryHelpers.get_asset_registry()
SMES = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
report = []

flt = unreal.ARFilter(package_paths=[ROOT], recursive_paths=True,
                      class_paths=[unreal.TopLevelAssetPath("/Script/Engine", "StaticMesh")])
assets = AR.get_assets(flt)
ok = 0
for d in assets:
    path = str(d.package_name)
    try:
        mesh = unreal.load_asset(path)
        body = mesh.get_editor_property("body_setup")
        body.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
        # Every section must take part in collision, or its triangles won't block.
        sections_fixed = 0
        for i in range(SMES.get_number_materials(mesh)):
            try:
                if not SMES.is_section_collision_enabled(mesh, 0, i):
                    SMES.enable_section_collision(mesh, True, 0, i)
                    sections_fixed += 1
            except Exception:
                pass
        # Re-applying the build settings rebuilds the mesh and its physics data (PostEditChange).
        SMES.set_lod_build_settings(mesh, 0, SMES.get_lod_build_settings(mesh, 0))
        saved = EAL.save_asset(path, only_if_is_dirty=False)
        report.append("%s  flag=%s  sections_fixed=%d  saved=%s" % (
            path, body.get_editor_property("collision_trace_flag"), sections_fixed, saved))
        ok += 1
    except Exception as e:
        report.append("FAILED %s: %s" % (path, e))

report.insert(0, "meshes processed: %d / %d" % (ok, len(assets)))
out = unreal.Paths.project_saved_dir() + "ld_col_report.txt"
with open(out, "w") as f:
    f.write("\n".join(report))
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
unreal.SystemLibrary.execute_console_command(world, "RebuildNavigation")
unreal.log("[ld_col] done, report: " + out)

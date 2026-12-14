import unreal

EAL = unreal.EditorAssetLibrary
log = unreal.log
for folder in ("/Game/Gameplay/Player", "/Game/Characters"):
    for p in EAL.list_assets(folder, recursive=True, include_folder=False):
        a = unreal.load_asset(p)
        info = type(a).__name__
        if isinstance(a, unreal.AnimSequence):
            info += " skel=%s len=%.2f" % (a.get_editor_property("skeleton").get_name(), a.get_play_length())
        elif isinstance(a, unreal.SkeletalMesh):
            info += " skel=%s" % a.get_editor_property("skeleton").get_name()
        if "Mannequins" not in p:
            log("REIMPORT %s | %s" % (p.split(".")[0], info))

gm = unreal.load_asset("/Game/Gameplay/BP_LDGameMode")
cdo = unreal.get_default_object(gm.generated_class())
log("REIMPORT gamemode pawn=%s" % cdo.get_editor_property("default_pawn_class"))
log("REIMPORT done")

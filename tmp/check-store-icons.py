"""Match new icon textures to drag_lattice, save them and the HUD, list each store row's icon."""
import unreal
L = unreal.EditorAssetLibrary
ref = L.load_asset("/Game/UI/Icons/drag_lattice")
P = ("compression_settings", "lod_group", "srgb", "mip_gen_settings", "never_stream", "filter")
print("REF", [str(ref.get_editor_property(p)) for p in P])
for n in ("stair", "entrance"):
    t = L.load_asset("/Game/UI/Icons/" + n)
    print("TEX", n, t.blueprint_get_size_x(), [str(t.get_editor_property(p)) for p in P])
    for p in P:
        if t.get_editor_property(p) != ref.get_editor_property(p):
            t.set_editor_property(p, ref.get_editor_property(p))
    print("SAVED", n, L.save_loaded_asset(t, False))
print("SAVED HUD", L.save_asset("/Game/UI/WBP_DungeonHUD", False))
for i in range(18):
    w = unreal.load_object(None, "/Game/UI/WBP_DungeonHUD.WBP_DungeonHUD:WidgetTree.StoreItem_%d" % i)
    if w:
        x = w.get_editor_property("IconTex")
        print("ROW", i, w.get_editor_property("Label"), "->", x.get_name() if x else "NONE")

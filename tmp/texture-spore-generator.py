"""Gives the Spore Generator its real textures (unpacked from Spore Generator.blend). Safe to run again."""
import unreal
assert not unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world(), "stop playing first"
L, A = unreal.MaterialEditingLibrary, unreal.EditorAssetLibrary; P = unreal.MaterialProperty
DIR = "/Game/Props/StoreItems/spore_generator"; SRC = "E:/Dungeon Core/imports/blender/Spore Generator/textures/"


def texture(name, color):
    if not A.does_asset_exist(f"{DIR}/{name}"):
        t = unreal.AssetImportTask(); t.filename, t.destination_path, t.destination_name, t.automated, t.replace_existing, t.save = SRC + name + ".png", DIR, name, True, True, False
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
    x = A.load_asset(f"{DIR}/{name}"); x.set_editor_property("srgb", color); x.set_editor_property("max_texture_size", 2048)
    x.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_DEFAULT if color else unreal.TextureCompressionSettings.TC_MASKS)
    print("SPORE", name, "saved", A.save_loaded_asset(x, False)); return x


base, orm = texture("T_Spore_Generator_BaseColor", True), texture("T_Spore_Generator_ORM", False)
m = A.load_asset(DIR + "/pbr_material")
if L.get_material_property_input_node(m, P.MP_BASE_COLOR).get_class().get_name() == "MaterialExpressionVectorParameter":
    def sample(name, tex, y, kind):
        s = L.create_material_expression(m, unreal.MaterialExpressionTextureSampleParameter2D, -450, y); s.set_editor_property("parameter_name", name)
        s.set_editor_property("texture", tex); s.set_editor_property("sampler_type", kind); return s
    b = sample("BaseColorMap", base, -100, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR); o = sample("ORMMap", orm, 200, unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    print("SPORE wired", L.connect_material_property(b, "RGB", P.MP_BASE_COLOR), L.connect_material_property(o, "G", P.MP_ROUGHNESS), L.connect_material_property(o, "B", P.MP_METALLIC))
L.recompile_material(m); print("SPORE material saved", A.save_loaded_asset(m, False))

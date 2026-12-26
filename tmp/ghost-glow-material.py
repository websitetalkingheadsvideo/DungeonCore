"""Gives the ghost's material a faint light of its own, so it shows in the dark: its color texture times the GhostGlow parameter. Safe to run again."""
import unreal
GLOW = unreal.LinearColor(3.7, 4.5, 6.0, 0.0)
ML, P = unreal.MaterialEditingLibrary, unreal.MaterialProperty
material = unreal.load_asset("/Game/Denizen/Ghost/pbr_material"); assert material
if ML.get_material_property_input_node(material, P.MP_EMISSIVE_COLOR) is None:
    texture = ML.get_material_property_input_node(material, P.MP_BASE_COLOR)
    glow = ML.create_material_expression(material, unreal.MaterialExpressionVectorParameter, -700, 500); glow.set_editor_property("parameter_name", "GhostGlow")
    times = ML.create_material_expression(material, unreal.MaterialExpressionMultiply, -350, 450)
    assert ML.connect_material_expressions(texture, "RGB", times, "A") and ML.connect_material_expressions(glow, "", times, "B")
    assert ML.connect_material_property(times, "", P.MP_EMISSIVE_COLOR)
else: glow = ML.get_inputs_for_material_expression(material, ML.get_material_property_input_node(material, P.MP_EMISSIVE_COLOR))[1]
glow.set_editor_property("default_value", GLOW)
ML.recompile_material(material); print("GLOW saved", unreal.EditorAssetLibrary.save_loaded_asset(material, False))

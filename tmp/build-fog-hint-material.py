"""Adds the hint to M_DungeonFog: the mask's blue channel tints the fog with HintColor. Safe to run again."""
import unreal
L = unreal.MaterialEditingLibrary; P = unreal.MaterialProperty.MP_EMISSIVE_COLOR
m = unreal.load_asset("/Game/Materials/M_DungeonFog")
find = lambda n: unreal.find_object(None, m.get_path_name() + ":" + n)
if L.get_material_property_input_node(m, P).get_class().get_name() == "MaterialExpressionVectorParameter":
    make = lambda c, x, y: L.create_material_expression(m, c, x, y)
    fog = L.get_material_property_input_node(m, P)
    mask = next(e for e in unreal.ObjectIterator(unreal.MaterialExpressionTextureSampleParameter2D) if e.get_outermost() == m.get_outermost() and str(e.get_editor_property("parameter_name")) == "FogMask")
    color = make(unreal.MaterialExpressionVectorParameter, -500, 700); color.set_editor_property("parameter_name", "HintColor")
    amount = make(unreal.MaterialExpressionMultiply, -250, 650); total = make(unreal.MaterialExpressionAdd, -80, 550)
    ok = [L.connect_material_expressions(mask, "B", amount, "A"), L.connect_material_expressions(color, "", amount, "B"),
          L.connect_material_expressions(fog, "", total, "A"), L.connect_material_expressions(amount, "", total, "B"), L.connect_material_property(total, "", P)]
    print("HINTMAT wired", ok)
color = next(e for e in unreal.ObjectIterator(unreal.MaterialExpressionVectorParameter) if e.get_outermost() == m.get_outermost() and str(e.get_editor_property("parameter_name")) == "HintColor")
color.set_editor_property("default_value", unreal.LinearColor(0.10, 0.115, 0.145, 0))
L.recompile_material(m); print("HINTMAT saved", unreal.EditorAssetLibrary.save_loaded_asset(m, False), L.get_material_property_input_node(m, P).get_name())

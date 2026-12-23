"""Print every instanced-mesh component BP_DungeonGrid owns, with its class."""
import unreal
gen = unreal.load_object(None, "/Game/Monsters/Core/BP_DungeonGrid.BP_DungeonGrid_C")
sub = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
bp = unreal.load_asset("/Game/Monsters/Core/BP_DungeonGrid")
lib = unreal.SubobjectDataBlueprintFunctionLibrary
for h in sub.k2_gather_subobject_data_for_blueprint(bp):
    o = lib.get_object(lib.get_data(h))
    print("COMPS", o.get_class().get_name(), o.get_name())

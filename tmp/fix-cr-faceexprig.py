"""Repair CR_FaceExpRig: rebuild four corrupted For Each nodes and restore the
wiring from the pristine RLPlugin copy. Verifies every link before saving.
Background: notes_future/rl-controlrig-path-break.md"""
import json
import unreal

ASSET = "/Game/CharacterCreator/CC_Shaders/Utilities/CR_FaceExpRig"
REPORT = r"E:/Dungeon Core/tmp/fix-cr-faceexprig-report.json"
LOOPS = ["DISPATCH_RigVMDispatch_ArrayIterator", "DISPATCH_RigVMDispatch_ArrayIterator_1",
         "DISPATCH_RigVMDispatch_ArrayIterator_3", "For_Each_3"]
WANT = [tuple(x) for x in json.loads(r'''[["VariableNode_1.Value", "DISPATCH_RigVMDispatch_ArrayIterator_1.Array"], ["DISPATCH_RigVMDispatch_ArrayIterator_3.Element.BoneName_2_1AEDD39540CB1AA4C92FFC8AAEC575F5", "HierarchyGetParent.Child.Name"], ["DISPATCH_RigVMDispatch_ArrayIterator.Element.targetChannel_6_BE0C9C1F46FFA3952924EDA984B98BD8", "SetCurveValue.Curve"], ["GetRelativeTransformForItem.RelativeTransform.Translation", "Break_4.Struct"], ["Break_4.Elements.X", "Add_1.A"], ["For_Each.Element", "Set Transform_1.Item.Name"], ["For_Each.Element", "GetTransform_2.Item.Name"], ["GetTransform_2_1.Transform", "Set Transform_1_1.Value"], ["OffsetTransformForItem_1.ExecuteContext", "Set Relative Transform.ExecuteContext"], ["DISPATCH_RigVMDispatch_ArrayIterator_3.Element.Transform_5_678AE8DA483417CC7526E7845AC030FA.Translation", "Break_6.Struct"], ["Break_6.Elements.X", "Add_1.B"], ["Break_4.Elements.Y", "Add_5.A"], ["Break_6.Elements.Y", "Add_5.B"], ["Break_4.Elements.Z", "Add_6.A"], ["Break_6.Elements.Z", "Add_6.B"], ["Contains.Result", "RigVMFunction_ControlFlowBranch.Condition"], ["DISPATCH_RigVMDispatch_ArrayIterator_3.Element.BoneName_2_1AEDD39540CB1AA4C92FFC8AAEC575F5", "OffsetTransformForItem_1.Item.Name"], ["RigVMFunction_MathTransformMake.Result", "Set Relative Transform.Value"], ["For_Each.ExecuteContext", "Set Transform_1.ExecuteContext"], ["GetCurveValue_2.Value", "OffsetTransformForItem_1.Weight"], ["GetRelativeTransformForItem.RelativeTransform.Rotation", "RigVMFunction_MathTransformMake.Rotation"], ["DISPATCH_RigVMDispatch_ArrayIterator.ExecuteContext", "ModeIndexConversion.ExecuteContext"], ["Add_1.Result", "RigVMFunction_MathVectorMake_4.X"], ["Add_5.Result", "RigVMFunction_MathVectorMake_4.Y"], ["Add_6.Result", "RigVMFunction_MathVectorMake_4.Z"], ["HierarchyImportFromSkeleton.ExecuteContext", "DISPATCH_RigVMDispatch_ArrayIterator_4.ExecuteContext"], ["GetCurveValue_2.Value", "Set Relative Transform.Weight"], ["VariableNode_5.Value", "For_Each.Array"], ["RigUnit_BeginExecution.ExecuteContext", "For_Each.ExecuteContext"], ["VariableNode_6.Value", "DISPATCH_RigVMDispatch_ArrayIterator_4.Array"], ["GetTransform_2.Transform", "Set Transform_1.Value"], ["VariableNode_2.Value", "DISPATCH_RigVMDispatch_ArrayAdd.Array"], ["DISPATCH_RigVMDispatch_ArrayIterator_4.Element.Bones_7_976277C4407DA31CAB5D1BA8BB472191", "For_Each_3.Array"], ["DISPATCH_RigVMDispatch_ArrayIterator_1.ExecuteContext", "DISPATCH_RigVMDispatch_ArrayIterator_3.ExecuteContext"], ["DISPATCH_RigVMDispatch_ArrayIterator_1.Element.ExpName_2_7DE5F2AB428FB73E5AFCF3AF6783C8CA", "GetCurveValue_2.Curve"], ["DISPATCH_RigVMDispatch_ArrayIterator_3.Element.BoneName_2_1AEDD39540CB1AA4C92FFC8AAEC575F5", "Contains.Name"], ["DISPATCH_RigVMDispatch_ArrayIterator_3.Element.Transform_5_678AE8DA483417CC7526E7845AC030FA.Rotation", "If.False"], ["Contains.Result", "If.Condition"], ["DISPATCH_RigVMDispatch_ArrayIterator_3.Element.Transform_5_678AE8DA483417CC7526E7845AC030FA.Rotation", "Cast_1_2.Value"], ["Make_2.Struct", "RigVMFunction_MathQuaternionFromRotatorV2.Value"], ["RigVMFunction_MathQuaternionFromRotatorV2.Result", "If.True"], ["If.Result", "OffsetTransformForItem_1.OffsetTransform.Rotation"], ["Break_3.Elements.Pitch", "Multiply.A"], ["Multiply.Result", "Make_2.Elements.Roll"], ["Break_3.Elements.Roll", "Multiply_2.A"], ["Multiply_2.Result", "Make_2.Elements.Yaw"], ["Break_3.Elements.Yaw", "Multiply_3.A"], ["VariableNode_2.Value", "DISPATCH_RigVMDispatch_ArrayFind.Array"], ["Multiply_3.Result", "Make_2.Elements.Pitch"], ["Break_6.Elements.X", "Multiply_4.A"], ["Break_6.Elements.Y", "Multiply_5.A"], ["Break_6.Elements.Z", "Multiply_6.A"], ["Break_4.Elements.X", "Add_2.A"], ["Break_4.Elements.Y", "Add_3.A"], ["Break_4.Elements.Z", "Add_4.A"], ["Multiply_4.Result", "Add_4.B"], ["RigVMFunction_Sequence.B", "DISPATCH_RigVMDispatch_ArrayIterator.ExecuteContext"], ["Multiply_5.Result", "Add_2.B"], ["Multiply_6.Result", "Add_3.B"], ["Add_2.Result", "RigVMFunction_MathVectorMake_5.X"], ["Add_3.Result", "RigVMFunction_MathVectorMake_5.Y"], ["Add_4.Result", "RigVMFunction_MathVectorMake_5.Z"], ["Contains.Result", "If_1.Condition"], ["RigVMFunction_MathVectorMake_5.Result", "If_1.True"], ["RigVMFunction_MathVectorMake_4.Result", "If_1.False"], ["If_1.Result", "RigVMFunction_MathTransformMake.Translation"], ["SetCurveValue_1_1.ExecuteContext", "SetCurveValue_1.ExecuteContext"], ["RigUnit_GetControlFloat_1.FloatValue", "SetCurveValue_1_1.Value"], ["DISPATCH_RigVMDispatch_ArrayIterator_1.Element.Bones_7_976277C4407DA31CAB5D1BA8BB472191", "DISPATCH_RigVMDispatch_ArrayIterator_3.Array"], ["RigUnit_GetControlFloat.FloatValue", "SetCurveValue_1.Value"], ["RigUnit_GetControlFloat_2.FloatValue", "SetCurveValue_2.Value"], ["SetCurveValue_1.ExecuteContext", "SetCurveValue_2.ExecuteContext"], ["DISPATCH_RigVMDispatch_ArrayIterator_4.ExecuteContext", "For_Each_3.ExecuteContext"], ["VariableNode_4.Value", "Set Transform_1_1.Item.Name"], ["DISPATCH_RigVMDispatch_ArrayFind.Success", "RigVMFunction_ControlFlowBranch_1.Condition"], ["HierarchyGetParent.Parent", "GetRelativeTransformForItem.Parent"], ["HierarchyGetParent.Parent", "Set Relative Transform.Parent"], ["DISPATCH_RigVMDispatch_ArrayIterator_3.Element.BoneName_2_1AEDD39540CB1AA4C92FFC8AAEC575F5", "GetRelativeTransformForItem.Child.Name"], ["RigVMFunction_ControlFlowBranch_1.False", "DISPATCH_RigVMDispatch_ArrayAdd.ExecuteContext"], ["DISPATCH_RigVMDispatch_ArrayIterator_3.ExecuteContext", "RigVMFunction_ControlFlowBranch.ExecuteContext"], ["VariableNode_4.Value", "GetTransform_2_1.Item.Name"], ["DISPATCH_RigVMDispatch_SwitchInt32.Cases.0", "GetMultiplyCurveValue.ExecuteContext"], ["For_Each.Completed", "Set Transform_1_1.ExecuteContext"], ["GetMultiplyCurveValue.ExecuteContext", "SetCurveValue.ExecuteContext"], ["GetMultiplyCurveValue.Value", "SetCurveValue.Value"], ["DISPATCH_RigVMDispatch_ArrayIterator.Element.sourceChannels_7_0ACAFA0E42C7DA6EFFDEB7B37AC1215D", "GetMultiplyCurveValue.Argument"], ["DISPATCH_RigVMDispatch_ArrayIterator_3.Element.BoneName_2_1AEDD39540CB1AA4C92FFC8AAEC575F5", "Set Relative Transform.Child.Name"], ["Cast_1_2.Result", "Break_3.Struct"], ["Set Transform_1_1.ExecuteContext", "RigVMFunction_Sequence.ExecuteContext"], ["RigVMFunction_ControlFlowBranch_2.True", "RigVMFunction_ControlFlowBranch_1.ExecuteContext"], ["DISPATCH_RigVMDispatch_ArrayIterator.Element.mode_19_A3F907CB46F58A8EFBD35C9BC7DCEAD0", "ModeIndexConversion.InString"], ["ModeIndexConversion.ExecuteContext", "DISPATCH_RigVMDispatch_SwitchInt32.ExecuteContext"], ["Not_Equals.Result", "RigVMFunction_ControlFlowBranch_2.Condition"], ["RigVMFunction_ControlFlowBranch.False", "OffsetTransformForItem_1.ExecuteContext"], ["RigUnit_GetControlFloat_3.FloatValue", "SetCurveValue_3.Value"], ["SetCurveValue_2.ExecuteContext", "SetCurveValue_3.ExecuteContext"], ["VariableNode_7.Value", "DISPATCH_RigVMDispatch_ArraySetNum.Array"], ["DISPATCH_RigVMDispatch_ArraySetNum.Array", "VariableNode_8.Value"], ["PrepareForExecution.ExecuteContext", "DISPATCH_RigVMDispatch_ArraySetNum.ExecuteContext"], ["DISPATCH_RigVMDispatch_ArraySetNum.ExecuteContext", "VariableNode_8.ExecuteContext"], ["VariableNode.Value", "DISPATCH_RigVMDispatch_ArrayIterator.Array"], ["VariableNode_8.ExecuteContext", "HierarchyImportFromSkeleton.ExecuteContext"], ["For_Each_3.ExecuteContext", "RigVMFunction_ControlFlowBranch_2.ExecuteContext"], ["For_Each_3.Element.BoneName_2_1AEDD39540CB1AA4C92FFC8AAEC575F5", "Not_Equals.A"], ["RigVMFunction_Sequence.C", "DISPATCH_RigVMDispatch_ArrayIterator_1.ExecuteContext"], ["RigUnit_GetControlFloat_4.FloatValue", "SetCurveValue_3_1.Value"], ["SetCurveValue_3.ExecuteContext", "SetCurveValue_3_1.ExecuteContext"], ["For_Each_3.Element.BoneName_2_1AEDD39540CB1AA4C92FFC8AAEC575F5", "DISPATCH_RigVMDispatch_ArrayFind.Element"], ["For_Each_3.Element.BoneName_2_1AEDD39540CB1AA4C92FFC8AAEC575F5", "DISPATCH_RigVMDispatch_ArrayAdd.Element"], ["RigUnit_GetControlFloat_5.FloatValue", "SetCurveValue_4.Value"], ["SetCurveValue_3_1.ExecuteContext", "SetCurveValue_4.ExecuteContext"], ["SetCurveValue_4.ExecuteContext", "SetCurveValue_4_1.ExecuteContext"], ["RigUnit_GetControlFloat_6.FloatValue", "SetCurveValue_4_1.Value"], ["GetRelativeTransformForItem.RelativeTransform.Scale3D", "RigVMFunction_MathTransformMake.Scale"], ["ModeIndexConversion.OutIndex", "DISPATCH_RigVMDispatch_SwitchInt32.Index"], ["DISPATCH_RigVMDispatch_ArrayIterator.Element.sourceChannels_7_0ACAFA0E42C7DA6EFFDEB7B37AC1215D", "GetMinCurveValue_1.Argument"], ["DISPATCH_RigVMDispatch_ArrayIterator.Element.targetChannel_6_BE0C9C1F46FFA3952924EDA984B98BD8", "GetCurveValue_1.Curve"], ["GetMinCurveValue_1.Value", "Clamp.Maximum"], ["GetCurveValue_1.Value", "Clamp.Value"], ["DISPATCH_RigVMDispatch_ArrayIterator.Element.targetChannel_6_BE0C9C1F46FFA3952924EDA984B98BD8", "SetCurveValue_5.Curve"], ["GetMinCurveValue_1.ExecuteContext", "SetCurveValue_5.ExecuteContext"], ["Clamp.Result", "SetCurveValue_5.Value"], ["DISPATCH_RigVMDispatch_SwitchInt32.Cases.1", "GetMinCurveValue_1.ExecuteContext"]]''')]
rep = {"steps": []}


def attempt(fn, *args):
    """Compile errors raised while the graph is half rebuilt are expected; the final check decides."""
    try:
        return fn(*args)
    except RuntimeError as e:
        rep["steps"].append(["raised", fn.__name__, str(e)[-200:]])
        return None


def norm(p):
    return p.replace("ExecutePin", "ExecuteContext")


def main():
    bp = unreal.load_asset(ASSET)
    graph = bp.get_model()
    ctl = bp.get_controller(graph)

    def links():
        return {(l.get_source_pin().get_pin_path(), l.get_target_pin().get_pin_path()) for l in graph.get_links()}

    def real(path):
        if graph.find_pin(path):
            return path
        alt = path.replace("ExecuteContext", "ExecutePin")
        return alt if graph.find_pin(alt) else None

    want = {(norm(a), norm(b)) for a, b in WANT}
    before = links()
    rep["before"] = len(before)
    rep["wrong_before"] = sorted(map(list, [l for l in before if (norm(l[0]), norm(l[1])) not in want]))
    bp.set_auto_vm_recompile(False)
    notation = "DISPATCH_RigVMDispatch_ArrayIterator(in Array,out Element,out Index,out Count,out Ratio)"
    pos = {LOOPS[0]: unreal.Vector2D(528, 80), LOOPS[2]: unreal.Vector2D(971, 1719), LOOPS[3]: unreal.Vector2D(-830, -398)}
    for n in LOOPS:
        node = graph.find_node_by_name(n)
        if node:
            pos[n] = node.get_position()
            attempt(ctl.remove_node_by_name, n)
        rep["steps"].append(["gone", n, graph.find_node_by_name(n) is None])
    for l in links():
        if (norm(l[0]), norm(l[1])) not in want:
            attempt(ctl.break_link, l[0], l[1])
    for n in LOOPS:
        attempt(ctl.add_template_node, notation, pos[n], n)
        rep["steps"].append(["added", n, graph.find_node_by_name(n) is not None])
    # Arrays first: they give each loop's Element its type.
    order = sorted(WANT, key=lambda x: 0 if x[1].endswith(".Array") and x[0].startswith("VariableNode") else 1 if x[1].endswith(".Array") else 2)
    for _ in range(3):
        have = {(norm(a), norm(b)) for a, b in links()}
        for a, b in order:
            if (norm(a), norm(b)) in have:
                continue
            ra, rb = real(a), real(b)
            if ra and rb:
                attempt(ctl.add_link, ra, rb)
    have = {(norm(a), norm(b)) for a, b in links()}
    rep["missing"] = sorted(map(list, want - have))
    rep["extra"] = sorted(map(list, have - want))
    rep["ok"] = not rep["missing"] and not rep["extra"]
    bp.set_auto_vm_recompile(True)
    unreal.log("CR_FaceExpRig: compiling")
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    unreal.log("CR_FaceExpRig: compile done")
    have = {(norm(a), norm(b)) for a, b in links()}
    rep["links_after_compile_match"] = have == want


try:
    main()
except Exception as e:
    import traceback
    rep["error"] = traceback.format_exc()
open(REPORT, "w").write(json.dumps(rep, indent=1))
print("CR_FaceExpRig repair ok=%s" % rep.get("ok"))

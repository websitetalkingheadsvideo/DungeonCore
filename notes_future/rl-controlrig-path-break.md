# RL Control Rig references broken by moving CC_Shaders (6 Dec 2026)

## What happened
`Content/CC_Shaders` was moved to `Content/CharacterCreator/CC_Shaders`.
Most assets followed the redirectors. A handful were loaded/saved at a bad
moment and lost their references to the old `/Game/CC_Shaders/...` paths
instead of being repointed.

## Symptom
"Blueprint Asset Compilation Errors" dialog on Play, listing:
- Golumn_ABP_RL_Rig_Logic
- Cleric_ABP_RL_Rig_Logic
- Wanderer_Unreal_ABP_RL_Rig_Logic
- WarriorQueenUnreal_ABP_RL_Rig_Logic
- Golumn_Blueprint_CC_ControlRig
- CR_FaceExpRig

## Diagnosis method (reusable)
1. `AssetTools.get_dependencies` on a BROKEN asset and on a WORKING sibling
   (Paladin_ABP_RL_Rig_Logic is the good reference).
2. The broken ones were missing the three `/Game/CharacterCreator/CC_Shaders/
   Utilities/CR_*` entries entirely.
3. `ObjectTools.get_properties(node, ["Node"])` on each `AnimGraphNode_ControlRig`
   showed `blueprintRigClass: None`.

## Fixed
Every `*_ABP_RL_Rig_Logic` has exactly three Control Rig nodes, same in all
characters:

| node | Control Rig class |
|---|---|
| AnimGraphNode_ControlRig_0 | `/Game/CharacterCreator/CC_Shaders/Utilities/CR_FaceExpRig.CR_FaceExpRig_C` |
| AnimGraphNode_ControlRig_1 | `/Game/CharacterCreator/CC_Shaders/Utilities/CR_CC_HeadIK.CR_CC_HeadIK_C` |
| AnimGraphNode_ControlRig_3 | `/Game/CharacterCreator/CC_Shaders/Utilities/CR_CtrlValueLimit.CR_CtrlValueLimit_C` |

Set via `ObjectTools.set_properties` with
`{"Node":{"controlRigAssetReference":{"blueprintRigClass":{"refPath":"<class>"}}}}`,
then compile and save. All four now match Paladin.

`Golumn_Blueprint_CC_ControlRig` had zero referencers and was deleted.

## CR_FaceExpRig: FIXED 22 Dec 2026

Repaired in place, so all 28 rig-logic blueprints kept their references. The
main graph's 123 links now match the pristine plugin copy exactly, it compiles
with warnings treated as errors, and Play starts without the error dialog.

- The damage was worse than recorded below: besides the missing `Element` links,
  10 pins had been plugged into stand-in variables (`VariableNode_4`,
  `VariableNode_7`), which hid errors but gave the rig wrong inputs.
- Link pairs are stored as plain text in the `.uasset`, so the pristine copy's
  wiring can be read from disk without mounting the plugin.
- MCP can't create dispatch nodes (For Each), but the editor's Python can:
  `RigVMController.add_template_node`. Turn auto recompile off first
  (`bp.set_auto_vm_recompile(False)`), or removing a node raises the old error.
- Scripts: `tmp/fix-cr-faceexprig.py`, run with `tmp/ue-run-python.py` (needs
  Project Settings > Plugins > Python > Enable Remote Execution).
- Pre-repair copy: `rig_backups/CR_FaceExpRig_broken_2026-12-22.uasset`

The original diagnosis follows, for reference.

## Original diagnosis: CR_FaceExpRig
`Content/CharacterCreator/CC_Shaders/Utilities/CR_FaceExpRig` is used by all 27
rig-logic blueprints, so it must not be deleted. Its compiled class still works
(every character compiles and plays) but the asset itself reports errors.

Cause: when it loaded with the RL structs missing, four For Each nodes lost the
link on their `Array` input. With no array the `Element` output can't resolve a
type, so its downstream links were moved into red "orphaned" pins:

| node | iterates | orphaned sub-pins |
|---|---|---|
| DISPATCH_RigVMDispatch_ArrayIterator | RLConstraintStruct | mode, sourceChannels, targetChannel |
| DISPATCH_RigVMDispatch_ArrayIterator_1 | RLExpStruct | ExpName |
| DISPATCH_RigVMDispatch_ArrayIterator_3 | RLBoneStruct | BoneName |
| For_Each_3 | RLBoneStruct | BoneName |

The structs themselves are fine — member GUIDs in
`Content/CharacterCreator/CC_Shaders/Utilities/Structs/*` are byte-identical to
the plugin originals.

### Why it can't be repaired through the Unreal MCP
`ControlRigTools.connect_pins` refuses with *"Target node is not part of AST"*
because the rig doesn't compile — and it doesn't compile because the links are
missing. Orphaned pins are also not addressable as objects (their pin path
contains `Orphan::`, which the refPath parser rejects), so they can't be broken
or rewired through the API either.

### The real fix when it matters
A pristine copy ships with the plugin at
`Plugins/RLPlugin/Content/RL_Common/Control/CR_FaceExpRig.uasset` (1,032,503
bytes, no orphaned pins). It cannot be mounted as `/RLPlugin/...` because the
plugin descriptor sets `"CanContainContent": false` — Auto Setup copies these
assets into `/Game` at import time instead.

Options, roughly in order of safety:
1. Re-run Reallusion Auto Setup on any one CC character. It recreates
   `Content/CC_Shaders/Utilities/CR_FaceExpRig` fresh. Then delete the broken
   copy under `CharacterCreator/CC_Shaders/Utilities` and move the fresh folder
   there, letting redirector fixup repoint the 27 blueprints.
2. By hand in the Control Rig editor: reconnect each For Each node's `Array`
   input to its variable getter (`Get RLConstraintData` / `Get RLExpBoneData`,
   and the nested loops take the outer loop's `Element.Bones`), then drag each
   red orphaned pin's wire onto the matching white pin of the same name.

### Impact if left alone
Cosmetic. One extra line in the Play dialog. Dungeon Core ships static faces,
so the facial rig drives nothing that is used.

## Lesson
Before moving a folder that CC Auto Setup wrote into (`CC_Shaders`, `RL_Common`,
`NewContent`), close every asset that references it, use **right-click → Move**
in the Content Browser rather than moving files on disk, and run
**Fix Up Redirectors** on the old folder immediately afterwards. Then compile
all blueprints once and check the Message Log before saving anything.

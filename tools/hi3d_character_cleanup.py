"""
Hi3D / AccuRIG character cleanup  --  Dungeon Core

Run this on a freshly imported Hi3D character (AccuRIG-rigged FBX) in Blender.

Characters from that pipeline arrive as a "triangle soup": no two triangles
share a vertex, so the mesh carries roughly 5-6x more vertices than it needs.
That inflates runtime GPU skinning cost, makes the surface look faceted
(normals have nothing to blend across), and stops both Blender's Decimate and
Unreal's LOD generation from working, because neither has any edges to collapse.

They also arrive with ~91 expression slots that contain no data. AccuRIG writes
the expression NAMES from its expression set but the deformation is meant to be
bone-driven and is never filled in, so the shape keys are empty placeholders.
Unreal would import them as morph targets that do nothing.

This script, for each selected mesh:
    1. Reports the current state.
    2. Proves that merging coincident vertices is lossless for EVERY shape key
       before touching anything. Aborts that object if it is not.
    3. Merges coincident vertices.
    4. Deletes shape keys that contain no deformation.
    5. Reports which bones end up deforming nothing.

Nothing here decimates or removes geometry. Triangle count does not change.

HOW TO RUN
    Scripting tab -> Open -> this file -> Run Script.
    Select the character meshes first. With nothing selected it uses every
    mesh in the scene.
    Output appears in the Scripting tab's console panel, and in
    Window > Toggle System Console on Windows.

Set DRY_RUN = True to get the report with no changes made.
"""

import bpy
import numpy as np

DRY_RUN          = False
MERGE_DISTANCE   = 0.0001   # object-space units
SHAPEKEY_TOL     = 1e-3     # max allowed disagreement between coincident verts
EMPTY_KEY_TOL    = 1e-4     # a key moving less than this is considered empty
DELETE_EMPTY_KEYS = True


def log(*a):
    print("[cleanup]", *a)


def coincident_groups(co):
    """Return (sort order, group start indices) for vertices sharing a position."""
    key = np.round(co * 1e4).astype(np.int64)
    _, inv = np.unique(key, axis=0, return_inverse=True)
    order = np.argsort(inv, kind="stable")
    sorted_inv = inv[order]
    bounds = np.searchsorted(sorted_inv, np.arange(sorted_inv[-1] + 2))
    return order, bounds[:-1], int(sorted_inv[-1] + 1)


def merge_is_lossless(ob, co, order, starts):
    """True if every shape key agrees across coincident vertices."""
    me = ob.data
    if not me.shape_keys:
        return True, 0.0
    nv = len(me.vertices)
    worst = 0.0
    for kb in me.shape_keys.key_blocks[1:]:
        buf = np.empty(nv * 3)
        kb.data.foreach_get("co", buf)
        delta = (buf.reshape(-1, 3) - co)[order]
        hi = np.maximum.reduceat(delta, starts, axis=0)
        lo = np.minimum.reduceat(delta, starts, axis=0)
        worst = max(worst, float(np.abs(hi - lo).max()))
    return worst <= SHAPEKEY_TOL, worst


def empty_shape_keys(ob):
    me = ob.data
    if not me.shape_keys:
        return []
    nv = len(me.vertices)
    basis = np.empty(nv * 3)
    me.shape_keys.key_blocks[0].data.foreach_get("co", basis)
    out = []
    for kb in me.shape_keys.key_blocks[1:]:
        buf = np.empty(nv * 3)
        kb.data.foreach_get("co", buf)
        if float(np.abs(buf - basis).max()) < EMPTY_KEY_TOL:
            out.append(kb.name)
    return out


def weld(ob):
    bpy.ops.object.mode_set(mode="OBJECT")
    for o in bpy.context.selected_objects:
        o.select_set(False)
    ob.select_set(True)
    bpy.context.view_layer.objects.active = ob
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.mesh.remove_doubles(threshold=MERGE_DISTANCE)
    bpy.ops.object.mode_set(mode="OBJECT")


def unweighted_bones(ob):
    arm = next((m.object for m in ob.modifiers
                if m.type == "ARMATURE" and m.object), None)
    if not arm:
        return None, []
    used = set()
    for v in ob.data.vertices:
        for g in v.groups:
            if g.weight > 0:
                used.add(g.group)
    names = {ob.vertex_groups[i].name for i in used}
    return arm, sorted(b.name for b in arm.data.bones if b.name not in names)


def process(ob):
    me = ob.data
    nv, nt = len(me.vertices), len(me.polygons)
    nkeys = len(me.shape_keys.key_blocks) if me.shape_keys else 0

    buf = np.empty(nv * 3)
    me.vertices.foreach_get("co", buf)
    co = buf.reshape(-1, 3)
    order, starts, nunique = coincident_groups(co)

    log("")
    log("=" * 58)
    log(f"{ob.name}")
    log(f"  vertices        {nv:>9,}   triangles {nt:>9,}")
    log(f"  unique positions{nunique:>9,}   ({nv / max(nunique,1):.1f}x duplication)")
    log(f"  shape keys      {nkeys:>9}")

    empties = empty_shape_keys(ob)
    if nkeys:
        log(f"  empty keys      {len(empties):>9} of {nkeys - 1}")

    ok, worst = merge_is_lossless(ob, co, order, starts)
    if nkeys:
        log(f"  shape key check  max disagreement {worst:.2e}"
            f"  ({'lossless' if ok else 'NOT SAFE'})")

    if DRY_RUN:
        log("  DRY_RUN - no changes made")
        return

    if nv == nunique:
        log("  already welded, skipping merge")
    elif not ok:
        log("  !! merge would alter shape keys - SKIPPED. Investigate before welding.")
    else:
        weld(ob)
        log(f"  merged -> {len(me.vertices):,} verts "
            f"({100 * (1 - len(me.vertices) / nv):.0f}% fewer), "
            f"{len(me.polygons):,} triangles")

    if DELETE_EMPTY_KEYS and empties:
        for name in empties:
            ob.shape_key_remove(me.shape_keys.key_blocks[name])
        remaining = len(me.shape_keys.key_blocks) if me.shape_keys else 0
        if remaining == 1:
            ob.shape_key_clear()
            remaining = 0
        log(f"  deleted {len(empties)} empty shape keys, {remaining} remaining")

    arm, dead = unweighted_bones(ob)
    if arm:
        total = len(arm.data.bones)
        log(f"  armature '{arm.name}': this mesh is weighted to "
            f"{total - len(dead)} of {total} bones")
        rest = [b for b in dead if not b.startswith("ik_")]
        ik = [b for b in dead if b.startswith("ik_")]
        log(f"    not used by this mesh: {len(dead)}"
            f"{f' (incl. {len(ik)} ik_* control bones, which never deform)' if ik else ''}")
        if rest:
            log(f"    {', '.join(rest[:12])}{' ...' if len(rest) > 12 else ''}")
        log("    Normal on a part-mesh (wings, armour). On a full body, check")
        log("    whether anything in that list should have been weighted.")


def main():
    targets = [o for o in bpy.context.selected_objects if o.type == "MESH"]
    if not targets:
        targets = [o for o in bpy.context.scene.objects if o.type == "MESH"]
    if not targets:
        log("No mesh objects found.")
        return
    log(f"DRY_RUN = {DRY_RUN}   targets: {', '.join(o.name for o in targets)}")
    for ob in targets:
        process(ob)
    log("")
    log("Done. Save to a new version file if the numbers look right.")


main()

"""Makes each pickaxe worker its own two mining swings, <model>_MineWall and <model>_MineFloor, next to its walk.
There is no mining clip in the project, so the swing is worked out here: the pickaxe follows a path, both hands hold its
handle, and the arms and legs bend to fit. Safe to run again. Prints how far in front each pickaxe hits (needed by the game)."""
import math, unreal
assert not unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world(), "stop playing first"
EA, AL, AP, ML = unreal.EditorAssetLibrary, unreal.AnimationLibrary, unreal.AnimPoseExtensions, unreal.MathLibrary
V, WORLD, LOCAL, M = unreal.Vector, unreal.AnimPoseSpaces.WORLD, unreal.AnimPoseSpaces.LOCAL, "/Game/Monsters/"
SECONDS, FPS = 1.5, 30
JOBS = [("Orcs/OrcWorker/SK_OrcWorker_Pickaxe", "Orcs/OrcWorker/SK_OrcWorker_Pickaxe_Anim", "pickaxe"), ("EvilFairies/Worker/dark_fairy_worker", "EvilFairies/Worker/dark_fairy_worker_Anim", "cc_base_pivot"),
        ("Fungal/FungalWorker/SK_FungalWorker_Pickaxe_v4", "Fungal/FungalWorker/SK_FungalWorker_Pickaxe_Anim", "cc_base_pivot"), ("Undead/Worker/Undead_Worker", "Undead/Worker/Undead_Worker_Anim", "cc_base_pivot"),
        ("Mutants/Worker/SK_MutantWorker_Pickaxe", "Mutants/Worker/SK_MutantWorker_Pickaxe_Anim", "cc_base_pivot")]
# time, right hand from the middle of the shoulders in arm lengths (ahead, up), handle tilt in degrees (0 ahead, 90 up, 150 back), bend forward, squat in leg lengths
SWINGS = {"MineWall": [(0.00, 0.62, -0.45, 80, 6, 0.04), (0.42, 0.30, 0.42, 150, -10, 0.00), (0.56, 0.78, -0.10, 62, 16, 0.07), (0.66, 0.76, -0.08, 64, 15, 0.07), (1.00, 0.62, -0.45, 80, 6, 0.04)],
          "MineFloor": [(0.00, 0.62, -0.50, 70, 10, 0.05), (0.42, 0.30, 0.42, 150, -8, 0.00), (0.58, 0.62, -0.72, -22, 44, 0.16), (0.68, 0.62, -0.70, -18, 42, 0.16), (1.00, 0.62, -0.50, 70, 10, 0.05)]}


def dot(a, b): return a.x * b.x + a.y * b.y + a.z * b.z
def unit(a): n = a.length(); return a * (1.0 / n) if n > 1e-6 else V(0, 0, 1)
def flip(a): return V(-a.x, a.y, a.z)
def axes(x, y): return ML.make_rot_from_xy(x, y).quaternion()
def spin(axis, degrees): s = math.sin(math.radians(degrees) / 2); return unreal.Quat(axis.x * s, axis.y * s, axis.z * s, math.cos(math.radians(degrees) / 2))
def between(a, b):
    a, b = unit(a), unit(b); c = a.cross(b); w = 1 + dot(a, b)
    return unreal.Quat(c.x, c.y, c.z, w).normalized() if w > 1e-5 else spin(unit(a.cross(V(0.3, 0.7, 0.2))), 180)


def longest(points, middle):
    d = V(0.3, 0.5, 0.8)
    for _ in range(40):
        t = V(0, 0, 0)
        for p in points: q = p - middle; t = t + q * dot(q, d)
        d = unit(t)
    return d


def measure_pickaxe(mesh, pose, bone):
    """The handle's line, its ends and the direction of the blade, all as the right hand sees them."""
    solid, skin, layer = unreal.DynamicMesh(), unreal.GeometryScript_BoneWeights, unreal.GeometryScriptBoneWeightProfile()
    unreal.GeometryScript_AssetUtils.copy_mesh_from_skeletal_mesh(mesh, solid, unreal.GeometryScriptCopyMeshFromAssetOptions(), unreal.GeometryScriptMeshReadLOD())
    number = [x for x in skin.get_bone_index(solid, bone) if type(x) is int][-1]; assert number >= 0, bone
    hand, pick, now = AP.get_ref_bone_pose(pose, bone, WORLD), AP.get_bone_pose(pose, bone, WORLD), AP.get_bone_pose(pose, "hand_r", WORLD); points = []
    for i in range(solid.get_vertex_count()):
        if skin.get_largest_vertex_bone_weight(solid, i, layer)[1].bone_index == number:
            p = unreal.GeometryScript_MeshQueries.get_vertex_position(solid, i); p = p[0] if isinstance(p, tuple) else p
            q = pick.transform_location(hand.inverse_transform_location(p)); points.append(now.inverse_transform_location(q))
    n = len(points); assert n > 50, (bone, n); mid = sum(points, V(0, 0, 0)) * (1.0 / n); along = longest(points[::3], mid)
    s = [dot(p - mid, along) for p in points]; far = lambda lo, hi: [p for p, x in zip(points, s) if lo <= x <= hi]
    wide = lambda group: sum((p - mid - along * dot(p - mid, along)).length() for p in group) / max(1, len(group)); low, high = min(s), max(s); q = (high - low) * 0.2
    if wide(far(low, low + q)) > wide(far(high - q, high)): along = along * -1.0; s = [-x for x in s]; low, high = -high, -low
    head = far(high - (high - low) * 0.3, high); center = sum(head, V(0, 0, 0)) * (1.0 / len(head)); blade = longest([p - along * dot(p - center, along) for p in head], center)
    shaft = far(low, high - (high - low) * 0.35); on = sum(shaft, V(0, 0, 0)) * (1.0 / len(shaft)); grip = on - along * dot(on, along)
    return dict(along=along, blade=blade, grip=grip, below=dot(grip, along) - min(dot(p, along) for p in points), above=max(dot(p, along) for p in points) - dot(grip, along), points=points[::4])


def swing(keys, t):
    for a, b in zip(keys, keys[1:]):
        if t <= b[0]:
            u = (t - a[0]) / (b[0] - a[0]); hit = b[0] in (0.56, 0.58)
            u = u ** 2.2 if hit else u * u * (3 - 2 * u); return [x + (y - x) * u for x, y in zip(a[1:], b[1:])]
    return list(keys[-1][1:])


for mesh_path, idle_path, bone in JOBS:
    mesh, idle, walk = EA.load_asset(M + mesh_path), EA.load_asset(M + idle_path), EA.load_asset(M + mesh_path + "_Walk"); assert mesh and idle, mesh_path
    opt = unreal.AnimPoseEvaluationOptions(); opt.optional_skeletal_mesh = mesh; rest = AP.get_anim_pose_at_time(idle, 0.0, opt); names = [str(b) for b in AP.get_bone_names(rest)]
    tracks = [b for b in map(str, AL.get_animation_track_names(idle)) if b in names]; up = {b: (lambda p: str(p[1]) if len(p) > 1 else None)(AL.find_bone_path_to_root(idle, b)) for b in names}
    base = {b: AP.get_bone_pose(rest, b, LOCAL) for b in names}; tool = measure_pickaxe(mesh, rest, bone); n = int(SECONDS * FPS); wings = [b for b in tracks if "wing" in b]
    at0 = {b: AP.get_bone_pose(rest, b, WORLD) for b in names}; spine = [b for b in ("spine_01", "spine_02", "spine_03", "spine_04", "spine_05") if b in names]
    size = lambda a, b: (at0[a].translation - at0[b].translation).length(); arm = size("upperarm_r", "lowerarm_r") + size("lowerarm_r", "hand_r"); leg = size("thigh_r", "calf_r") + size("calf_r", "foot_r")
    side = -min(tool["below"] * 0.75, arm * 0.5) if tool["below"] > arm * 0.22 else min(tool["above"] * 0.4, arm * 0.5); hover = min(at0["foot_r"].translation.z, at0["foot_l"].translation.z) > 25
    print("SWING", mesh.get_name(), "arm", round(arm), "below", round(tool["below"]), "above", round(tool["above"]), "left hand", round(side), "hover", hover)

    def pose_at(keys, t, turn, frame, drop=0.0):
        ahead, high, tilt, bend, squat = swing(keys, t); rot = {b: base[b].rotation for b in names}; pos = {b: base[b].translation for b in names}
        for b in wings: k = AP.get_bone_pose(AP.get_anim_pose_at_time(idle, frame / FPS, opt), b, LOCAL); rot[b], pos[b] = k.rotation, k.translation
        for b in names:  # the left hand closes the way the right one does
            if b.endswith("_l") and any(f in b for f in ("index", "middle", "ring", "pinky", "thumb")) and b[:-1] + "r" in base: rot[b] = base[b[:-1] + "r"].rotation
        done = {}
        def world(b):
            if b in done: return done[b]
            p = up[b]
            if p is None or p not in base: done[b] = (rot[b], pos[b], base[b].scale3d.x)
            else: q, o, s = world(p); done[b] = ((q * rot[b]).normalized(), o + q.rotate_vector(pos[b] * s), s * base[b].scale3d.x)
            return done[b]
        def turn_to(b, q): rot[b] = (world(up[b])[0].inversed() * q).normalized(); done.clear()
        def reach(top, mid, end, goal, pole):
            a, e, h = world(top)[1], world(mid)[1], world(end)[1]; la, lb = (e - a).length(), (h - e).length(); d = goal - a; r = min(max(d.length(), abs(la - lb) + 0.5), (la + lb) * 0.985); d = unit(d)
            c = (la * la + r * r - lb * lb) / (2 * r); out = pole - d * dot(pole, d); knee = a + d * c + unit(out) * math.sqrt(max(0.0, la * la - c * c))
            turn_to(top, between(e - a, knee - a) * world(top)[0]); e, h = world(mid)[1], world(end)[1]; turn_to(mid, between(h - e, a + d * r - e) * world(mid)[0])
        feet = {s: (world("foot_" + s)[0], world("foot_" + s)[1]) for s in "lr"}
        if not hover:
            q, o, s = world(up["pelvis"]); pos["pelvis"] = pos["pelvis"] + q.unrotate_vector(V(0, -0.35 * leg * bend / 45, -leg * squat)) * (1 / s); done.clear()
        else:  # she tips forward and dips in the air instead
            tip = max(0.0, min(1.0, (squat - 0.05) / 0.11)); q, o, s = world(up["pelvis"]); pos["pelvis"] = pos["pelvis"] + q.unrotate_vector(V(0, 0, -drop * tip)) * (1 / s); done.clear()
            turn_to("pelvis", spin(V(1, 0, 0), -62 * tip) * world("pelvis")[0])
        for b in spine: turn_to(b, spin(V(1, 0, 0), -bend / len(spine)) * world(b)[0])
        if not hover:
            for s in "lr": reach("thigh_" + s, "calf_" + s, "foot_" + s, feet[s][1], V(0.25 if s == "l" else -0.25, 1, 0)); turn_to("foot_" + s, feet[s][0])
        middle = (world("upperarm_l")[1] + world("upperarm_r")[1]) * 0.5; e = math.radians(tilt); D, B = V(0, math.cos(e), math.sin(e)), V(0, math.sin(e), -math.cos(e))
        seen = axes(tool["along"], tool["blade"] * turn).inversed(); right = (axes(D, B) * seen).normalized(); hold = middle + V(-0.10 * arm, ahead * arm, high * arm)
        reach("upperarm_r", "lowerarm_r", "hand_r", hold, V(-1, 0.1, -0.6)); turn_to("hand_r", right)
        spot = world("hand_r")[1] + right.rotate_vector(tool["grip"]) + D * side; twin = (axes(flip(D), flip(B)) * seen).normalized(); left = axes(flip(twin.rotate_vector(V(1, 0, 0))) * -1.0, flip(twin.rotate_vector(V(0, 1, 0))) * -1.0)
        reach("upperarm_l", "lowerarm_l", "hand_l", flip(flip(spot) - twin.rotate_vector(tool["grip"])), V(1, 0.1, -0.6)); turn_to("hand_l", left)
        h = world("hand_r"); tips = [h[1] + h[0].rotate_vector(p) for p in tool["points"]]
        bent = 2 * math.degrees(math.acos(min(1, abs((base["hand_r"].rotation.inversed() * world("lowerarm_r")[0].inversed() * h[0]).normalized().w)))); gap = (world("hand_l")[1] - flip(flip(spot) - twin.rotate_vector(tool["grip"]))).length()
        return rot, pos, max(p.y for p in tips), min(p.z for p in tips), bent, gap

    turn = min((1.0, -1.0), key=lambda s: sum(pose_at(SWINGS["MineWall"], k, s, 0)[4] for k in (0.0, 0.42, 0.56)))
    for name, keys in SWINGS.items():
        path = f"{M}{mesh_path}_{name}"; drop = 0.0
        if name == "MineFloor":  # reach down until the pickaxe meets the floor
            for _ in range(14):
                short = pose_at(keys, keys[2][0], turn, 0, drop)[3]
                if short < 1.5: break
                if hover: drop += short; continue
                keys = [k if i not in (2, 3) else (k[0], k[1] - 0.012, max(k[2] - 0.03, -0.93), k[3] - 1, k[4] + 2.2, k[5] + 0.022) for i, k in enumerate(keys)]
        if EA.does_asset_exist(path): EA.delete_asset(path)
        clip = EA.duplicate_asset(idle_path if idle_path.startswith("/") else M + idle_path, path); c = clip.get_editor_property("controller"); rows = [pose_at(keys, f / n, turn, f, drop) for f in range(n + 1)]
        c.open_bracket(unreal.Text("Swing")); c.set_frame_rate(unreal.FrameRate(FPS, 1)); c.set_number_of_frames(unreal.FrameNumber(n))
        ok = all([c.set_bone_track_keys(b, [r[1][b] for r in rows], [r[0][b] for r in rows], [base[b].scale3d] * (n + 1)) for b in tracks]); c.close_bracket()
        clip.set_editor_property("rate_scale", 1.0); hit = min(rows, key=lambda r: r[3]) if name == "MineFloor" else max(rows, key=lambda r: r[2])
        print("SWING  ", name, ok, "len", round(clip.get_play_length(), 2), "hits ahead", round(hit[2], 1), "height", round(hit[3], 1), "wrist", round(max(r[4] for r in rows)), "left hand off by", round(max(r[5] for r in rows), 1), EA.save_loaded_asset(clip, False))
print("SWING DONE")

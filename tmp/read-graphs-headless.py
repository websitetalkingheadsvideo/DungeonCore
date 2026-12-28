"""Run by a hidden UnrealEditor-Cmd: writes every graph of BP_DungeonGrid as text to tmp/grid-graphs/. Saves no asset."""
import os, traceback, unreal
out = r"E:\Dungeon Core\tmp\grid-graphs"; os.makedirs(out, exist_ok=True); log = open(out + r"\_log.txt", "w")
try:
    from editor_toolset.toolsets.blueprint import BlueprintTools as T
    bp = unreal.load_asset("/Game/Monsters/Core/BP_DungeonGrid"); gs = T.list_graphs(bp); log.write(f"{len(gs)} graphs\n")
    want = ("click", "select", "menu", "order", "tick", "event", "pick", "key", "press", "input", "hover", "cursor", "remove", "drag", "buy")
    gs = sorted(gs, key=lambda g: not any(w in g.get_name().lower() for w in want))
    for g in gs:
        try:
            open(out + "\\" + g.get_name() + ".txt", "w", encoding="utf-8").write(T.read_graph_dsl(g))
        except Exception as e: log.write(g.get_name() + " ERR " + str(e)[:200] + "\n")
        log.write(g.get_name() + "\n"); log.flush()
except Exception: log.write(traceback.format_exc())
log.write("DONE\n"); log.close()

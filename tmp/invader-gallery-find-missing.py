"""MCP programmatic script body — find missing gallery actors by label substring."""

# This file is source for the MCP execute_tool_script call (copy into tool).
SCRIPT = r'''
import json

def find_actors(name):
    return execute_tool(
        "editor_toolset.toolsets.scene.SceneTools.find_actors",
        json.dumps({"name": name, "tag": "", "collision_channels": []}),
    )["returnValue"]

def get_label(actor):
    return execute_tool(
        "editor_toolset.toolsets.actor.ActorTools.get_label",
        json.dumps({"actor": actor}),
    )["returnValue"]

def get_xform(actor):
    return execute_tool(
        "editor_toolset.toolsets.actor.ActorTools.get_actor_transform",
        json.dumps({"actor": actor}),
    )["returnValue"]

def get_components(actor):
    return execute_tool(
        "editor_toolset.toolsets.actor.ActorTools.get_components",
        json.dumps({"actor": actor}),
    )["returnValue"]

def get_props(instance, props):
    return json.loads(execute_tool(
        "editor_toolset.toolsets.object.ObjectTools.get_properties",
        json.dumps({"instance": instance, "properties": props}),
    )["returnValue"])

def mesh_of(actor):
    for c in get_components(actor):
        cref = c["refPath"]
        if "SkeletalMeshComponent" in cref:
            mp = get_props(c, ["SkeletalMeshAsset"])
            if "SkeletalMeshAsset" in mp:
                return mp["SkeletalMeshAsset"]
    return None

def text_of(actor):
    for c in get_components(actor):
        if "TextRenderComponent" in c["refPath"]:
            tp = get_props(c, ["Text"])
            if "Text" in tp:
                return tp["Text"]
    return None

def run():
    queries = [
        "Wanderer",
        "Warrior",
        "Assassin",
        "Knight",
        "Eva",
        "Hero",
        "Rampage",
        "Zinx",
        "Queen",
    ]
    found = {}
    for q in queries:
        rows = []
        for a in find_actors(q):
            loc = get_xform(a)["location"]
            rows.append({
                "label": get_label(a),
                "ref": a["refPath"].split(".")[-1],
                "x": round(loc["x"], 1),
                "y": round(loc["y"], 1),
                "mesh": mesh_of(a),
                "text": text_of(a),
            })
        found[q] = rows
    return {"found": found}
'''

if __name__ == "__main__":
    print(SCRIPT)

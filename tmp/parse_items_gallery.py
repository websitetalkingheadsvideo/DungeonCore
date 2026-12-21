import json

p = r"C:\Users\paris\.cursor\projects\e-Dungeon-Core\agent-tools\8c6b29ba-7502-417e-bf94-5a0863cf32ab.txt"
d = json.loads(open(p, encoding="utf-8").read())
rv = d["returnValue"] if "returnValue" in d else d
if isinstance(rv, str):
    rv = json.loads(rv)

print("exhibit_count", rv["exhibit_count"])
print("label_count", len(rv["labels"]))
print("--- exhibits ---")
exhibits = sorted(
    rv["exhibits"],
    key=lambda x: (
        x["loc"]["y"] if isinstance(x["loc"], dict) else 0,
        x["loc"]["x"] if isinstance(x["loc"], dict) else 0,
    ),
)
for e in exhibits:
    loc = e["loc"]
    mesh = e["mesh"]
    if isinstance(mesh, dict) and "refPath" in mesh:
        mpath = mesh["refPath"]
    else:
        mpath = mesh
    tags = ",".join(e["tags"])
    print(
        f"{e['label']:40} {tags:55} "
        f"loc=({loc['x']:.1f},{loc['y']:.1f},{loc['z']:.1f}) "
        f"yaw={e['rot']['yaw'] if e['rot'] else None} "
        f"scale={e['scale']} mesh={mpath}"
    )

print("--- labels ---")
for e in rv["labels"]:
    loc = e["loc"]
    print(
        f"{e['label']:40} loc=({loc['x']:.1f},{loc['y']:.1f},{loc['z']:.1f}) "
        f"rot={e['rot']} text={e['text']}"
    )

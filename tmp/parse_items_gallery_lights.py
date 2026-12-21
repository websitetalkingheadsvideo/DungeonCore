import json

p = r"C:\Users\paris\.cursor\projects\e-Dungeon-Core\agent-tools\d7784201-ac56-4b8a-bd37-8a288df6ad83.txt"
d = json.loads(open(p, encoding="utf-8").read())
rv = d["returnValue"] if "returnValue" in d else d
if isinstance(rv, str):
    rv = json.loads(rv)
print("count", rv["count"])
for e in rv["lights"]:
    loc = e["loc"]
    rot = e["rot"]
    print(
        f"{e['label']:30} {e['ref']:16} "
        f"loc=({loc['x']:.1f},{loc['y']:.1f},{loc['z']:.1f}) "
        f"rot=({rot['pitch']:.1f},{rot['yaw']:.1f},{rot['roll']:.1f})"
    )

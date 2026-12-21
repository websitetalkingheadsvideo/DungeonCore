import json

p = r"C:\Users\paris\.cursor\projects\e-Dungeon-Core\agent-tools\d49be2ae-ed45-4173-ad00-1c12e2e91ebf.txt"
d = json.loads(open(p, encoding="utf-8").read())
rv = d["returnValue"]
if isinstance(rv, str):
    rv = json.loads(rv)

print("count", rv["count"])
rows = {}
for e in rv["labels"]:
    y = round(e["y"], 1)
    rows.setdefault(y, []).append(e)
    print(
        f"{e['label']:42} {e['text']!r:28} "
        f"loc=({e['x']:.1f},{e['y']:.1f},{e['z']:.1f}) size={e['size']} yaw={e['yaw']:.0f}"
    )

print("--- row spacing ---")
for y, items in rows.items():
    xs = sorted(i["x"] for i in items)
    gaps = [round(xs[i + 1] - xs[i], 1) for i in range(len(xs) - 1)]
    print(y, "n", len(items), "gaps", gaps)

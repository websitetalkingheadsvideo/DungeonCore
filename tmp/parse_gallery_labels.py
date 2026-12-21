import json
import sys

p = sys.argv[1]
d = json.loads(open(p, encoding="utf-8").read())
rv = d["returnValue"] if "returnValue" in d else d
if isinstance(rv, str):
    rv = json.loads(rv)

print("level", rv["level"])
print("labels", rv.get("label_count", len(rv["labels"])), "exhibits", rv.get("exhibit_count", len(rv["exhibits"])))
print("--- labels ---")
for e in rv["labels"]:
    props = e["props"]
    font = props.get("Font")
    if isinstance(font, dict):
        font = font.get("refPath")
    print(
        f"{e['label']:40} text={props.get('Text')!r:30} "
        f"loc=({e['x']:.1f},{e['y']:.1f},{e['z']:.1f}) "
        f"pyr=({e['pitch']:.1f},{e['yaw']:.1f},{e['roll']:.1f}) "
        f"size={props.get('WorldSize')} "
        f"h={props.get('HorizontalAlignment')} v={props.get('VerticalAlignment')} "
        f"font={font} xs={props.get('XScale')} ys={props.get('YScale')} "
        f"color={props.get('TextRenderColor')}"
    )
print("--- exhibits ---")
for e in rv["exhibits"]:
    print(
        f"{e['label']:40} loc=({e['x']:.1f},{e['y']:.1f},{e['z']:.1f}) "
        f"yaw={e.get('yaw')} bmaxz={e['bmaxz']:.1f} tags={e['tags']}"
    )
if "folders" in rv:
    print("--- folders ---")
    for f in rv["folders"]:
        print(f)

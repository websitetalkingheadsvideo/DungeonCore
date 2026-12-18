import json
import base64
import re
from pathlib import Path

pairs = [
    (
        Path(r"C:\Users\paris\.cursor\projects\e-Dungeon-Core\agent-tools\593a940e-d8b7-4bb1-8105-c90d6be40924.txt"),
        Path(r"e:\Dungeon Core\tmp\yeti_v4_asset.png"),
    ),
    (
        Path(r"C:\Users\paris\.cursor\projects\e-Dungeon-Core\agent-tools\994c9e97-87f8-426f-a462-89701f63404d.txt"),
        Path(r"e:\Dungeon Core\tmp\yeti_viewport.png"),
    ),
]

for src, dst in pairs:
    raw = src.read_text(encoding="utf-8")
    b64 = None
    labels = []
    try:
        data = json.loads(raw)
        img = data.get("returnValue", data)
        if isinstance(img, dict) and "image" in img:
            labels = img.get("labeledActors", [])
            img = img["image"]
        if isinstance(img, dict):
            b64 = img.get("data")
    except json.JSONDecodeError:
        match = re.search(r'"data"\s*:\s*"([^"]+)"', raw)
        if match:
            b64 = match.group(1)

    if not b64:
        print(f"FAIL {src.name}: no base64")
        continue

    dst.write_bytes(base64.b64decode(b64))
    print(f"OK {dst} size={dst.stat().st_size}")
    for actor in labels:
        print(
            " label",
            actor.get("label"),
            actor.get("worldLocation"),
            actor.get("name"),
        )

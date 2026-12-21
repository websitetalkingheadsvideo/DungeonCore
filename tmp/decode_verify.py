import json
import os
import base64

pairs = [
    (
        r"C:\Users\paris\.cursor\projects\e-Dungeon-Core\agent-tools\31b717aa-be19-4d3e-96c9-03861f53c33e.txt",
        r"e:\Dungeon Core\tmp\verify-crystal-plate.png",
    ),
    (
        r"C:\Users\paris\.cursor\projects\e-Dungeon-Core\agent-tools\c96a42a4-8b6e-4cb0-8a36-aff5cf476c1e.txt",
        r"e:\Dungeon Core\tmp\verify-stair-plate.png",
    ),
    (
        r"C:\Users\paris\.cursor\projects\e-Dungeon-Core\agent-tools\8047e1d0-31fa-48f7-8e8d-f3b7adc550c4.txt",
        r"e:\Dungeon Core\tmp\verify-alarm-plate.png",
    ),
    (
        r"C:\Users\paris\.cursor\projects\e-Dungeon-Core\agent-tools\1853b6b4-c627-42a8-811b-b1d2fb39d3b6.txt",
        r"e:\Dungeon Core\tmp\verify-scrying-plate.png",
    ),
    (
        r"C:\Users\paris\.cursor\projects\e-Dungeon-Core\agent-tools\57cf4c1c-4e2b-4907-a3fa-c969923d2b5e.txt",
        r"e:\Dungeon Core\tmp\verify-gravity-plate.png",
    ),
    (
        r"C:\Users\paris\.cursor\projects\e-Dungeon-Core\agent-tools\41f8019a-e424-42c4-bc15-93a9ed2d88bf.txt",
        r"e:\Dungeon Core\tmp\verify-platetrap-plate.png",
    ),
    (
        r"C:\Users\paris\.cursor\projects\e-Dungeon-Core\agent-tools\1143db46-594b-447a-93af-9aa49e1b0969.txt",
        r"e:\Dungeon Core\tmp\verify-resonance-plate.png",
    ),
    (
        r"C:\Users\paris\.cursor\projects\e-Dungeon-Core\agent-tools\c68a8155-f1c9-4398-aece-87a4d6710cde.txt",
        r"e:\Dungeon Core\tmp\verify-overview-plates.png",
    ),
]

for src, dst in pairs:
    raw = open(src, encoding="utf-8").read()
    d = json.loads(raw[raw.find("{") :])
    rv = d["returnValue"]
    img = rv["image"] if isinstance(rv, dict) and "image" in rv else rv
    open(dst, "wb").write(base64.b64decode(img["data"]))
    print(dst, os.path.getsize(dst))

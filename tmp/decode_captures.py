import json
import os
import base64

pairs = [
    (
        r"C:\Users\paris\.cursor\projects\e-Dungeon-Core\agent-tools\7ea808be-6f6d-4d19-b929-96ed3eb52575.txt",
        r"e:\Dungeon Core\tmp\items-label-ley-front.png",
    ),
    (
        r"C:\Users\paris\.cursor\projects\e-Dungeon-Core\agent-tools\949b5d8a-07e1-44bb-a4f5-0c480eae92ed.txt",
        r"e:\Dungeon Core\tmp\items-label-gravity-ley.png",
    ),
]

for src, dst in pairs:
    raw = open(src, encoding="utf-8").read()
    d = json.loads(raw[raw.find("{") :])
    rv = d["returnValue"]
    img = rv["image"] if isinstance(rv, dict) and "image" in rv else rv
    open(dst, "wb").write(base64.b64decode(img["data"]))
    print(dst, os.path.getsize(dst))

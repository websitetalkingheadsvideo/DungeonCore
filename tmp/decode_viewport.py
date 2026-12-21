import json
import os
import base64

src = r"C:\Users\paris\.cursor\projects\e-Dungeon-Core\agent-tools\b3aeef2e-60c3-4ac4-a12a-c1426bd19cce.txt"
dst = r"e:\Dungeon Core\tmp\items-label-crystal-plate4.png"
raw = open(src, encoding="utf-8").read()
d = json.loads(raw[raw.find("{") :])
rv = d["returnValue"]
img = rv["image"] if isinstance(rv, dict) and "image" in rv else rv
open(dst, "wb").write(base64.b64decode(img["data"]))
print(dst, os.path.getsize(dst))

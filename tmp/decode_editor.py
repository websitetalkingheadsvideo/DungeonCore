import json
import os
import base64

src = r"C:\Users\paris\.cursor\projects\e-Dungeon-Core\agent-tools\9e064944-8529-4b88-903e-be2514dfa099.txt"
dst = r"e:\Dungeon Core\tmp\items-editor-now.png"
raw = open(src, encoding="utf-8").read()
d = json.loads(raw[raw.find("{") :])
rv = d["returnValue"]
img = rv["image"] if isinstance(rv, dict) and "image" in rv else rv
if isinstance(img, dict) and "data" in img:
    payload = img["data"]
else:
    payload = img
open(dst, "wb").write(base64.b64decode(payload))
print(dst, os.path.getsize(dst))

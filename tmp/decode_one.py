import json
import os
import sys
import base64

src = sys.argv[1]
dst = sys.argv[2]
raw = open(src, encoding="utf-8").read()
d = json.loads(raw[raw.find("{") :])
rv = d["returnValue"]
img = rv["image"] if isinstance(rv, dict) and "image" in rv else rv
open(dst, "wb").write(base64.b64decode(img["data"]))
print(dst, os.path.getsize(dst))

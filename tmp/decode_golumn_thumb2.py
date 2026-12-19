import json
import base64
import re
from pathlib import Path

src = Path(r"C:\Users\paris\.cursor\projects\e-Dungeon-Core\agent-tools\77c560c1-2e10-4d24-b89b-9fa128ffaf50.txt")
raw = src.read_text(encoding="utf-8")
data = None
try:
    j = json.loads(raw)
    rv = j.get("returnValue", j)
    if isinstance(rv, dict) and "data" in rv:
        data = rv["data"]
    elif isinstance(rv, dict) and "image" in rv:
        data = rv["image"]["data"]
except json.JSONDecodeError:
    match = re.search(r'"data"\s*:\s*"([^"]+)"', raw)
    if match:
        data = match.group(1)

if data is None:
    raise RuntimeError("no image data")

out = Path(r"e:/Dungeon Core/tmp/golumn-mesh-brown-v8.png")
out.write_bytes(base64.b64decode(data))
print(f"wrote {out} bytes={out.stat().st_size}")

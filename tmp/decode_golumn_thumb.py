import json
import base64
import re
from pathlib import Path

p = Path(r"C:\Users\paris\.cursor\projects\e-Dungeon-Core\agent-tools\5e618768-60df-4701-8358-806661833d11.txt")
raw = p.read_text(encoding="utf-8")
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
    raise RuntimeError(f"could not find image data, head={raw[:200]!r}")

img = base64.b64decode(data)
out = Path(r"e:/Dungeon Core/tmp/golumn-mesh-brown-v6.png")
out.write_bytes(img)
print(f"wrote {out} bytes={len(img)}")

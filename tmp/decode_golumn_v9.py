import json
import base64
import re
from pathlib import Path


def decode(src: Path, out: Path) -> None:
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
        raise RuntimeError(f"no image in {src}")
    out.write_bytes(base64.b64decode(data))
    print(f"wrote {out} bytes={out.stat().st_size}")


decode(
    Path(r"C:\Users\paris\.cursor\projects\e-Dungeon-Core\agent-tools\15d5cc6c-6ed9-4cd6-ae87-e9962025f1f4.txt"),
    Path(r"e:/Dungeon Core/tmp/golumn-mesh-brown-v9.png"),
)
decode(
    Path(r"C:\Users\paris\.cursor\projects\e-Dungeon-Core\agent-tools\b4ee658f-f6df-4c42-80bc-e448b560c3bf.txt"),
    Path(r"e:/Dungeon Core/tmp/golumn-gallery-brown-v9.png"),
)

"""Parse MCP gallery inventory dump into a readable table."""
from __future__ import annotations

import json
from pathlib import Path

SRC = Path(
    r"C:\Users\paris\.cursor\projects\e-Dungeon-Core\agent-tools\9024915a-47c9-4954-9cb8-c394725e2ce5.txt"
)
OUT = Path(r"e:\Dungeon Core\tmp\invader-gallery-inventory-v1.txt")

raw = SRC.read_text(encoding="utf-8")
data = json.loads(raw)
if isinstance(data, dict) and "returnValue" in data:
    rv = data["returnValue"]
    data = json.loads(rv) if isinstance(rv, str) else rv
elif isinstance(data, str):
    data = json.loads(data)

lines: list[str] = []
lines.append(f"count={data.get('count')}")
scp = data.get("sample_comp_props")
if scp:
    lines.append(f"sample_cref={scp.get('cref')}")
    props = scp.get("props")
    if isinstance(props, str):
        lines.append(f"props_snippet={props[:800]}")
    else:
        lines.append(f"props={props}")

lines.append("---ROWS---")
for r in data.get("rows", []):
    mesh = r.get("mesh")
    mesh_s = ""
    if isinstance(mesh, dict):
        mesh_s = str(mesh.get("refPath") or mesh.get("ObjectPath") or mesh)
    elif mesh is not None:
        mesh_s = str(mesh)
    lines.append(
        f"{r.get('label')!s:32} x={r.get('x'):8} y={r.get('y'):8} "
        f"text={r.get('text')!r} mesh={mesh_s}"
    )

OUT.write_text("\n".join(lines) + "\n", encoding="utf-8")
print(f"wrote {OUT}")

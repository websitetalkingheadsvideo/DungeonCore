import json
from pathlib import Path

raw = Path(
    r"C:\Users\paris\.cursor\projects\e-Dungeon-Core\agent-tools\b2ebc09c-5196-4e34-8494-965c9066525d.txt"
).read_text(encoding="utf-8")
data = json.loads(raw)
if isinstance(data, dict) and "returnValue" in data:
    rv = data["returnValue"]
    data = json.loads(rv) if isinstance(rv, str) else rv

keep = {
    k: data[k]
    for k in data
    if k.endswith("_xform") or k.endswith("_values")
}
Path(r"e:\Dungeon Core\tmp\assassin-setup-v1.json").write_text(
    json.dumps(keep, indent=2), encoding="utf-8"
)
print(json.dumps(keep, indent=2)[:4000])

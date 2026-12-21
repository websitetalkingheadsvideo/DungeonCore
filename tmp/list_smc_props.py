import json
import re

p = r"C:\Users\paris\.cursor\projects\e-Dungeon-Core\agent-tools\6fc5bfa3-a3c5-4324-adde-c1b48cce50ae.txt"
raw = open(p, encoding="utf-8").read()
d = json.loads(raw[raw.find("{") :])
rv = d.get("returnValue", d)
text = rv if isinstance(rv, str) else json.dumps(rv)
names = re.findall(r'"([A-Za-z0-9_]+)"', text)
seen = []
for n in names:
    if n not in seen:
        seen.append(n)
for n in seen:
    if re.search(r"(?i)mat|override|collision|hidden|visible|cast", n):
        print(n)

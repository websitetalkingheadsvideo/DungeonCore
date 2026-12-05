import json
from pathlib import Path

p = Path(r"e:/Dungeon Core/Data/character-sheets.json")
data = json.loads(p.read_text(encoding="utf-8"))

if isinstance(data, list):
    sheets = data
    where = "root-list"
elif isinstance(data, dict):
    where = None
    sheets = None
    for key, value in data.items():
        if (
            isinstance(value, list)
            and value
            and isinstance(value[0], dict)
            and "SheetId" in value[0]
        ):
            where = key
            sheets = value
            break
    if sheets is None:
        raise SystemExit(f"no sheets list found: {list(data)[:20]}")
else:
    raise SystemExit(type(data))

before = len(sheets)
sheets[:] = [s for s in sheets if s.get("SheetId") != "Invader.HeroicWarrior.Common"]
after = len(sheets)
p.write_text(json.dumps(data, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
print(f"{where}: {before} -> {after}")

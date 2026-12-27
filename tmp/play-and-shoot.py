"""python play-and-shoot.py <script> [more]: a fresh dungeon in the open editor, runs the scripts 3 s apart, takes a picture, ends play."""
import sys, time
from pathlib import Path
sys.path.insert(0, r"E:\Dungeon Core\.cursor\skills\verify-dungeon-core\scripts")
import run_all as r
ed = r.Editor()
try:
    ed.start_dungeon()
    for name in sys.argv[1:]:
        print(ed.run((r.TMP / f"{name}.py").read_text(encoding="utf-8"))[0]); time.sleep(3)
    ed.run((r.TMP / "shot-ui.py").read_text()); time.sleep(4)
finally:
    ed.stop_play(); ed.link.stop()

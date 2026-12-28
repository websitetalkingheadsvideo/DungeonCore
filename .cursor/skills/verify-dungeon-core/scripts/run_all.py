"""Run the Dungeon Core play tests in the open Unreal Editor and print one verdict per test.

  python run_all.py --doctor             is everything ready? (changes nothing)
  python run_all.py                      every test
  python run_all.py fog gollum           only tests whose name contains one of these words
  python run_all.py --file PATH          one script that is not in the list
  python run_all.py --self-test          prove a failing, crashing or silent test is not called a pass

Each group gets a fresh play session on a new dungeon, so tests cannot affect each other.
Exit code: 0 all passed (or failed only in a way listed under KNOWN), 1 something did not pass, 2 could not run.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import shutil
import sys
import threading
import time
from datetime import datetime
from pathlib import Path

ROOT = Path(__file__).resolve().parents[4]
TMP = ROOT / "tmp"
SAVES = ROOT / "DungeonCore" / "Saved" / "SaveGames"
EVIDENCE = ROOT / "DungeonCore" / "Saved" / "Verify"
MADE = EVIDENCE / "test_saves.json"  # test saves this script made and still has to remove
REMOTE = Path(r"C:\Program Files\Epic Games\UE_5.8\Engine\Plugins\Experimental\PythonScriptPlugin\Content\Python")
LEVEL = "/Game/Maps/L_NewGame"
LIMIT = 120  # seconds one call may take before it counts as stuck

# (tests that share one session, needs a dungeon). Scripts left out on purpose are listed in SKILL.md.
GROUPS = [
    (["test-location-layouts"], False),
    (["test-locations"], True),
    (["test-cave-mouth"], True),
    (["test-fog"], True),
    (["test-fog-hints"], True),
    (["test-rock-fog"], True),
    (["test-lake-clearing"], True),
    (["test-vein-camp"], True),
    (["test-infested-cave"], True),
    (["test-gollum"], True),
    (["test-ghosts"], True),
    (["test-rat-nest"], True),
    (["test-stand-on-rocks"], True),
    (["test-generator-click"], True),
    (["test-place-rules"], True),
    (["test-label-squares"], True),
    (["test-will-says"], True),
    (["test-reservoir"], True),
    (["test-entrance"], True),
    (["test-entrance-door", "test-entrance-themes"], True),  # the second looks at what the first leaves up
    (["test-walk-past-items"], True),
    (["test-remove"], True),
    (["test-clear"], True),
    (["test-snapshot-items"], True),
    (["test-commands"], True),
    (["check-loads"], True),
]

# Failures already explained. Every FAIL line must start with this exact text, so a new problem still shows as FAIL.
# Form: "test-name": ("start of the FAIL line", "why it fails, in plain words")
KNOWN: dict[str, tuple[str, str]] = {}

# These load slot 0 (small map) and slot 1 (medium map). An empty slot gets a test save for the run, removed after.
NEEDS_SAVES = {"test-rock-fog", "test-entrance", "test-snapshot-items", "check-loads"}
TEST_SAVES = {0: 0, 1: 1}  # slot: map size on the New Game card

FIND_WORLD = "import unreal\nw = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()\n"
IS_PLAYING = "import unreal\nprint('PLAYING', unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).is_in_play_in_editor())"
BEGIN = "import unreal\nunreal.get_editor_subsystem(unreal.LevelEditorSubsystem).editor_request_begin_play()"
END = "import unreal\nunreal.get_editor_subsystem(unreal.LevelEditorSubsystem).editor_request_end_play()"
CURRENT = ("import unreal\nl = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()\n"
           "print('LEVEL', l.get_path_name().split('.')[0])")
START = FIND_WORLD + (  # SIZE is filled in: 0 small, 1 medium, 2 large
    "c = unreal.load_object(None, '/Game/UI/WBP_NewGame.WBP_NewGame_C')\n"
    "s = unreal.WidgetLibrary.get_all_widgets_of_class(w, c, False) if w else []\n"
    "print('STARTED', len(s))\n"
    "for b in unreal.ObjectIterator(unreal.Button):\n"
    "    if b.get_world() == w and b.get_name() == 'Btn_MapSize_SIZE': b.on_clicked.broadcast(); break\n"
    "if s: s[0].call_method('StartDungeon')")
FILL = FIND_WORLD + (  # no hidden places, a tunnel, a room with two items, a worker, then save
    "ss = next(o for o in unreal.ObjectIterator(unreal.DungeonSaveSubsystem) if 'Default__' not in o.get_name())\n"
    "g = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.Actor) if 'BP_DungeonGrid' in a.get_class().get_name())\n"
    "o = g.call_method('CaptureSnapshot'); o.set_editor_property('Locations', []); g.call_method('ApplySnapshot', (o,))\n"
    "c = g.get_editor_property('GridSize') // 2\n"
    "for x in (f'dc.dig {c + 2} {c}', f'dc.dig {c + 4} {c} 2', f'dc.place mana gen {c + 4} {c}', f'dc.place stair {c + 4} {c + 1}',\n"
    "          f'dc.monster orc worker {c - 1} {c - 1}'):\n"
    "    unreal.SystemLibrary.execute_console_command(w, x)\n"
    "assert not ss.does_slot_exist(SLOT)\n"
    "unreal.SystemLibrary.execute_console_command(w, 'dc.save SLOT')\n"
    "print('SAVED', ss.does_slot_exist(SLOT), 'side', g.get_editor_property('GridSize'), 'items', sum(1 for v in g.get_editor_property('Placed') if v))")
HAS_GRID = FIND_WORLD + (
    "a = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.Actor) if w else []\n"
    "print('GRID', any('BP_DungeonGrid' in x.get_class().get_name() for x in a))")


class CannotRun(Exception):
    pass


def judge(text: str, crashed: bool) -> str:
    """PASS only when the test said so. Silence is never a pass."""
    lines = text.splitlines()
    result = [l for l in lines if " RESULT " in l]
    if crashed:
        return "CRASH"
    if any(" FAIL" in l for l in lines):
        return "FAIL"
    if result:
        return "PASS" if "ALL PASS" in result[-1] else "FAIL"
    fog = [l for l in lines if "reset equals start:" in l]  # test-fog prints two True/False answers instead
    if fog:
        return "PASS" if "False" not in fog[-1] and fog[-1].count("True") == 2 else "FAIL"
    return "PASS" if any(" PASS" in l for l in lines) else "NO VERDICT"


def known(name: str, verdict: str, text: str) -> bool:
    fails = [l.strip() for l in text.splitlines() if " FAIL" in l and " RESULT " not in l]
    return verdict == "FAIL" and name in KNOWN and bool(fails) and all(l.startswith(KNOWN[name][0]) for l in fails)


class Editor:
    def __init__(self) -> None:
        if not REMOTE.is_dir():
            raise CannotRun(f"Unreal's Python tools are not at {REMOTE}")
        sys.path.insert(0, str(REMOTE))
        import remote_execution as r
        self.mode = r.MODE_EXEC_FILE
        self.link = r.RemoteExecution(r.RemoteExecutionConfig())
        self.link.start()
        end = time.time() + 15
        while time.time() < end and not self.link.remote_nodes:
            time.sleep(0.3)
        nodes = self.link.remote_nodes
        if len(nodes) != 1:
            self.link.stop()
            raise CannotRun("The Unreal Editor is not open, or not answering." if not nodes
                            else f"{len(nodes)} Unreal Editors are open. Close all but Dungeon Core.")
        self.link.open_command_connection(nodes[0]["node_id"])

    def run(self, code: str) -> tuple[str, bool]:
        """Text the code printed, and whether it crashed."""
        box: dict = {}

        def work() -> None:
            try:
                box["r"] = self.link.run_command(code, unattended=True, exec_mode=self.mode)
            except Exception as e:  # noqa: BLE001 - handed to the caller below
                box["e"] = e

        t = threading.Thread(target=work, daemon=True)
        t.start()
        t.join(LIMIT)
        if t.is_alive():
            print(f"STUCK: Unreal gave no answer for {LIMIT} seconds. Stopped waiting.", flush=True)
            os._exit(2)
        if "e" in box:
            raise CannotRun(f"Lost the link to Unreal: {box['e']}")
        r = box["r"]
        text = "\n".join(str(o.get("output", "")).rstrip() for o in r.get("output") or [])
        if not r.get("success"):
            text += "\n" + str(r.get("result", ""))
        return text, not r.get("success")

    def wait(self, code: str, want: str, seconds: float, what: str) -> None:
        end = time.time() + seconds
        while time.time() < end:
            if want in self.run(code)[0]:
                return
            time.sleep(0.5)
        raise CannotRun(f"Waited {seconds:.0f} seconds, but {what}.")

    def stop_play(self) -> None:
        if "PLAYING True" in self.run(IS_PLAYING)[0]:
            self.run(END)
            self.wait(IS_PLAYING, "PLAYING False", 30, "the play session did not stop")
            time.sleep(1)

    def start_dungeon(self, size: int = 1) -> None:
        self.stop_play()
        self.run(BEGIN)
        self.wait(IS_PLAYING, "PLAYING True", 60, "play did not start")
        self.wait(FIND_WORLD + "print('WORLD', bool(w))", "WORLD True", 30, "the level did not load")
        time.sleep(1)
        text, bad = self.run(START.replace("SIZE", str(size)))
        if bad or "STARTED 1" not in text:
            raise CannotRun(f"The New Game screen did not start a dungeon: {text.strip()}")
        self.wait(HAS_GRID, "GRID True", 30, "the dungeon did not appear")
        time.sleep(2)


    def make_test_saves(self) -> None:
        for slot, size in TEST_SAVES.items():
            path = SAVES / f"DungeonSlot_{slot}.sav"
            if path.exists():
                continue
            self.start_dungeon(size)
            text, bad = self.run(FILL.replace("SLOT", str(slot)))
            if bad or "SAVED True" not in text or "items 2" not in text:
                raise CannotRun(f"Could not make a test save in slot {slot}: {text.strip()}")
            made = json.loads(MADE.read_text()) if MADE.exists() else {}
            made[path.name] = hashlib.md5(path.read_bytes()).hexdigest()
            MADE.write_text(json.dumps(made))
            print(f"Made a test save in empty slot {slot} ({text.strip()})", flush=True)

    def remove_test_saves(self) -> None:
        """Only files this script wrote, and only if nothing has changed them since."""
        if not MADE.exists():
            return
        for name, digest in json.loads(MADE.read_text()).items():
            path = SAVES / name
            if path.exists() and hashlib.md5(path.read_bytes()).hexdigest() == digest:
                path.unlink()
        MADE.unlink()


def saves() -> dict[str, str]:
    return {p.name: hashlib.md5(p.read_bytes()).hexdigest() for p in sorted(SAVES.glob("DungeonSlot_*.sav"))}


def doctor(ed: Editor) -> None:
    level = ed.run(CURRENT)[0].strip()
    print("Unreal is answering. Open level:", level.replace("LEVEL ", ""))
    if level != f"LEVEL {LEVEL}":
        raise CannotRun(f"Open {LEVEL} first. Tests start from the New Game screen.")
    missing = [n for names, _ in GROUPS for n in names if not (TMP / f"{n}.py").is_file()]
    if missing:
        raise CannotRun(f"Missing from tmp: {missing}")
    EVIDENCE.mkdir(parents=True, exist_ok=True)
    print("All test files are there. Save slots in use:", len(saves()))


def self_test() -> int:
    cases = [("X PASS a\nX RESULT ALL PASS", False, "PASS"), ("X FAIL a\nX RESULT FAILED: ['a']", False, "FAIL"),
             ("X FAIL a\nX RESULT ALL PASS", False, "FAIL"), ("X PASS a", True, "CRASH"), ("", False, "NO VERDICT"),
             ("FOGTEST reset equals start: True | cells untouched: False", False, "FAIL"),
             ("FOGTEST reset equals start: True | cells untouched: True", False, "PASS")]
    bad = [(t, judge(t, c), want) for t, c, want in cases if judge(t, c) != want]
    k = "LOADCHK FAIL slot 0 old"
    KNOWN["check-loads"] = (k, "made up for this check")
    bad += [w for w, ok in (("known failure", known("check-loads", "FAIL", k)), ("new failure hidden as known", not known("check-loads", "FAIL", k + "\nLOADCHK FAIL slot 1 x")),
                            ("another test hidden as known", not known("test-fog", "FAIL", k))) if not ok]
    print("SELF-TEST", "ALL PASS" if not bad else f"FAILED: {bad}")
    return 1 if bad else 0


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("words", nargs="*")
    ap.add_argument("--doctor", action="store_true")
    ap.add_argument("--self-test", action="store_true")
    ap.add_argument("--file", type=Path)
    a = ap.parse_args()
    if a.self_test:
        return self_test()

    groups = [([a.file.resolve()], True)] if a.file else [
        ([TMP / f"{n}.py" for n in names], need) for names, need in GROUPS
        if not a.words or any(w in n for w in a.words for n in names)]
    if not groups:
        raise CannotRun(f"No test matches {a.words}")

    ed = Editor()
    doctor(ed)
    if a.doctor:
        ed.link.stop()
        return 0

    ed.remove_test_saves()  # left over if an earlier run was cut off
    stamp = datetime.now().strftime("%Y-%m-%d_%H%M%S")
    log = EVIDENCE / f"{stamp}.txt"
    backup = EVIDENCE / f"{stamp}_saves"
    before = saves()
    backup.mkdir()
    for name in before:
        shutil.copy2(SAVES / name, backup / name)

    results: list[tuple[str, str]] = []
    try:
        if any(f.stem in NEEDS_SAVES for files, _ in groups for f in files):
            ed.make_test_saves()
        for files, need in groups:
            if need:
                ed.start_dungeon()
            for f in files:
                t = time.time()
                text, crashed = ed.run(f'"{f.as_posix()}"')
                verdict = judge(text, crashed)
                if known(f.stem, verdict, text):
                    verdict = "KNOWN"
                results.append((f.stem, verdict))
                with log.open("a", encoding="utf-8") as out:
                    out.write(f"===== {f.stem}: {verdict} ({time.time() - t:.1f}s)\n{text}\n\n")
                print(f"{verdict:10} {f.stem} ({time.time() - t:.1f}s)", flush=True)
                for l in [x for x in text.splitlines() if " SKIP " in x]:
                    print("            not checked:", l[:300], flush=True)
                if verdict == "KNOWN":
                    print("           ", KNOWN[f.stem][1], flush=True)
                elif verdict != "PASS":
                    for l in [x for x in text.splitlines() if " FAIL" in x or "Error" in x][:8]:
                        print("           ", l[:300], flush=True)
    finally:
        ed.remove_test_saves()
        ed.stop_play()
        ed.link.stop()

    if saves() == before:
        shutil.rmtree(backup)
    else:
        print(f"WARNING: a save slot changed. Copies from before the run: {backup}")
        results.append(("save slots unchanged", "FAIL"))
    passed = sum(v == "PASS" for _, v in results)
    old = [n for n, v in results if v == "KNOWN"]
    bad = [n for n, v in results if v not in ("PASS", "KNOWN")]
    print(f"\nVERDICT: {passed} of {len(results)} passed." + (f" Known failure: {old}." if old else "") + (f" NOT PASSED: {bad}" if bad else ""))
    print("Full output:", log)
    return 1 if bad else 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except CannotRun as e:
        print("CANNOT RUN:", e)
        sys.exit(2)

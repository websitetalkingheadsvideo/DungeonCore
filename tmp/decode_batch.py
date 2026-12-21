import json
import os
import base64

pairs = [
    (
        r"C:\Users\paris\.cursor\projects\e-Dungeon-Core\agent-tools\23a80477-262f-4324-b1e7-8878c57b53f9.txt",
        r"e:\Dungeon Core\tmp\items-gravity-lowcam.png",
    ),
    (
        r"C:\Users\paris\.cursor\projects\e-Dungeon-Core\agent-tools\bc8dacb0-e892-44c8-86ee-39dc0f8261af.txt",
        r"e:\Dungeon Core\tmp\items-alarm-lowcam.png",
    ),
    (
        r"C:\Users\paris\.cursor\projects\e-Dungeon-Core\agent-tools\351748b2-0f89-49e6-9e88-c2fd7c7643c2.txt",
        r"e:\Dungeon Core\tmp\items-scrying-lowcam.png",
    ),
    (
        r"C:\Users\paris\.cursor\projects\e-Dungeon-Core\agent-tools\4f23fed4-57d8-4b39-8ef1-dc5de45a177b.txt",
        r"e:\Dungeon Core\tmp\items-gravity-ley-lowcam.png",
    ),
    (
        r"C:\Users\paris\.cursor\projects\e-Dungeon-Core\agent-tools\98627623-8e40-4047-b624-544766fc3a7f.txt",
        r"e:\Dungeon Core\tmp\items-playerstart-overview.png",
    ),
]

for src, dst in pairs:
    raw = open(src, encoding="utf-8").read()
    d = json.loads(raw[raw.find("{") :])
    rv = d["returnValue"]
    img = rv["image"] if isinstance(rv, dict) and "image" in rv else rv
    open(dst, "wb").write(base64.b64decode(img["data"]))
    print(dst, os.path.getsize(dst))

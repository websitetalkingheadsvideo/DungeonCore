"""Wire BP_GalleryPawn I-key → ToggleGalleryInspectSheet (reapply BP wiring after a clean C++ build)."""

from __future__ import annotations

import json
import urllib.request
from pathlib import Path

SID_PATH = Path(r"e:\Dungeon Core\tmp\mcp-sid.txt")
MCP_URL = "http://127.0.0.1:8000/mcp"
BT = "editor_toolset.toolsets.blueprint.BlueprintTools"
BP = "/Game/Maps/Dev/BP_GalleryPawn.BP_GalleryPawn"


def sid() -> str:
    return SID_PATH.read_text(encoding="utf-8").strip()


def call_tool(toolset: str, tool: str, args: dict) -> dict:
    body = json.dumps(
        {
            "jsonrpc": "2.0",
            "id": 1,
            "method": "tools/call",
            "params": {
                "name": "call_tool",
                "arguments": {
                    "toolset_name": toolset,
                    "tool_name": tool,
                    "arguments": args,
                },
            },
        }
    ).encode()
    req = urllib.request.Request(
        MCP_URL,
        data=body,
        headers={
            "Content-Type": "application/json",
            "Accept": "application/json, text/event-stream",
            "Mcp-Session-Id": sid(),
        },
    )
    raw = json.loads(urllib.request.urlopen(req, timeout=180).read().decode())
    text = raw["result"]["content"][0]["text"]
    if raw["result"].get("isError"):
        raise RuntimeError(text[:4000])
    return json.loads(text)


def main() -> None:
    bp = {"refPath": BP}
    # Ensure helpers exist
    try:
        call_tool(BT, "add_variable", {"blueprint": bp, "name": "IDown", "type_name": "bool"})
    except Exception as exc:  # noqa: BLE001
        print("add_variable IDown:", exc)

    try:
        call_tool(BT, "add_function_graph", {"blueprint": bp, "graph_name": "KeyInspect"})
    except Exception as exc:  # noqa: BLE001
        print("add_function_graph KeyInspect:", exc)

    key_inspect = """(fn KeyInspect ()
  (bind _selectedactor (Variables|Default|GetSelectedActor))
  (bind _pc (Game|GetPlayerController 0))
  (bind _shown (Character|Gallery|ToggleGalleryInspectSheet _pc _selectedactor))
  (Development|PrintString (select _shown \"GALLERY_INSPECT open\" \"GALLERY_INSPECT closed/none\") false true \"(R=0.850000,G=0.750000,B=0.200000,A=1.000000)\" 2))
"""
    hide_poll = """(fn HidePoll ()
  (bind _returnvalue (Game|GetPlayerController 0))
  (bind _hdown (Game|Player|IsInputKeyDown _returnvalue \"H\"))
  (bind _idown (Game|Player|IsInputKeyDown _returnvalue \"I\"))
  (if (and _hdown (not (Variables|Default|GetHDown)))
    (CallFunction|KeyHide))
  (if (and _idown (not (Variables|Default|GetIDown)))
    (CallFunction|KeyInspect))
  (Variables|Default|SetHDown _hdown)
  (Variables|Default|SetIDown _idown))
"""

    call_tool(
        BT,
        "write_graph_dsl",
        {"graph": {"refPath": f"{BP}:KeyInspect"}, "code": key_inspect},
    )
    call_tool(
        BT,
        "write_graph_dsl",
        {"graph": {"refPath": f"{BP}:HidePoll"}, "code": hide_poll},
    )
    call_tool(BT, "compile_blueprint", {"blueprint": bp})
    print("ok: KeyInspect + HidePoll I-edge wired")


if __name__ == "__main__":
    main()

"""Delete /Game/ParagonRampage via Unreal MCP (asset-by-asset, then folder)."""
import json
import urllib.error
import urllib.request

SID_PATH = r"e:\Dungeon Core\tmp\mcp-sid.txt"
MCP_URL = "http://127.0.0.1:8000/mcp"
ASSET = "editor_toolset.toolsets.asset.AssetTools"
ROOT = "/Game/ParagonRampage"


def sid() -> str:
    return open(SID_PATH, encoding="utf-8").read().strip()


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
    with urllib.request.urlopen(req, timeout=120) as resp:
        raw = resp.read().decode()
    # MCP may return SSE or JSON
    if raw.startswith("data:"):
        lines = [ln[5:].strip() for ln in raw.splitlines() if ln.startswith("data:")]
        raw = lines[-1] if lines else raw
    payload = json.loads(raw)
    if "error" in payload:
        raise RuntimeError(payload["error"])
    result = payload.get("result", {})
    content = result.get("content", [])
    if content and isinstance(content[0], dict) and "text" in content[0]:
        inner = json.loads(content[0]["text"])
        return inner.get("structuredContent") or inner
    return result


def main() -> None:
    paths = call_tool(ASSET, "find_assets", {"folder_path": ROOT, "name": "", "recursive": True})[
        "returnValue"
    ]
    paths = sorted(set(paths), key=lambda p: p.count("/"), reverse=True)
    deleted = 0
    failed: list[str] = []
    for path in paths:
        ok = call_tool(ASSET, "delete", {"path": path}).get("returnValue")
        if ok:
            deleted += 1
        else:
            failed.append(path)
    folder_ok = call_tool(ASSET, "delete", {"path": ROOT}).get("returnValue")
    exists = call_tool(ASSET, "exists", {"path": ROOT}).get("returnValue")
    print(
        json.dumps(
            {
                "assets_found": len(paths),
                "assets_deleted": deleted,
                "failed_count": len(failed),
                "failed_sample": failed[:20],
                "folder_delete": folder_ok,
                "root_exists": exists,
            },
            indent=2,
        )
    )


if __name__ == "__main__":
    main()
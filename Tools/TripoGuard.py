"""PreToolUse for Claude Code and Codex. Never sends requests or stores inputs."""
import json
import re
import sys


def decision(event, client):
    name = event["tool_name"].lower()
    mcp = name.startswith("mcp__") and "tripo" in name
    args = event.get("tool_input", {})
    if not mcp:
        command = str(args.get("command", args.get("cmd", "")))
        if not re.search(r"(?i)(?:tripo3d\.ai|tripo\.ai|tripo[_-]?(?:api|sdk|mcp)|triposr\.client)", command):
            return None
        if not re.search(r"(?i)\b(?:curl|wget|invoke-webrequest|invoke-restmethod|irm|iwr|python\d*|node|npx|fetch|start-process|http|https)\b", command):
            return None
    if mcp and client == "claude" and event.get("permission_mode") in ("default", "acceptEdits", "plan"):
        return "ask"
    return "deny"


if __name__ == "__main__":
    try:
        result = decision(json.load(sys.stdin.buffer), sys.argv[1])
    except Exception:
        result = "deny"
    if result:
        print(json.dumps({"hookSpecificOutput": {
            "hookEventName": "PreToolUse",
            "permissionDecision": result,
            "permissionDecisionReason": (
                "Tripo: confirma pessoalmente esta chamada uma unica vez. Verifica quantidade e creditos."
                if result == "ask" else
                "Tripo bloqueado. Usa o MCP do Claude em modo manual com confirmacao do utilizador."
            )}}))

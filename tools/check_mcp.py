#!/usr/bin/env python3
"""Compare the agent sessions of an installed package with the source tree's pinned routes.

Requires a trusted, extracted package after disc setup. Does not store captures.
"""
import argparse
import base64
import json
from pathlib import Path
import subprocess

from mksf_mcp import presets

ROOT = Path(__file__).resolve().parents[1]


def verify(app, target, preset, case):
    calls = [("start", {"preset": preset}), ("screenshot", {}), ("state", {}),
             ("step", {"frames": 2, "p1": ["up", "cross"]}), ("step", {}), ("stop", {})]
    requests = [
        {"id": 1, "method": "initialize", "params": {"protocolVersion": "2025-06-18", "capabilities": {},
                                                    "clientInfo": {"name": "check_mcp", "version": "1"}}},
        {"method": "notifications/initialized"},
        {"id": 2, "method": "tools/list"},
    ]
    for i, (tool, arguments) in enumerate(calls, 3):
        requests.append({"id": i, "method": "tools/call", "params": {"name": tool, "arguments": arguments}})
    payload = "".join(json.dumps(dict(request, jsonrpc="2.0")) + "\n" for request in requests)
    python = next(app / name for name in ("python/python.exe", "python/bin/python3") if (app / name).is_file())
    command = [python, "-I", "-B", "-X", "utf8", app / "tools/mksf_mcp.py", "--edition", target]
    result = subprocess.run(command, input=payload.encode(), stdout=subprocess.PIPE, cwd=app.parent,
                            check=True, timeout=420)
    replies = [json.loads(line) for line in result.stdout.splitlines()]
    if [r.get("id") for r in replies] != list(range(1, len(requests))):
        raise ValueError("Missing or out-of-order MCP replies")
    if any("error" in r or r["result"].get("isError") for r in replies):
        raise ValueError("MCP request failed. Check setup and the installed build")
    if {item["name"] for item in replies[1]["result"]["tools"]} != {name for name, _ in calls}:
        raise ValueError("Unexpected tool list")
    contents = [r["result"]["content"] for r in replies[2:]]
    start, shot, state, press, release, stop = [json.loads(row[0]["text"]) for row in contents]
    image = contents[1][1]
    if image["mimeType"] != "image/png" or not base64.b64decode(image["data"], validate=True).startswith(b"\x89PNG\r\n\x1a\n"):
        raise ValueError("Missing PNG frame")
    frame, expected = case["frames"], case["expected"]
    if (start != state or state["target"] != target or state["frame"] != frame or
            state["cycles"] != expected["cycles"] or shot != {**state, "frame_sha256": expected["frame_sha256"]}):
        raise ValueError(f"{target} {preset} differs from the reference at frame {frame}")
    if (press["frame"] != frame + 2 or press["buttons"] != 0x4010 or release["frame"] != frame + 3 or
            release["buttons"] != 0 or stop != {"stopped": True}):
        raise ValueError("Unexpected pad, frame or stop reply")
    print(f"{target} {preset} OK  frame {frame}  cycles {state['cycles']}  {shot['frame_sha256']}", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--package", type=Path, required=True, help="Extracted folder containing the launcher and app")
    parser.add_argument("--edition", choices=("us", "p1999"), default="us", help="It has to be set up")
    parser.add_argument("--preset", help="Check one recorded route instead of the full edition")
    args = parser.parse_args()
    app, target = args.package.resolve() / "app", args.edition
    routes = {k: v for k, v in presets(target).items() if v}
    if args.preset is not None and args.preset not in routes:
        parser.error("Choose a recorded preset from " + ", ".join(routes))
    cases = json.loads((ROOT / "data" / f"runs-{target}.json").read_bytes())["cases"]
    if set(routes.values()) - {c["name"] for c in cases}:
        parser.error("A preset has no reference case")
    for preset, name in routes.items():
        if args.preset is None or preset == args.preset:
            verify(app, target, preset, next(c for c in cases if c["name"] == name))


if __name__ == "__main__":
    try:
        main()
    except (ValueError, OSError, KeyError, IndexError, TypeError, subprocess.SubprocessError) as error:
        raise SystemExit(f"MCP check failed: {error}") from error

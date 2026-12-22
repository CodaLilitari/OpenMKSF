#!/usr/bin/env python3
"""Control one private offline OpenMKSF player through MCP over standard I/O.

Run the packaged script after setup, or supply --target, --game, --exe and
--disc in a source build. Only the client that starts the server sets paths.
SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
"""
from __future__ import annotations

import argparse
import asyncio
import base64
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import zlib

ROOT = Path(__file__).resolve().parents[1]
# Isolated embedded Python (-I) has no application directory on its path.
sys.path.insert(0, str(ROOT if (ROOT / "edition.txt").is_file() else ROOT / "launcher"))
from disc_setup import digest, resolve_disc  # noqa: E402
from setup_game import cached, levels, player_command  # noqa: E402

PROTOCOLS = ("2025-11-25", "2025-06-18", "2025-03-26", "2024-11-05")
STEP_LIMIT = 7200
STEP_TIMEOUT = 120
START_TIMEOUT = 360
# In PSX_PAD_* bit order, as defined in psyq-recomp/runtime/devices.h.
BUTTONS = ("select", "l3", "r3", "start", "up", "right", "down", "left",
           "l2", "r2", "l1", "r1", "triangle", "circle", "cross", "square")


class BadInput(ValueError):
    """Client mistakes leave an existing paused player untouched."""


def presets(target):
    choices = {"boot": None, "movie": "movie-1200", "title": "title-6000"}
    if target == "us":
        choices["jax"] = "warehouse-16000"
    else:
        choices.update(jax="game-16000", sonya="sonya-16000")
    return choices


def tools(target):
    def obj(**fields):
        return {"type": "object", "properties": fields, "additionalProperties": False}

    def tool(name, description, schema):
        return {"name": name, "description": description, "inputSchema": schema}

    hold = dict(frames={"type": "integer", "minimum": 1, "maximum": STEP_LIMIT, "default": 1},
                p1={"type": "array", "items": {"type": "string", "enum": list(BUTTONS)}})
    return [
        tool("start", f"Launch a new offline {target} session paused at frame 1, or replay a recorded "
             "route to the movie (1200), title (6000) or gameplay (16000). This can take minutes.",
             obj(preset={"type": "string", "enum": list(presets(target)), "default": "boot"},
                 level={"type": "string", "enum": list(levels(target)),
                        "description": "Where a new game starts. Not with a preset that is already in one."})),
        tool("state", "Read the paused frame, cycles and last pad mask.", obj()),
        tool("step", "Hold p1 buttons for frames, or provide a sequence of up to 128 such holds. "
             "Maximum 7200 frames total. Omit p1 to release all buttons.",
             obj(**hold, sequence={"type": "array", "items": obj(**hold), "minItems": 1, "maxItems": 128})),
        tool("screenshot", "Read the paused game display as a PNG with state and raw PPM SHA-256.", obj()),
        tool("stop", "Close the session and discard its temporary files.", obj()),
    ]


def mask(buttons):
    if not isinstance(buttons, list) or any(key not in BUTTONS for key in buttons):
        raise BadInput("p1 must be an array of named PlayStation buttons.")
    return sum(1 << bit for bit, key in enumerate(BUTTONS) if key in buttons)


def steps(args):
    """Validate the entire call before sending any input to the child."""
    holds = args.get("sequence", [args])
    if "sequence" in args and len(args) != 1:
        raise BadInput("Use a sequence or a single hold.")
    if not isinstance(holds, list) or not 1 <= len(holds) <= 128:
        raise BadInput("Supply between 1 and 128 holds.")
    total, result = 0, []
    for hold in holds:
        if not isinstance(hold, dict) or hold.keys() - {"frames", "p1"}:
            raise BadInput("A hold accepts frames and p1.")
        n = hold.get("frames", 1)
        if type(n) is not int or n < 1 or n + total > STEP_LIMIT:
            raise BadInput("Use 1 to 7200 frames total per call.")
        total += n
        result.append((n, mask(hold.get("p1", []))))
    return result


def route(target, preset):
    """Play the edition's pinned script. Paused frame F has yet to poll input F."""
    choices = presets(target)
    if not isinstance(preset, str) or preset not in choices:
        raise BadInput(f"Choose a {target} preset from {', '.join(choices)}.")
    if preset == "boot":
        return []
    manifest = json.loads((ROOT / "data" / f"runs-{target}.json").read_bytes())
    case, = (item for item in manifest["cases"] if item["name"] == choices[preset])
    end = case["frames"]
    if not 1 < end <= 16000:
        raise ValueError("Invalid preset duration.")
    spans, cursor = [], 1

    def advance(stop, bits):
        nonlocal cursor
        if not cursor <= stop <= end:
            raise ValueError("Invalid or overlapping preset inputs.")
        while cursor < stop:
            n = min(STEP_LIMIT, stop - cursor)
            spans.append((n, bits))
            cursor += n

    if case["input"]:
        file = ROOT / case["input"]
        if file.resolve().parent != (ROOT / "runs").resolve() or file.suffix != ".txt":
            raise ValueError("Invalid preset input file.")
        for line in file.read_text(encoding="utf-8").splitlines():
            fields = line.partition("#")[0].split()
            if fields:
                first, keys, count = fields
                advance(int(first), 0)
                advance(cursor + int(count), mask(keys.split("+")))
    advance(end, 0)
    return spans


def native_path(path, folder, name):
    # Narrow fopen on Windows cannot reliably use non-ASCII command-line paths.
    if os.name != "nt" or str(path).isascii():
        return str(path)
    if path.drive.lower() == folder.drive.lower():
        relative = os.path.relpath(path, folder)
        if relative.isascii():
            return relative
    shutil.copyfile(path, folder / name)
    return name


def command(target, source, folder):
    """Check the chosen edition before each launch. Never invoke setup or the updater."""
    disc = json.loads((ROOT / "data" / f"disc-{target}.json").read_bytes())
    if source is None:
        local = os.environ.get("LOCALAPPDATA")
        if not local or not Path(local).is_absolute():
            raise ValueError("The local installation directory is unavailable.")
        game = Path(local) / "OpenMKSF" / target / "game"
        version = (ROOT / "build.txt").read_text(encoding="ascii").strip()
        if not version or not cached(game, disc, version):
            raise ValueError("Missing, damaged or outdated player. Run this edition's launcher first.")
        player, boot, image = game / "play.exe", game / Path(disc["boot"]["path"]).name, game / "disc.bin"
    else:
        player, boot, image = source
        if not player.is_file() or digest(boot) != disc["boot"]["sha256"]:
            raise ValueError("Choose the native player and matching boot executable for this edition.")
        image = resolve_disc(image, disc)
    # Use exactly the same stack and device settings as the normal launcher.
    args = player_command(player.parent, disc)
    args[0] = player
    args[1] = native_path(boot, folder, "boot.exe")
    args[3] = native_path(image, folder, "disc.bin")
    return [*args, "--agent-stdio"]


def png(ppm):
    """Encode the native RGB display without a screen grab or extra dependencies."""
    header = re.match(rb"P6\n([0-9]{1,4}) ([0-9]{1,4})\n255\n", ppm)
    if header is None:
        raise ValueError("Missing PPM header.")
    w, h = map(int, header.groups())
    pixels = ppm[header.end():]
    if not (1 <= w <= 1024 and 1 <= h <= 512 and len(pixels) == 3 * w * h):
        raise ValueError("Invalid PPM frame.")

    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data))

    info = struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)
    rows = b"".join(b"\x00" + pixels[i:i+3*w] for i in range(0, len(pixels), 3*w))
    return b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", info) + chunk(b"IDAT", zlib.compress(rows)) + chunk(b"IEND", b"")


class Session:
    def __init__(self, target, source=None):
        self.target, self.source = target, source
        self.proc = self.temp = None
        self.frame = 1

    async def close(self):
        child, self.proc = self.proc, None
        try:
            if child and child.returncode is None:
                try:
                    child.stdin.write(b"quit\n")
                    child.stdin.close()
                    await asyncio.wait_for(child.wait(), timeout=2)
                except (OSError, asyncio.TimeoutError):
                    if child.returncode is None:
                        child.kill()
                    await child.wait()
        finally:
            if self.temp:
                self.temp.cleanup()
                self.temp = None

    async def exchange(self, request, advance=0):
        self.proc.stdin.write((request + "\n").encode("ascii"))
        await self.proc.stdin.drain()
        line = await self.proc.stdout.readline()
        if not line.endswith(b"\n"):
            raise RuntimeError("Player exited. Rebuild the native player with --agent-stdio support.")
        state = json.loads(line)
        if not isinstance(state, dict) or "error" in state:
            raise RuntimeError("Player rejected the command.")
        if (any(type(state.get(key)) is not int or state[key] < 0 for key in ("frame", "cycles", "buttons"))
                or state["frame"] != self.frame + advance or state["buttons"] > 65535):
            raise RuntimeError("Unexpected player state or frame count.")
        self.frame = state["frame"]
        return {"target": self.target, **{k: state[k] for k in ("frame", "cycles", "buttons")}}

    async def call(self, name, args):
        if not isinstance(args, dict) or (name not in ("start", "step") and args):
            raise BadInput("Unexpected tool arguments.")
        if name == "stop":
            await self.close()
            return {"stopped": True}, None
        if name == "start":
            if self.proc:
                raise BadInput("Stop the running game before starting another.")
            if args.keys() - {"preset", "level"}:
                raise BadInput("Start accepts a preset and a level.")
            holds = route(self.target, args.get("preset", "boot"))
            level = args.get("level")
            if level is not None and level not in list(levels(self.target)):
                raise BadInput(f"Choose a {self.target} level from {', '.join(levels(self.target))}.")
            if level is not None and args.get("preset", "boot") not in ("boot", "movie", "title"):
                raise BadInput("This preset was recorded in the Warehouse. Choose a level with boot, movie or title.")
            self.temp = tempfile.TemporaryDirectory(prefix="openmksf-")
            cmd = command(self.target, self.source, Path(self.temp.name))
            cmd += ["--option", "level=" + level] if level else []
            self.proc = await asyncio.create_subprocess_exec(
                *cmd, cwd=self.temp.name, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                stderr=subprocess.DEVNULL, limit=4096,
                env=dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy"),
                creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0))
            self.frame = 1
            state = await self.exchange("state")
        elif not self.proc:
            raise BadInput("Call start first.")
        elif name == "state":
            return await self.exchange("state"), None
        elif name == "screenshot":
            path = Path(self.temp.name) / "agent.ppm"
            path.unlink(missing_ok=True)
            state = await self.exchange("shot")
            with path.open("rb") as file:
                ppm = file.read(1024 * 512 * 3 + 32)
            path.unlink()
            state["frame_sha256"] = hashlib.sha256(ppm).hexdigest()
            return state, png(ppm)
        else:
            holds = steps(args)
        for n, buttons in holds:
            state = await self.exchange(f"step {n} {buttons}", n)
        return state, None


async def dispatch(session, msg):
    def error(code, message):
        return {"error": {"code": code, "message": message}}

    method = msg["method"]
    params = msg.get("params", {})
    if not isinstance(params, dict):
        return error(-32602, "Expected an object.")
    if method == "initialize":
        version = params.get("protocolVersion")
        return {"result": {"protocolVersion": version if version in PROTOCOLS else PROTOCOLS[0],
                           "serverInfo": {"name": "openmksf", "version": "1.0.0"},
                           "capabilities": {"tools": {}}}}
    if method == "ping":
        return {"result": {}}
    if method == "tools/list":
        return {"result": {"tools": tools(session.target)}}
    if method != "tools/call":
        return error(-32601, "Unknown method.")
    name = params.get("name")
    if name not in [tool["name"] for tool in tools(session.target)]:
        return error(-32602, "Unknown tool.")
    try:
        timeout = START_TIMEOUT if name == "start" else STEP_TIMEOUT
        result, image = await asyncio.wait_for(session.call(name, params.get("arguments", {})), timeout)
        content = [{"type": "text", "text": json.dumps(result)}]
        if image:
            content.append({"type": "image", "mimeType": "image/png",
                            "data": base64.b64encode(image).decode("ascii")})
        return {"result": {"content": content}}
    except (ValueError, RuntimeError, OSError, asyncio.TimeoutError, KeyError, TypeError) as exc:
        if not isinstance(exc, BadInput):
            await session.close()
        if isinstance(exc, asyncio.TimeoutError):
            message = "Timed out. The player was stopped."
        elif isinstance(exc, OSError):
            message = "Cannot access the player, input files or session data. Check setup."
        else:
            message = str(exc)
        return {"result": {"isError": True, "content": [{"type": "text", "text": message}]}}


async def serve(session):
    try:
        for line in sys.stdin.buffer:
            try:
                msg = json.loads(line)
            except (ValueError, RecursionError):
                reply = {"id": None, "error": {"code": -32700, "message": "Parse error."}}
            else:
                if not isinstance(msg, dict) or msg.get("jsonrpc") != "2.0" or not isinstance(msg.get("method"), str):
                    reply = {"id": None, "error": {"code": -32600, "message": "Invalid request."}}
                elif "id" not in msg:
                    continue  # Notifications must never perform game actions.
                elif type(msg["id"]) not in (int, str):
                    reply = {"id": None, "error": {"code": -32600, "message": "Invalid id."}}
                else:
                    reply = {"id": msg["id"], **await dispatch(session, msg)}
            print(json.dumps({"jsonrpc": "2.0", **reply}), flush=True)
    finally:
        await session.close()


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--target", choices=("us", "p1999"))
    cli.add_argument("--game", type=Path, help="compiled native player with --agent-stdio support")
    cli.add_argument("--exe", type=Path, help="matching extracted PlayStation boot executable")
    cli.add_argument("--disc", type=Path, help="matching raw BIN or single-track CUE")
    args = cli.parse_args()
    files = (args.game, args.exe, args.disc)
    marker = ROOT / "edition.txt"
    if marker.is_file():
        target = marker.read_text(encoding="ascii").strip()
        if target not in ("us", "p1999") or args.target not in (None, target) or any(files):
            cli.error("Packaged mode uses only its own installed edition.")
        session = Session(target)
    else:
        if not all(files):
            cli.error("Supply --game, --exe and --disc for a source build.")
        session = Session(args.target or "us", tuple(path.resolve() for path in files))
    asyncio.run(serve(session))


if __name__ == "__main__":
    main()

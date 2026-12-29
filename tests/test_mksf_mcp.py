"""Disc-free tests for the offline MCP server and private player pipe."""
import asyncio
import base64
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest
from unittest import mock
import zlib

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import mksf_mcp as mcp  # noqa: E402
import psxhost  # noqa: E402

PPM = b"P6\n2 1\n255\n\n\x00\xff\x11\x22\x33"
FAKE_PLAYER = r"""
import json
import sys
import time
from pathlib import Path

assert sys.argv[1] == "--disc" and Path(sys.argv[2]).read_bytes() == b"disc"
assert sys.argv[3:8] == ["--stack", "0x801fff00", "--disable-device", "sio0,cdrom,gpu,mdec,spu,dma,irq,timers", "--agent-stdio"]
Path("options.txt").write_text(" ".join(sys.argv[8:]))
print("guest output", file=sys.stderr)
frame, buttons = 1, 0
for line in sys.stdin:
    command = line.strip()
    if command == "quit":
        break
    if command == "shot":
        with open("agent.ppm", "xb") as out:
            out.write(b"P6\n2 1\n255\n\n\x00\xff\x11\x22\x33")
    elif command.startswith("step "):
        count, buttons = map(int, command.split()[1:])
        if count == 333:
            time.sleep(10)
        if count == 334:
            break
        if count != 335:
            frame += count
    else:
        assert command == "state"
    print(json.dumps(dict(frame=frame, cycles=frame*123, buttons=buttons)), flush=True)
"""


def call(name, **arguments):
    return {"jsonrpc": "2.0", "id": 7, "method": "tools/call", "params": {"name": name, "arguments": arguments}}


def state(reply):
    return json.loads(reply["result"]["content"][0]["text"])


class Mcp(unittest.IsolatedAsyncioTestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory(prefix="offline player ")
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name).resolve()
        self.boot, self.disc = self.root / "fake boot.py", self.root / "source.bin"
        self.boot.write_text(FAKE_PLAYER, encoding="utf-8")
        self.disc.write_bytes(b"disc")
        self.source = (Path(sys.executable), self.boot, self.disc)
        (self.root / "data").mkdir()
        for target in ("us", "p1999"):
            name = f"disc-{target}.json"
            record = json.loads((ROOT / "data" / name).read_bytes())
            record["boot"]["sha256"] = mcp.digest(self.boot)
            record["image"].update(sha256=mcp.digest(self.disc), bytes=4)
            (self.root / "data" / name).write_text(json.dumps(record), encoding="utf-8")
            shutil.copy(ROOT / "data" / f"runs-{target}.json", self.root / "data")
        (self.root / "runs").mkdir()
        for run in ("warehouse-forward.txt", "p1999-start.txt", "p1999-sonya.txt"):
            shutil.copy(ROOT / "runs" / run, self.root / "runs")
        patch = mock.patch.object(mcp, "ROOT", self.root)
        patch.start()
        self.addCleanup(patch.stop)
        self.session = mcp.Session("us", self.source)
        self.addAsyncCleanup(self.session.close)

    async def send(self, name, **params):
        return await mcp.dispatch(self.session, call(name, **params))

    async def test_steps_and_screenshot_are_bound_to_one_paused_player(self):
        self.assertTrue((await self.send("state"))["result"]["isError"])
        self.assertEqual(state(await self.send("start"))["frame"], 1)
        folder = Path(self.session.temp.name)
        self.assertTrue((await self.send("start"))["result"]["isError"])
        held = state(await self.send("step", frames=4, p1=["right", "cross"]))
        self.assertEqual(held, {"frame": 5, "cycles": 615, "target": "us", "buttons": 0x4020})
        (folder / "agent.ppm").write_bytes(b"stale")
        reply = await self.send("screenshot")
        self.assertEqual(state(reply), {**held, "frame_sha256": hashlib.sha256(PPM).hexdigest()})
        content = reply["result"]["content"][1]
        self.assertEqual(content["mimeType"], "image/png")
        image = base64.b64decode(content["data"], validate=True)
        self.assertEqual(image[:8], b"\x89PNG\r\n\x1a\n")
        self.assertEqual(zlib.decompress(image[41:-16]), b"\0" + PPM[-6:])
        self.assertFalse((folder / "agent.ppm").exists())
        self.assertEqual(state(await self.send("state")), held)
        released = state(await self.send("step", sequence=[{"p1": ["start"]}, {"frames": 10}]))
        self.assertEqual((released["frame"], released["buttons"]), (16, 0))
        self.assertTrue(state(await self.send("stop"))["stopped"])
        self.assertFalse(folder.exists())
        self.assertEqual(state(await self.send("start", preset="movie"))["frame"], 1200)

    async def test_a_session_can_start_at_a_level(self):
        for target, level in (("us", "sewer-2"), ("p1999", "techno-club")):
            session = mcp.Session(target, self.source)
            self.addAsyncCleanup(session.close)
            start = next(tool for tool in mcp.tools(target) if tool["name"] == "start")
            self.assertIn(level, start["inputSchema"]["properties"]["level"]["enum"])
            reply = await mcp.dispatch(session, call("start", preset="title", level=level))
            self.assertEqual(state(reply)["frame"], 6000)
            self.assertEqual((Path(session.temp.name) / "options.txt").read_text(), f"--option level={level}")
            await session.close()
            self.assertEqual(state(await mcp.dispatch(session, call("start")))["frame"], 1)
            self.assertEqual((Path(session.temp.name) / "options.txt").read_text(), "")

    async def test_bad_inputs_do_not_start_or_advance(self):
        for params in ({"preset": "sonya"}, {"game": "other.exe"}, {"preset": ["boot"]}, {"level": "attic"}, {"level": ["sewers"]},
                       {"preset": "jax", "level": "sewers"}):
            self.assertTrue((await self.send("start", **params))["result"]["isError"])
            self.assertIsNone(self.session.proc)
        paused = state(await self.send("start", preset="title"))
        self.assertEqual(paused["frame"], 6000)
        for params in ({"p1": "start"}, {"p1": ["enter"]}, {"p1": [{}]}, {"frames": 0},
                       {"frames": True}, {"frames": 1.5}, {"frames": 7201}, {"p2": []},
                       {"sequence": []}, {"sequence": [{}] * 129}, {"sequence": [{}], "frames": 1},
                       {"sequence": [{"frames": 7200}, {}]}, {"sequence": [{"frames": 2}, {"bad": 3}]}):
            with self.subTest(params=params):
                self.assertTrue((await self.send("step", **params))["result"]["isError"])
        self.assertTrue((await self.send("screenshot", path="elsewhere"))["result"]["isError"])
        self.assertTrue((await self.send("stop", pid=7))["result"]["isError"])
        self.assertEqual(state(await self.send("state")), paused)

    async def test_pinned_routes_use_the_original_frame_numbers_and_controls(self):
        for target, hero, second in (("us", "jax", (6400, 0x4000)), ("p1999", "jax", (7000, 0x4000)),
                                     ("p1999", "sonya", (6800, 0x20))):
            cursor, presses = 1, []
            for n, bits in mcp.route(target, hero):
                self.assertTrue(1 <= n <= 7200)
                if bits:
                    presses.append((cursor, bits))
                cursor += n
            self.assertEqual(presses[:2], [(6200, 8), second])
            self.assertEqual(cursor, 16000)
        self.session.target = "p1999"
        played = state(await self.send("start", preset="sonya"))
        self.assertEqual((played["target"], played["frame"]), ("p1999", 16000))

    async def test_faults_discard_session_and_allow_restart(self):
        for n in (333, 334, 335):
            with self.subTest(n=n):
                await self.send("start")
                folder = Path(self.session.temp.name)
                with mock.patch.object(mcp, "STEP_TIMEOUT", 0.1 if n == 333 else 5):
                    self.assertTrue((await self.send("step", frames=n))["result"]["isError"])
                self.assertIsNone(self.session.proc)
                self.assertFalse(folder.exists())

    def test_install_receipt_version_disc_and_player_must_match(self):
        (self.root / "version.txt").write_text("v2")
        folder = self.root / "OpenMKSF" / "p1999" / "game"
        folder.mkdir(parents=True)
        for src, dst in ((self.boot, "PSX.EXE"), (self.disc, "disc.bin"), (self.boot, mcp.player()),
                         (self.disc, psxhost.SDL)):
            shutil.copy(src, folder / dst)
        receipt = {"version": "v1", "player": mcp.digest(self.boot), "sdl": mcp.digest(self.disc)}
        path = folder / "installed.json"
        with mock.patch.dict(os.environ, LOCALAPPDATA=str(self.root), XDG_DATA_HOME=str(self.root)):
            path.write_text(json.dumps(receipt))
            with self.assertRaisesRegex(ValueError, "launcher"):
                mcp.command("p1999", None, self.root)
            receipt["version"] = "v2"
            path.write_text(json.dumps(receipt))
            self.assertEqual(mcp.command("p1999", None, self.root)[0], folder / mcp.player())
            with self.assertRaises(ValueError):
                mcp.command("us", None, self.root)
            for name in ("disc.bin", mcp.player(), "PSX.EXE", psxhost.SDL):
                original = (folder / name).read_bytes()
                (folder / name).write_bytes(bytes(len(original)))
                with self.assertRaises(ValueError):
                    mcp.command("p1999", None, self.root)
                (folder / name).write_bytes(original)

    def test_protocol_notifications_errors_and_eof_cleanup(self):
        tools = self.root / "tools"
        tools.mkdir()
        shutil.copy(ROOT / "tools" / "mksf_mcp.py", tools)
        (self.root / "launcher").mkdir()
        for name in ("setup_game.py", "disc_setup.py", "levels.tsv"):
            shutil.copy(ROOT / "launcher" / name, self.root / "launcher")
        (self.root / "psyq-recomp/tools").mkdir(parents=True)
        shutil.copy(psxhost.__file__, self.root / "psyq-recomp/tools")
        note = call("step", frames=12)
        del note["id"]
        init = {"jsonrpc": "2.0", "id": 1, "method": "initialize", "params": {"protocolVersion": "2025-06-18"}}
        requests = [init, dict(init, method="tools/list"), dict(init, method="unknown"), call("start"),
                    note, call("state"), call("unrecognized")]
        payload = "bad json\n" + "".join(json.dumps(x) + "\n" for x in requests)
        command = [sys.executable, "-I", "-B", tools / "mksf_mcp.py", "--target", "us",
                   "--game", self.source[0], "--exe", self.boot, "--disc", self.disc]
        result = subprocess.run(command, input=payload, timeout=15, capture_output=True, text=True, check=True,
                                env=dict(os.environ, TEMP=str(self.root), TMPDIR=str(self.root), TMP=str(self.root)))
        replies = [json.loads(line) for line in result.stdout.splitlines()]
        self.assertEqual(len(replies), 7)
        self.assertTrue(all(item["jsonrpc"] == "2.0" for item in replies))
        self.assertEqual(replies[0]["error"]["code"], -32700)
        self.assertEqual(replies[1]["result"]["protocolVersion"], "2025-06-18")
        self.assertEqual([t["name"] for t in replies[2]["result"]["tools"]],
                         ["start", "state", "step", "screenshot", "stop"])
        self.assertEqual(replies[3]["error"]["code"], -32601)
        self.assertEqual(state(replies[4]), state(replies[5]))
        self.assertEqual(replies[6]["error"]["code"], -32602)
        self.assertFalse(list(self.root.glob("openmksf-*")))

    def test_invalid_screenshot(self):
        for data in (b"", PPM[:-1], PPM + b"x", b"P6\n0 2\n255\n"):
            with self.assertRaises(ValueError):
                mcp.png(data)

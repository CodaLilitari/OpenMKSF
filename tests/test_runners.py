"""Synthetic runner results and temporary files. No game data, SDL or compiler needed."""
from __future__ import annotations

import hashlib
import io
import json
import subprocess
import sys
import tempfile
import unittest
import wave
from contextlib import redirect_stderr, redirect_stdout
from pathlib import Path
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import build_headless  # noqa: E402
import check_runs  # noqa: E402
import wander  # noqa: E402


REPORT = """stop: budget used up at 80010000 (function 80010000)
  3 frames run
virtual time: 123 cycles, 3 frames
CD-ROM: 2 sectors read, 0 XA audio sectors played (direct disc)
MDEC: 0 macroblocks decoded, 0 words in, 0 words out
SPU: 32 samples mixed, 0 voices keyed on
"""
FRAME = b"P6\n1 1\n255\n\x01\x02\x03"


def result(code=6, report=REPORT, frame=FRAME, sound=True):
    """Fake a runner invocation, writing only the outputs specified for this case."""
    def run(command, **kwargs):
        def path(option):
            return Path(command[command.index(option) + 1])

        if report is not None:
            path("--report").write_text(report, encoding="utf-8")
        if "--frame" in command and frame is not None:
            path("--frame").write_bytes(frame)
        if "--sound" in command and sound:
            with wave.open(str(path("--sound")), "wb") as wav:
                wav.setparams((2, 2, 44100, 0, "NONE", "not compressed"))
                wav.writeframes(bytes(4 * 32))
        return subprocess.CompletedProcess(command, code, "", "runner diagnostic")
    return run


class RunnerTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.data = self.root / "data"
        self.data.mkdir()
        self.manifest = self.data / "runs-us.json"
        self.manifest.write_text(json.dumps({"cases": [
            {"name": "movie", "frames": 3}, {"name": "game", "frames": 3, "sound": True},
        ]}), encoding="utf-8")
        (self.data / "disc-us.json").write_text('{"system_cnf":{"STACK":"801fff00"}}', encoding="utf-8")

    def check(self, *runs, args=()):
        pending = iter(runs)

        def invoke(command, **kwargs):
            if command[0] == sys.executable:
                return subprocess.CompletedProcess(command, 0)
            return next(pending)(command, **kwargs)

        argv = ["check_runs.py", "--exe", "fixture", "--disc", "fixture", *args]
        self.log = io.StringIO()
        with (patch.object(sys, "argv", argv), patch.object(check_runs, "ROOT", self.root),
              patch.object(subprocess, "run", invoke), redirect_stderr(self.log), redirect_stdout(self.log)):
            return check_runs.main()

    def test_stale_files_cannot_pass_or_replace_references(self):
        self.assertEqual(self.check(result(), result(), args=["--update"]), 0)
        self.assertEqual(self.check(result(), result()), 0)
        before = self.manifest.read_bytes()
        bad = result(2, report=None, frame=None, sound=False)
        self.assertNotEqual(self.check(bad, args=["--case", "movie", "--disable-device", "BAD"]), 0)
        self.assertIn("runner diagnostic", self.log.getvalue())
        changed = result(report=REPORT.replace("123 cycles", "456 cycles"))
        self.assertNotEqual(self.check(changed, bad, args=["--update"]), 0)
        self.assertEqual(self.manifest.read_bytes(), before)
        self.assertNotEqual(self.check(result(report=None), args=["--case", "game"]), 0)
        self.assertIn("report.txt", self.log.getvalue())

    def test_update_rejects_wrong_exit_even_with_complete_outputs(self):
        before = self.manifest.read_bytes()
        for code in (0, 1, 2, 3, 4, 5, 7, 64, 70, -1):
            with self.subTest(code=code):
                self.assertNotEqual(self.check(result(code), args=["--case", "movie", "--update"]), 0)
                self.assertEqual(self.manifest.read_bytes(), before)

    def test_incomplete_run_cannot_be_recorded(self):
        before = self.manifest.read_bytes()
        for name, run in {
            "no report": result(report=None),
            "wrong stop": result(report=REPORT.replace("budget used up", "program ended")),
            "early stop": result(report=REPORT.replace("3 frames", "2 frames")),
            "missing counter": result(report=REPORT.split("SPU:")[0]),
            "malformed counter": result(report=REPORT.replace("2 sectors", "? sectors")),
            "no frame": result(frame=None),
            "truncated frame": result(frame=FRAME[:-1]),
            "no sound": result(sound=False),
            "short sound": result(report=REPORT.replace("32 samples", "64 samples")),
        }.items():
            with self.subTest(name=name):
                self.assertNotEqual(self.check(run, args=["--case", "game", "--update"]), 0)
                self.assertEqual(self.manifest.read_bytes(), before)

    def test_prototype_stack_selected_case_and_hash_mismatch(self):
        (self.data / "disc-p1999.json").write_text('{"boot":{"s_addr":"0x801ffff0"}}', encoding="utf-8")
        self.manifest.rename(self.data / "runs-p1999.json")
        args = ["--target", "p1999", "--case", "movie"]

        def verify(command, **kwargs):
            self.assertIn("mksf-headless-p1999", command[0])
            self.assertIn("0x801fff00", command)
            return result()(command, **kwargs)

        self.assertEqual(self.check(verify, args=args + ["--update"]), 0)
        self.assertEqual(self.check(verify, args=args), 0)
        self.assertNotEqual(self.check(result(frame=FRAME[:-1] + b"X"), args=args), 0)
        self.assertIn("frame_sha256", self.log.getvalue())

    def test_level_cases_pass_options_and_run_side_by_side(self):
        names = ["sewers", "towers", "gateway"]
        manifest = self.data / "levels-us.json"
        manifest.write_text(json.dumps({"cases": [
            {"name": name, "frames": 3, "options": {"level": name}} for name in names]}), encoding="utf-8")
        frames = {name: FRAME[:-1] + bytes([n]) for n, name in enumerate(names)}

        def by_level(command, **kwargs):   # whichever case comes first gets its own frame
            level = command[command.index("--option") + 1].removeprefix("level=")
            return result(frame=frames[level])(command, **kwargs)

        args = ["--set", "levels", "--jobs", "3"]
        self.assertEqual(self.check(*[by_level] * 3, args=args + ["--update"]), 0)
        recorded = json.loads(manifest.read_text(encoding="utf-8"))["cases"]
        self.assertEqual([c["name"] for c in recorded], names)
        self.assertEqual([c["expected"]["frame_sha256"] for c in recorded],
                         [hashlib.sha256(frames[name]).hexdigest() for name in names])
        self.assertEqual(self.check(*[by_level] * 3, args=args), 0)
        frames["towers"] = FRAME
        self.assertNotEqual(self.check(*[by_level] * 3, args=args), 0)
        self.assertIn("towers: FAIL\n  frame_sha256", self.log.getvalue())
        self.assertIn("gateway: ok", self.log.getvalue())

    def test_wander_keeps_what_repeats_a_run_that_stops(self):
        (self.data / "levels-us.json").write_text(json.dumps({"disable_devices": ["gpu"], "cases": [
            {"options": {"level": "sewers"}}, {"options": {"level": "towers"}}, {"input": "route.txt"}]}), encoding="utf-8")

        def run(command, **kwargs):
            if command[0] == sys.executable:
                return subprocess.CompletedProcess(command, 0)
            if "level=sewers" in command:
                return result()(command, **kwargs)
            stop = "stop: error at 80012345 (function 80012300)\n  call to 0\n  called from: 80011111\nvirtual time: "
            return result(4, report=stop)(command, **kwargs)

        def go(*args):
            self.log = io.StringIO()
            argv = ["wander.py", "--exe", "fixture", "--disc", "fixture", "--frames", "300", *args]
            with (patch.object(sys, "argv", argv), patch.object(wander, "ROOT", self.root),
                  patch.object(subprocess, "run", run), redirect_stderr(self.log), redirect_stdout(self.log)):
                return wander.main()

        self.assertEqual(go("--seeds", "2-3", "--jobs", "2"), 1)
        for line in ("sewers, seed 3: ok", "towers, seed 2: stop: error at 80012345", "  called from: 80011111",
                     "4 runs, 2 stopped"):
            self.assertIn(line, self.log.getvalue())
        kept = {path.name for path in (self.root / "build/wander").iterdir()}
        self.assertEqual(kept, {f"us-towers-{seed}.{kind}" for seed in (2, 3) for kind in ("txt", "report", "ppm")})
        self.assertEqual((self.root / "build/wander/us-towers-3.txt").read_text(encoding="utf-8"), wander.script("us", 3, 300))
        self.assertNotEqual(wander.script("us", 2, 300), wander.script("us", 3, 300))
        self.assertEqual(go("--levels", "sewers"), 0)
        with self.assertRaises(SystemExit):
            go("--levels", "garage")
        self.assertIn("levels: sewers towers", self.log.getvalue())

    def test_launchers_distinguish_guest_stops_from_errors(self):
        report = self.root / "last.txt"
        report.write_text(REPORT, encoding="utf-8")

        def launch(run, windowed=False):
            with patch.object(subprocess, "run", run), redirect_stderr(io.StringIO()), redirect_stdout(io.StringIO()):
                return build_headless.run_guest(["runner"], None if windowed else report, windowed=windowed)

        for windowed in (True, False):
            with self.subTest(windowed=windowed):
                for code in (1, 2, 5, 6, 64, 70):
                    self.assertEqual(launch(result(code, report=None), windowed), code)
                for code, reason in [(1, "waiting on a device"), (2, "spinning on memory"),
                                     (5, "program ended"), (6, "budget used up")]:
                    self.assertEqual(launch(result(code, REPORT.replace("budget used up", reason)), windowed), 0)
                self.assertNotEqual(launch(result(2, REPORT), windowed), 0)
                self.assertEqual(launch(result(4, REPORT.replace("budget used up", "error")), windowed), 4)
        self.assertIn("stop: error", report.read_text(encoding="utf-8"))
        self.assertEqual(launch(result(0, report=None), True), 0)
        self.assertNotEqual(launch(result(0, REPORT.replace("budget used up", "none")), True), 0)


if __name__ == "__main__":
    unittest.main()

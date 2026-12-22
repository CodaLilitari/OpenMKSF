#!/usr/bin/env python3
"""Run the pinned scripted runs (data/<set>-<target>.json) and compare them with the recorded references.

    python -B tools/check_runs.py --exe ../psx-work/extracted/SLUS_008.24 --disc "../psx-work/Mortal Kombat - Special Forces (USA).bin"
    python -B tools/check_runs.py --target p1999 --exe ../proto-1999/extracted/PSX.EXE --disc "../proto-1999/disc/Mortal Kombat SF S Prototype.bin"

Builds the headless runner (tools/build_headless.py, without --run), then runs each case straight
from the built binary into build/check-runs[-<target>]/<case>/. A case passes when it reaches its
frame budget and the fresh frame, optional sound and report counters match the manifest. The runs
are deterministic, so the same references hold on Windows and Linux; the frames and sound
themselves are game material and stay under build/, only their hashes are committed.

There are two sets of cases. "runs" is the short one to repeat after every change. --set levels starts
the game at every level of its list and wanders there; it takes a while, so --jobs N runs N at a time.

--update records the values just produced as the new references (after an intended behaviour
change; say why in the commit) only if all selected cases completed. --case NAME runs one case.
Exit status 0 when every case run matches (or was recorded).
"""
import argparse
import hashlib
import json
import platform
import re
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
FIELDS = ["stop", "cycles", "sectors_read", "xa_played", "macroblocks", "samples_mixed", "voices_keyed"]


def parse_report(text: str) -> dict:
    def fields(pattern: str) -> tuple[str, ...]:
        match = re.search("^" + pattern, text, re.M)
        if not match:
            raise ValueError(f"missing or malformed {pattern.split(':')[0]} in report.txt")
        return match.groups()

    stop, = fields(r"stop: (.*?) at [0-9a-f]{8}\b")
    cycles, frames = fields(r"virtual time: (\d+) cycles, (\d+) frames\b")
    sectors, xa = fields(r"CD-ROM: (\d+) sectors read, (\d+) XA audio sectors played\b")
    macroblocks, = fields(r"MDEC: (\d+) macroblocks decoded\b")
    samples, voices = fields(r"SPU: (\d+) samples mixed, (\d+) voices keyed on\b")
    return dict(stop=stop, cycles=int(cycles), frames=int(frames), sectors_read=int(sectors),
                xa_played=int(xa), macroblocks=int(macroblocks), samples_mixed=int(samples),
                voices_keyed=int(voices))


def collect_outputs(folder: Path, case: dict) -> dict:
    """Require complete outputs from the current run, including when recording new references."""
    got = parse_report((folder / "report.txt").read_text(encoding="utf-8", errors="replace"))
    frames = got.pop("frames")  # already stored in the case
    if got["stop"] != "budget used up" or frames != case["frames"] or not got["cycles"]:
        raise ValueError(f"expected frame budget {case['frames']}, got {got['stop']} at {frames} frames "
                         f"({got['cycles']} cycles)")
    # The raw P6 frame and stereo PCM WAV layouts are fixed by gpu.c and headless.c.
    frame = (folder / "frame.ppm").read_bytes()
    header = re.match(rb"P6\n([1-9]\d*) ([1-9]\d*)\n255\n", frame)
    if not header or len(frame) != header.end() + 3 * int(header[1]) * int(header[2]):
        raise ValueError("missing or incomplete P6 image in frame.ppm")
    got["frame_sha256"] = hashlib.sha256(frame).hexdigest()
    if case.get("sound"):
        sound = (folder / "sound.wav").read_bytes()
        size = 4 * got["samples_mixed"]
        if (len(sound) != 44 + size or sound[:4] != b"RIFF" or sound[8:16] != b"WAVEfmt "
                or sound[36:40] != b"data" or int.from_bytes(sound[40:44], "little") != size):
            raise ValueError("invalid sound.wav or length differs from the SPU sample count")
        got["sound_sha256"] = hashlib.sha256(sound).hexdigest()
    return got


def run_case(command: list[str], case: dict, out: Path) -> dict:
    out.mkdir(parents=True, exist_ok=True)
    # Leave the last completed run intact on failure. Never use it as evidence for this run.
    with tempfile.TemporaryDirectory(dir=out) as tmp:
        folder = Path(tmp)
        files = ["report.txt", "frame.ppm"]
        command += ["--frames", str(case["frames"]), "--frame", str(folder / "frame.ppm"),
                    "--report", str(folder / "report.txt")]
        if case.get("sound"):
            files.append("sound.wav")
            command += ["--sound", str(folder / "sound.wav")]
        result = subprocess.run(command, capture_output=True, text=True, errors="replace")
        if result.returncode != 6:  # PSX_STOP_BUDGET. Earlier stops cannot be recorded as references.
            detail = result.stderr.strip() or result.stdout.strip()
            raise ValueError(f"runner exited {result.returncode}, expected 6 (frame budget)\n{detail}".rstrip())
        got = collect_outputs(folder, case)
        for name in files:
            (folder / name).replace(out / name)
        return got


def compare(case: dict, got: dict) -> list[str]:
    expected = case.get("expected")
    if not expected:
        return ["no references recorded; run with --update once"]
    return [f"{f}: expected {expected.get(f)!r}, got {got.get(f)!r}"
            for f in FIELDS + ["frame_sha256"] + (["sound_sha256"] if case.get("sound") else [])
            if expected.get(f) != got.get(f)]


def write_manifest(path: Path, manifest: dict) -> None:
    # Stage alongside the manifest so the replacement is atomic on both Windows and Linux.
    with tempfile.TemporaryDirectory(dir=path.parent) as tmp:
        staged = Path(tmp) / path.name
        staged.write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8", newline="\n")
        staged.replace(path)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--exe", required=True, help="the boot executable extracted from your disc")
    parser.add_argument("--disc", required=True, help="your disc's .bin (raw 2352-byte sectors)")
    parser.add_argument("--target", default="us",
                        help="which build's cases to check: us (default) or p1999")
    parser.add_argument("--set", default="runs", choices=["runs", "levels"], dest="which",
                        help="which cases: runs (default, data/runs-<target>.json) or levels (data/levels-<target>.json)")
    parser.add_argument("--case", help="run only this case")
    parser.add_argument("--jobs", type=int, default=1, metavar="N", help="cases to run at the same time (default 1)")
    parser.add_argument("--disable-device", help="comma-separated device models to switch off (overrides manifest)")
    parser.add_argument("--update", action="store_true", help="record the produced values as the references")
    args = parser.parse_args()

    if args.jobs < 1:
        parser.error("--jobs needs a number from 1")
    manifest_path = ROOT / "data" / f"{args.which}-{args.target}.json"
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    cases = manifest["cases"]
    if args.case:
        cases = [c for c in cases if c["name"] == args.case]
        if not cases:
            print(f"no case named {args.case} in {manifest_path}")
            return 2

    build = subprocess.run([sys.executable, "-B", str(ROOT / "tools" / "build_headless.py"),
                            "--target", args.target, "--exe", args.exe, "--disc", args.disc])
    if build.returncode != 0:
        return build.returncode

    suffix = "" if args.target == "us" else f"-{args.target}"
    binary = ROOT / "build" / (f"mksf-headless{suffix}.exe" if platform.system() == "Windows"
                                else f"mksf-headless{suffix}")
    disc = json.loads((ROOT / "data" / f"disc-{args.target}.json").read_text(encoding="utf-8"))
    stack = "0x" + ((disc.get("system_cnf") or {}).get("STACK")
                    or f"{int(disc['boot']['s_addr'], 16) - 0xF0:08x}")

    def attempt(case: dict) -> dict | Exception:
        command = [str(binary), args.exe, "--stack", stack, "--disc", args.disc]
        if case.get("input"):
            command += ["--input", str(ROOT / case["input"])]
        for name, value in case.get("options", {}).items():
            command += ["--option", f"{name}={value}"]
        disabled = args.disable_device if args.disable_device is not None else manifest.get("disable_devices")
        if disabled:
            command += ["--disable-device", ",".join(disabled) if isinstance(disabled, list) else disabled]
        try:
            return run_case(command, case, ROOT / "build" / f"check-runs{suffix}" / case["name"])
        except (OSError, ValueError) as error:
            return error

    failures = 0
    with ThreadPoolExecutor(args.jobs) as pool:
        for case, got in zip(cases, pool.map(attempt, cases)):
            if isinstance(got, Exception):
                print(f"{case['name']}: FAIL ({got})", file=sys.stderr, flush=True)
                failures += 1
            elif args.update:
                case["expected"] = got
                print(f"{case['name']}: ready ({got['cycles']} cycles, frame {got['frame_sha256'][:12]}...)", flush=True)
            elif diffs := compare(case, got):
                failures += 1
                print("\n  ".join([f"{case['name']}: FAIL", *diffs]), flush=True)
            else:
                print(f"{case['name']}: ok ({got['cycles']} cycles, {case['frames']} frames)", flush=True)

    if args.update:
        if failures:
            print(f"{manifest_path.relative_to(ROOT)} unchanged: {failures} failed case(s)", file=sys.stderr)
            return 1
        write_manifest(manifest_path, manifest)
        print(f"wrote {manifest_path.relative_to(ROOT)}")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())

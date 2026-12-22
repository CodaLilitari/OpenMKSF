#!/usr/bin/env python3
"""Start the game at each level and wander about at random, to find what stops it.

    python -B tools/wander.py --exe ../psx-work/extracted/SLUS_008.24 --disc "../psx-work/Mortal Kombat - Special Forces (USA).bin" --jobs 2
    python -B tools/wander.py --target p1999 --exe ../proto-1999/extracted/PSX.EXE --disc "../proto-1999/disc/Mortal Kombat SF S Prototype.bin" --levels dock,hotel --seeds 5-8

Builds the headless runner, then makes one run for every level and seed. A seed always gives the same buttons,
and the runs are deterministic, so whatever a run finds can be repeated. What it prints for a run that the game
did not survive is the reason and the files kept under build/wander/: the controller script, the report and the
last picture. The script goes to tools/build_headless.py as --input, with the same --option level=NAME.

--write FILE only writes the first seed's script, which is how runs/wander-us.txt and runs/wander-p1999.txt were
made (tools/check_runs.py --set levels).
"""
import argparse
import json
import platform
import random
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
# From power-on to standing in a level: (frame, buttons, how long). The walk starts at the last frame.
START = {
    "us": ([(6200, "start", 10), (6400, "cross", 10)], 6900),
    "p1999": ([(6200, "start", 10)] + [(frame, "cross", 6) for frame in range(6600, 8800, 40)], 9000),
}
MOVES = ["up"] * 3 + "down left right up+left up+right down+left down+right".split()
ACTIONS = ["", "", "cross", "cross cross triangle", "square", "square square", "circle", "triangle up+triangle",
           "r2+up r2+up", "r1", "l1", "l2 square"]


def script(target: str, seed: int, frames: int) -> str:
    """An --input file: into the level, then `frames` frames of walking, fighting and pressing things."""
    holds, now = START[target]
    lines = [f"{frame} {buttons} {count}" for frame, buttons, count in holds]
    rng, end = random.Random(seed), now + frames
    while now < end:
        walk = [(rng.choice(MOVES), rng.choice([20, 40, 60, 90]))]
        for buttons, count in walk + [(b, 6) for b in rng.choice(ACTIONS).split()]:
            if now + count > end:
                return "\n".join(lines) + "\n"
            lines.append(f"{now} {buttons} {count}")
            now += count + (0 if count > 6 else 14)
    return "\n".join(lines) + "\n"


def numbers(text: str) -> list[int]:
    first, _, last = text.partition("-")
    return list(range(int(first), int(last or first) + 1))


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--exe", help="the boot executable extracted from your disc")
    parser.add_argument("--disc", help="your disc's .bin (raw 2352-byte sectors)")
    parser.add_argument("--target", default="us", choices=sorted(START), help="which build: us (default) or p1999")
    parser.add_argument("--levels", default="all", help="names from docs/levels.md with commas between, or all (default)")
    parser.add_argument("--seeds", default="1", help="a number or a range such as 1-8 (default 1)")
    parser.add_argument("--frames", type=int, default=4000, help="how long to wander (default 4000)")
    parser.add_argument("--jobs", type=int, default=1, help="runs to make at the same time (default 1)")
    parser.add_argument("--write", metavar="FILE", help="write the first seed's script here and stop")
    args = parser.parse_args()
    seeds = numbers(args.seeds)
    total = START[args.target][1] + args.frames
    if args.write:
        made = f"--target {args.target} --seeds {seeds[0]} --frames {args.frames} --write {args.write}"
        text = (f"# Into a level, then {args.frames} frames of walking, fighting and pressing things at random.\n"
                f"# Made by tools/wander.py {made}\n#   --option level=NAME --input {args.write} --frames {total}\n")
        Path(args.write).write_text(text + script(args.target, seeds[0], args.frames), encoding="utf-8", newline="\n")
        return 0
    if not args.exe or not args.disc:
        parser.error("--exe and --disc are needed to run the game")

    build = subprocess.run([sys.executable, "-B", str(ROOT / "tools" / "build_headless.py"),
                            "--target", args.target, "--exe", args.exe, "--disc", args.disc])
    if build.returncode != 0:
        return build.returncode
    suffix = "" if args.target == "us" else f"-{args.target}"
    binary = ROOT / "build" / f"mksf-headless{suffix}{'.exe' if platform.system() == 'Windows' else ''}"
    manifest = json.loads((ROOT / "data" / f"levels-{args.target}.json").read_text(encoding="utf-8"))
    base = [str(binary), args.exe, "--stack", "0x801fff00", "--disc", args.disc,
            "--disable-device", ",".join(manifest["disable_devices"])]
    known = [case["options"]["level"] for case in manifest["cases"] if "options" in case]
    levels = known if args.levels == "all" else args.levels.split(",")
    if set(levels) - set(known):
        parser.error(f"levels: {' '.join(known)}")
    out = ROOT / "build" / "wander"
    out.mkdir(parents=True, exist_ok=True)

    def attempt(run: tuple[str, int]) -> str | None:
        level, seed = run
        files = out / f"{args.target}-{level}-{seed}"
        keep = {name: files.with_suffix(f".{name}") for name in ("txt", "report", "ppm")}
        keep["txt"].write_text(script(args.target, seed, args.frames), encoding="utf-8", newline="\n")
        code = subprocess.run([*base, "--option", f"level={level}", "--input", str(keep["txt"]),
                               "--frames", str(total),
                               "--report", str(keep["report"]), "--frame", str(keep["ppm"])],
                              capture_output=True).returncode
        if code == 6:                                    # the frame budget: the game was still going
            for path in keep.values():
                path.unlink(missing_ok=True)
            return None
        report = keep["report"].read_text(encoding="utf-8", errors="replace") if keep["report"].exists() else ""
        reason = re.search(r"^stop: .*(?:\n  .*)*", report, re.M)
        return f"{reason[0] if reason else f'exit {code}, no report'}\n  kept: {keep['txt'].relative_to(ROOT)}"

    runs = [(level, seed) for level in levels for seed in seeds]
    stopped = 0
    with ThreadPoolExecutor(max(args.jobs, 1)) as pool:
        for (level, seed), problem in zip(runs, pool.map(attempt, runs)):
            print(f"{level}, seed {seed}: {problem or 'ok'}", flush=True)
            stopped += problem is not None
    print(f"{len(runs)} runs, {stopped} stopped")
    return 1 if stopped else 0


if __name__ == "__main__":
    sys.exit(main())

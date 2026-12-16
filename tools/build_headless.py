#!/usr/bin/env python3
"""Recompile SLUS_008.24, build the headless runner, and run it.

    python -B tools/build_headless.py --exe ../psx-work/extracted/SLUS_008.24 --run

1. checks the executable against data/disc-us.json (the US disc's SLUS_008.24);
2. recompiles it with psyq-recomp into generated/slus_00824/ (never committed: it is derived
   from the game), using config/slus_00824.json;
3. compiles the generated C, psyq-recomp's runtime and src/ into build/mksf-headless;
4. with --run, runs it with the stack SYSTEM.CNF names, writing build/report.txt and, with
   --trace, every BIOS call and register access.

Needs Python 3.10+ and a C11 compiler (gcc or clang; on Windows, MSYS2's mingw-w64 gcc).
"""
from __future__ import annotations

import argparse
import concurrent.futures
import hashlib
import json
import os
import platform
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
RUNTIME_SOURCES = ["cpu.c", "memory.c", "bios.c", "gte.c", "headless.c"]


def toolkit() -> Path:
    for candidate in (ROOT / "psyq-recomp", ROOT.parent / "psyq-recomp"):
        if (candidate / "recomp" / "psxrecomp.py").exists():
            return candidate
    raise SystemExit("psyq-recomp not found: run `git submodule update --init`, or put it next to OpenMKSF")


def compile_one(cc: str, flags: list[str], source: Path, obj: Path, newest_header: float) -> str | None:
    if obj.exists() and obj.stat().st_mtime >= max(source.stat().st_mtime, newest_header):
        return None
    result = subprocess.run([cc, *flags, "-c", str(source), "-o", str(obj)], capture_output=True, text=True)
    if result.returncode:
        return f"{source.name}:\n{result.stderr}"
    return None


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--exe", required=True, help="SLUS_008.24 extracted from your disc (tools/mksf_disc.py)")
    parser.add_argument("--cc", default=os.environ.get("CC", "gcc"))
    parser.add_argument("--opt", default="-O1", help="optimisation for the generated C (default -O1)")
    parser.add_argument("--jobs", type=int, default=os.cpu_count() or 2)
    parser.add_argument("--run", action="store_true", help="run it after building")
    parser.add_argument("--trace", help="with --run: write every BIOS call and register access here")
    parser.add_argument("--waits", type=int, default=0, help="with --run: waits to log and run past before stopping")
    parser.add_argument("--budget", type=int, default=0, help="with --run: stop after this many backward branches")
    parser.add_argument("--force", action="store_true", help="build even if the executable's hash is not the known one")
    args = parser.parse_args(argv)

    disc = json.loads((ROOT / "data" / "disc-us.json").read_text(encoding="utf-8"))
    exe = Path(args.exe)
    digest = hashlib.sha256(exe.read_bytes()).hexdigest()
    if digest != disc["boot"]["sha256"] and not args.force:
        raise SystemExit(f"{exe}: sha256 {digest} is not the US SLUS_008.24 ({disc['boot']['sha256']}); "
                         "use --force to build anyway")
    kit = toolkit()
    generated = ROOT / "generated" / "slus_00824"
    build = ROOT / "build"
    objects_dir = build / "obj"
    objects_dir.mkdir(parents=True, exist_ok=True)

    subprocess.run([sys.executable, "-B", str(kit / "recomp" / "psxrecomp.py"), str(exe), "--out", str(generated),
                    "--config", str(ROOT / "config" / "slus_00824.json")], check=True)

    flags = ["-std=c11", "-fwrapv", "-fno-strict-aliasing", "-g", "-I", str(kit / "runtime"), "-I", str(generated)]
    jobs = [(source, objects_dir / f"gen_{source.stem}.o", flags + [args.opt, "-w"])
            for source in sorted(generated.glob("recomp_*.c"))]
    jobs += [(kit / "runtime" / name, objects_dir / f"rt_{Path(name).stem}.o", flags + ["-O2", "-Wall"])
             for name in RUNTIME_SOURCES]
    jobs += [(source, objects_dir / f"src_{source.stem}.o", flags + ["-O2", "-Wall"])
             for source in sorted((ROOT / "src").glob("*.c"))]
    headers = [*(kit / "runtime").glob("*.h"), *generated.glob("*.h")]
    newest_header = max(h.stat().st_mtime for h in headers)
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        errors = [e for e in pool.map(lambda j: compile_one(args.cc, j[2], j[0], j[1], newest_header), jobs) if e]
    if errors:
        print("\n".join(errors), file=sys.stderr)
        return 1
    binary = build / ("mksf-headless.exe" if platform.system() == "Windows" else "mksf-headless")
    link = [args.cc, *[str(obj) for _, obj, _ in jobs], "-o", str(binary)]
    if platform.system() == "Linux":
        link.append("-rdynamic")       # lets a stop name the recompiled functions on the stack
    subprocess.run(link, check=True)
    print(f"built {binary.relative_to(ROOT)} from {len(jobs)} sources")
    if not args.run:
        return 0

    command = [str(binary), str(exe), "--stack", "0x" + disc["system_cnf"]["STACK"], "--report",
               str(build / "report.txt"), "--waits", str(args.waits)]
    if args.trace:
        command += ["--trace", args.trace]
    if args.budget:
        command += ["--budget", str(args.budget)]
    result = subprocess.run(command)
    print(f"report: {(build / 'report.txt').relative_to(ROOT)}")
    return 0 if result.returncode in (1, 2, 5) else result.returncode   # a wait, a spin or an exit is a result


if __name__ == "__main__":
    sys.exit(main())

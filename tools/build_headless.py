#!/usr/bin/env python3
"""Recompile SLUS_008.24, build the headless runner, and run it.

    python -B tools/build_headless.py --exe ../psx-work/extracted/SLUS_008.24 --run

1. checks the executable against data/disc-us.json (the US disc's SLUS_008.24);
2. recompiles it with psyq-recomp into generated/slus_00824/ (never committed: it is derived
   from the game), using config/slus_00824.json, with the overlays data/overlays-us.tsv gives a
   load address for, read from your disc image (--disc) or an extracted SF.CDF (--cdf) into
   build/overlays/ and checked against their hashes;
3. compiles the generated C, psyq-recomp's runtime and src/ into build/mksf-headless;
4. with --run, runs it with the stack SYSTEM.CNF names, writing build/report.txt and, with
   --trace, every BIOS call and register access.

Needs Python 3.10+ and a C11 compiler: gcc or clang. On Windows, LLVM's clang works (Vespera's check
of 15 December 2026, clang 20.1.8 for the MSVC target), as does MSYS2's mingw-w64 gcc. Without --cc
or $CC the script takes the first of gcc and clang that compiles C11, then LLVM's default install.
"""
from __future__ import annotations

import argparse
import concurrent.futures
import csv
import hashlib
import json
import os
import platform
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
RUNTIME_SOURCES = ["cpu.c", "memory.c", "bios.c", "gte.c", "time.c", "irq.c", "timers.c", "gpu.c", "dma.c",
                   "cdrom.c", "spu.c", "audio_pack.c", "sio0.c", "mdec.c", "fiber.c", "card.c", "net.c",
                   "libetc.c", "libapi.c", "libcd_direct.c", "libgpu_direct.c", "libpad.c", "libmcrd.c",
                   "libpress.c", "libspu.c", "psyq_api.c", "psyq_gpu.c", "psyq_gte.c", "psyq_press.c", "psyq_spu.c", "port.c",
                   "headless.c"]


def toolkit() -> Path:
    for candidate in (ROOT / "psyq-recomp", ROOT.parent / "psyq-recomp"):
        if (candidate / "recomp" / "psxrecomp.py").exists():
            return candidate
    raise SystemExit("psyq-recomp not found: run `git submodule update --init`, or put it next to OpenMKSF")


def find_cc() -> str | None:
    """$CC, else the first of gcc and clang that compiles C11 (a gcc that cannot, such as the gcc 2.95 Free
    Pascal puts on PATH, is skipped), else LLVM's default install on Windows."""
    if os.environ.get("CC"):
        return os.environ["CC"]
    candidates = [shutil.which("gcc"), shutil.which("clang")]
    if platform.system() == "Windows":
        candidates.append(r"C:\Program Files\LLVM\bin\clang.exe")
    with tempfile.TemporaryDirectory() as tmp:
        probe = Path(tmp) / "probe.c"
        probe.write_text("#include <stdint.h>\n#include <string.h>\nint main(void) { uint32_t x = 0; return (int)x; }\n")
        for cc in candidates:
            if cc and Path(cc).exists():
                result = subprocess.run([cc, "-std=c11", "-c", str(probe), "-o", str(Path(tmp) / "probe.o")],
                                        capture_output=True)
                if result.returncode == 0:
                    return cc
    return None


def overlays(kit: Path, disc_image: str | None, cdf: str | None, out: Path,
             table: Path | None = None) -> list[tuple[str, Path, int]]:
    """The overlays with a known load address, as files under `out`: read from the disc image or an
    extracted SF.CDF the first time, and checked against the target's overlay table
    (data/overlays-us.tsv unless one is given)."""
    with open(table or ROOT / "data" / "overlays-us.tsv", encoding="utf-8", newline="") as handle:
        wanted = {r["name"]: (r["sha256"], int(r["load_address"], 16))
                  for r in csv.DictReader(handle, delimiter="\t")
                  if r["load_address"] and "data" not in r["status"]}
    def ready(name: str) -> bool:
        path = out / name
        return path.exists() and hashlib.sha256(path.read_bytes()).hexdigest() == wanted[name][0]
    if not all(ready(name) for name in wanted):
        if cdf:
            archive = Path(cdf).read_bytes()
        elif disc_image:
            sys.path.insert(0, str(kit / "tools"))
            import psxdisc  # noqa: E402  (psyq-recomp's disc reader)
            with psxdisc.Disc(disc_image) as disc:
                archive = disc.read_file(disc.find("/SF.CDF"))
        else:
            print("no --disc or --cdf: building without the overlays", flush=True)
            return []
        sys.path.insert(0, str(ROOT / "tools"))
        import mksf_cdf  # noqa: E402
        _, members = mksf_cdf.read_table(archive)
        by_name = {m.name: m for m in members}
        out.mkdir(parents=True, exist_ok=True)
        for name, (digest, _) in wanted.items():
            member = by_name.get(name)
            blob = archive[member.offset:member.offset + member.size] if member else b""
            if hashlib.sha256(blob).hexdigest() != digest:
                raise SystemExit(f"{name}: sha256 {hashlib.sha256(blob).hexdigest()} "
                                 "does not match the overlay table")
            (out / name).write_bytes(blob)
    return [(name, out / name, base) for name, (_, base) in sorted(wanted.items(), key=lambda kv: kv[1][1])]


def port_arguments(target: str, wanted: bool = True) -> list[str]:
    """what the recompiler has to know of the port, the game's own functions in C (docs/port.md)"""
    return ["--port", str(ROOT / "port")] if target == "us" and wanted else []


def port_jobs(generated: Path, objects: Path, flags: list[str], port: list[str]) -> list[tuple[Path, Path, list[str]]]:
    """[(source, object, flags)] of the port"""
    if not port:
        return []
    sources = [*sorted((ROOT / "port").glob("*.c")), *sorted((ROOT / "src" / "added").glob("*.c")), generated / "port_glue.c"]
    return [(source, objects / f"{source.parent.name if source.parent.name == 'added' else 'port'}_{source.stem}.o",
             [*flags, "-I", str(ROOT / "port"), "-O2", "-Wall"]) for source in sources]


def compile_one(cc: str, flags: list[str], source: Path, obj: Path, newest_header: float) -> str | None:
    if obj.exists() and obj.stat().st_mtime >= max(source.stat().st_mtime, newest_header):
        return None
    result = subprocess.run([cc, *flags, "-c", str(source), "-o", str(obj)], capture_output=True, text=True)
    if result.returncode:
        return f"error: {source.name}:\n{result.stderr}"
    if result.stderr.strip() and "-w" not in flags:
        return f"warning: {source.name}:\n{result.stderr}"
    return None


def run_guest(command: list[str], report: Path | None, *, windowed: bool = False) -> int:
    """Only normalize guest stops. Older runners also used 1 and 2 for host or option errors."""
    stops = {1: "waiting on a device", 2: "spinning on memory", 5: "program ended", 6: "budget used up"}
    try:
        # A unique report distinguishes a real stop from an earlier run, even with older toolkits.
        with tempfile.TemporaryDirectory(dir=report.parent if report else None) as tmp:
            fresh = Path(tmp) / "report.txt"
            code = subprocess.run([*command, "--report", str(fresh)]).returncode
            if windowed and code == 0 and not fresh.exists():
                return 0  # the user closed the window while the guest was still running
            if code not in range(1, 8):
                if code == 0:
                    print("runner returned without a guest stop", file=sys.stderr)
                return code or 70
            if not fresh.is_file():
                print(f"runner exited {code} without a fresh report", file=sys.stderr)
                return code
            text = fresh.read_text(encoding="utf-8", errors="replace")
            if code in stops and (not text.startswith(f"stop: {stops[code]} at ") or "\nvirtual time: " not in text):
                print(f"runner exit {code} disagrees with its report", file=sys.stderr)
                return code
            if report:
                fresh.replace(report)
                print(f"report: {report.relative_to(ROOT) if report.is_relative_to(ROOT) else report}", flush=True)
            return 0 if code in stops else code
    except OSError as error:
        print(f"runner error: {error}", file=sys.stderr)
        return 70


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--exe", required=True, help="the boot executable extracted from your disc "
                                                      "(SLUS_008.24 for --target us, PSX.EXE for --target p1999)")
    parser.add_argument("--target", default="us",
                        help="which build of the game: us (the retail SLUS-00824, default) or p1999 "
                             "(the May 11, 1999 prototype). Names the data/disc-<target>.json record, "
                             "the overlay table and the config, generated and build outputs beside them")
    parser.add_argument("--disc", help="your disc's .bin (raw 2352-byte sectors): the overlays are read from it, "
                                       "and with --run the CD-ROM model reads it")
    parser.add_argument("--cdf", help="SF.CDF extracted from your disc, to read the overlays from without --disc")
    parser.add_argument("--input", help="with --run: buttons for the pad in slot 1, by frame (see psyq-recomp's "
                                        "runtime/headless.c); runs/*.txt hold the scripts used in docs/")
    parser.add_argument("--cc", help="the C compiler (default: $CC, else gcc or clang, whichever compiles C11)")
    parser.add_argument("--opt", default="-O1", help="optimisation for the generated C (default -O1)")
    parser.add_argument("--jobs", type=int, default=os.cpu_count() or 2)
    parser.add_argument("--run", action="store_true", help="run it after building")
    parser.add_argument("--trace", help="with --run: write every BIOS call and register access here")
    parser.add_argument("--waits", type=int, default=0, help="with --run: waits to log and run past before stopping")
    parser.add_argument("--budget", type=int, default=0, help="with --run: stop after this many cycles")
    parser.add_argument("--frames", type=int, default=0, help="with --run: stop after this many frames")
    parser.add_argument("--frame", help="with --run: write the display area as a binary PPM here when the run ends")
    parser.add_argument("--sound", help="with --run: write the SPU mix as a WAV here while the run goes")
    parser.add_argument("--ram", help="with --run: write the 2 MB of guest RAM here when the run ends")
    parser.add_argument("--watch", help="with --run: log RAM words per frame (FILE:ADDR[,ADDR...])")
    parser.add_argument("--card", help="with --run: memory card image for slot 1 (created formatted if missing)")
    parser.add_argument("--card2", help="with --run: memory card image for slot 2")
    parser.add_argument("--disable-device", help="with --run: comma-separated device models to switch off (sio0,cdrom,gpu,...)")
    parser.add_argument("--instant-cd", action="store_true", help="with --run: skip drive latency on non-streaming direct-disc CD reads")
    parser.add_argument("--option", action="append", default=[], metavar="NAME=VALUE",
                        help="with --run: an option of the port's own, such as level=gateway to start a new game "
                             "there (docs/levels.md)")
    parser.add_argument("--poke", action="append", default=[], metavar="FRAME:ADDRESS=VALUE",
                        help="with --run: write a word of RAM as that frame starts")
    parser.add_argument("--no-port", action="store_true", help="build the game all recompiled, without what is in C (port/)")
    parser.add_argument("--force", action="store_true", help="build even if the executable's hash is not the known one")
    args = parser.parse_args(argv)

    target = args.target
    disc = json.loads((ROOT / "data" / f"disc-{target}.json").read_text(encoding="utf-8"))
    exe = Path(args.exe)
    digest = hashlib.sha256(exe.read_bytes()).hexdigest()
    if digest != disc["boot"]["sha256"] and not args.force:
        raise SystemExit(f"{exe}: sha256 {digest} is not the {target} boot executable "
                         f"({disc['boot']['sha256']}); use --force to build anyway")
    kit = toolkit()
    generated = ROOT / "generated" / ("slus_00824" if target == "us" else target)
    config = ROOT / "config" / ("slus_00824.json" if target == "us" else f"{target}.json")
    build = ROOT / "build"
    suffix = "" if target == "us" else f"-{target}"
    objects_dir = build / f"obj{suffix}"
    objects_dir.mkdir(parents=True, exist_ok=True)

    recompile = [sys.executable, "-B", str(kit / "recomp" / "psxrecomp.py"), str(exe), "--out", str(generated),
                 "--config", str(config)]
    for name, path, base in overlays(kit, args.disc, args.cdf, build / f"overlays{suffix}",
                                     ROOT / "data" / f"overlays-{target}.tsv"):
        recompile += ["--overlay", f"{name}={path}@{base:#x}"]
    port = port_arguments(target, not args.no_port)
    sys.stdout.flush()
    subprocess.run(recompile + port, check=True)

    cc = args.cc or find_cc()
    if not cc:
        raise SystemExit("no C11 compiler found: install gcc or clang, or give --cc")
    flags = ["-std=c11", "-fwrapv", "-fno-strict-aliasing", "-g", "-I", str(kit / "runtime"), "-I", str(generated)]
    if platform.system() == "Windows":
        flags.append("-D_CRT_SECURE_NO_WARNINGS")       # the C11 library calls are fine as they are
    jobs = [(source, objects_dir / f"gen_{source.stem}.o", flags + [args.opt, "-w"])
            for source in sorted([*generated.glob("recomp_*.c"), *generated.glob("ovl_*.c")])]
    jobs += [(kit / "runtime" / name, objects_dir / f"rt_{Path(name).stem}.o", flags + ["-O2", "-Wall"])
             for name in RUNTIME_SOURCES]
    jobs += [(source, objects_dir / f"src_{source.stem}.o", flags + ["-O2", "-Wall"])
             for source in sorted((ROOT / "src").glob("*.c"))]
    jobs += port_jobs(generated, objects_dir, flags, port)
    headers = [*(kit / "runtime").glob("*.h"), *generated.glob("*.h"), *(ROOT / "port").glob("*.h")]
    newest_header = max(h.stat().st_mtime for h in headers)
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        messages = [m for m in pool.map(lambda j: compile_one(cc, j[2], j[0], j[1], newest_header), jobs) if m]
    if messages:
        print("\n".join(messages), file=sys.stderr, flush=True)
    if any(m.startswith("error:") for m in messages):
        return 1
    binary = build / (f"mksf-headless{suffix}.exe" if platform.system() == "Windows" else f"mksf-headless{suffix}")
    link = [cc, *[str(obj) for _, obj, _ in jobs], "-o", str(binary)]
    if platform.system() == "Linux":
        link.append("-rdynamic")       # lets a stop name the recompiled functions on the stack
    elif platform.system() == "Windows":
        link.append("-lws2_32")        # runtime/net.c Winsock2 symbols
    subprocess.run(link, check=True)
    print(f"built {binary.relative_to(ROOT)} from {len(jobs)} sources with {cc}", flush=True)
    if not args.run:
        return 0

    stack = (disc.get("system_cnf") or {}).get("STACK") or f"{int(disc['boot']['s_addr'], 16) - 0xF0:08x}"
    report = build / f"report{suffix}.txt"
    command = [str(binary), str(exe), "--stack", "0x" + stack, "--waits", str(args.waits)]
    if args.trace:
        command += ["--trace", args.trace]
    if args.budget:
        command += ["--budget", str(args.budget)]
    if args.frames:
        command += ["--frames", str(args.frames)]
    if args.frame:
        command += ["--frame", args.frame]
    if args.sound:
        command += ["--sound", args.sound]
    if args.ram:
        command += ["--ram", args.ram]
    if args.watch:
        command += ["--watch", args.watch]
    if args.card:
        command += ["--card", args.card]
    if args.card2:
        command += ["--card2", args.card2]
    if args.disable_device:
        command += ["--disable-device", args.disable_device]
    if args.instant_cd:
        command += ["--instant-cd"]
    if args.disc:
        command += ["--disc", args.disc]
    if args.input:
        command += ["--input", args.input]
    for name in ("option", "poke"):
        for value in getattr(args, name):
            command += ["--" + name, value]
    return run_guest(command, report)


if __name__ == "__main__":
    sys.exit(main())

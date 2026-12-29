#!/usr/bin/env python3
"""Build the headless runner, and run it.

    python -B tools/build_headless.py
    python -B tools/build_headless.py --exe ../psx-work/extracted/SLUS_008.24 --disc ../psx-work/disc.bin --run

The game itself is C, in port/ (docs/port.md). So building it takes no disc and nothing of the game:

1. psyq-recomp's recomp/psxport.py writes what lies between the port, the native library functions
   and the runtime into generated/slus_00824/, from the port's headers and config/slus_00824.json;
2. that, port/, src/ and psyq-recomp's runtime are compiled into build/mksf-headless;
3. with --run, it runs with the game's own data: the executable, checked against data/disc-us.json,
   and the disc. It gets the stack that SYSTEM.CNF names and writes build/report.txt and, with
   --trace, every BIOS call.

Two things are recompiled from the executable instead: the May 1999 prototype (--target p1999), which
has other code, and with --no-port the retail game, to compare the port with. For these --exe is
needed from the start. The overlays data/overlays-*.tsv gives a load address for are read from your
disc image (--disc) or an extracted SF.CDF (--cdf) into build/overlays*/ and checked against their
hashes. What comes out is derived from the game and never committed.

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
TARGETS = {"us": "slus_00824", "p1999": "p1999"}            # and what each is called in config/ and generated/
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


def overlay_table(table: Path) -> dict[str, tuple[str, int, int]]:
    """{name: (sha256, load address, bytes)} of the overlays that have code and a known load address"""
    with open(table, encoding="utf-8", newline="") as handle:
        return {r["name"]: (r["sha256"], int(r["load_address"], 16), int(r["bytes"]))
                for r in csv.DictReader(handle, delimiter="\t")
                if r["load_address"] and "data" not in r["status"]}


def overlays(kit: Path, disc_image: str | None, cdf: str | None, out: Path,
             table: Path | None = None) -> list[tuple[str, Path, int]]:
    """The overlays with a known load address, as files under `out`: read from the disc image or an
    extracted SF.CDF the first time, and checked against the target's overlay table
    (data/overlays-us.tsv unless one is given)."""
    wanted = overlay_table(table or ROOT / "data" / "overlays-us.tsv")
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
        for name, (digest, *_) in wanted.items():
            member = by_name.get(name)
            blob = archive[member.offset:member.offset + member.size] if member else b""
            if hashlib.sha256(blob).hexdigest() != digest:
                raise SystemExit(f"{name}: sha256 {hashlib.sha256(blob).hexdigest()} "
                                 "does not match the overlay table")
            (out / name).write_bytes(blob)
    return [(name, out / name, base) for name, (_, base, _) in sorted(wanted.items(), key=lambda kv: kv[1][1])]


def boot_executable(args) -> tuple[Path, dict]:
    """The player's executable, checked, and what data/disc-TARGET.json knows of its disc"""
    disc = json.loads((ROOT / "data" / f"disc-{args.target}.json").read_text(encoding="utf-8"))
    if not args.exe:
        raise SystemExit("--exe is needed to recompile or to run the game: the boot executable from your disc")
    exe = Path(args.exe)
    digest = hashlib.sha256(exe.read_bytes()).hexdigest()
    if digest != disc["boot"]["sha256"] and not args.force:
        raise SystemExit(f"{exe}: sha256 {digest} is not the {args.target} boot executable "
                         f"({disc['boot']['sha256']}); use --force to build anyway")
    return exe, disc


def is_port(args) -> bool:
    """whether the game comes from port/ and nothing is recompiled"""
    return args.target == "us" and not args.no_port


def write_game(args, kit: Path) -> Path:
    """What the tools write for a build, into generated/: for the port what lies between it and the runtime, else the whole
    game, recompiled."""
    name = TARGETS[args.target]
    generated, config = ROOT / "generated" / name, ROOT / "config" / f"{name}.json"
    table = ROOT / "data" / f"overlays-{args.target}.tsv"
    command = [sys.executable, "-B"]
    if is_port(args):
        command += [str(kit / "recomp" / "psxport.py"), str(ROOT / "port")]
        for overlay, (_, base, size) in overlay_table(table).items():
            command += ["--overlay", f"{overlay}={size}@{base:#x}"]
    else:
        command += [str(kit / "recomp" / "psxrecomp.py"), str(boot_executable(args)[0])]
        folder = ROOT / "build" / ("overlays" if args.target == "us" else f"overlays-{args.target}")
        for overlay, path, base in overlays(kit, args.disc, args.cdf, folder, table):
            command += ["--overlay", f"{overlay}={path}@{base:#x}"]
    sys.stdout.flush()
    subprocess.run([*command, "--out", str(generated), "--config", str(config)], check=True)
    return generated


def build_jobs(args, kit: Path, generated: Path, objects: Path, flags: list[str], runtime: list[str]
               ) -> list[tuple[Path, Path, list[str]]]:
    """[(source, object, flags)] of a build with these sources of the runtime"""
    port = is_port(args)
    how = ["-O2", "-Wall"]
    jobs = [(source, objects / f"gen_{source.stem}.o", flags + (how if port else [args.opt, "-w"]))
            for source in sorted([*generated.glob("recomp_*.c"), *generated.glob("ovl_*.c")])]
    jobs += [(kit / "runtime" / name, objects / f"rt_{Path(name).stem}.o", flags + how) for name in runtime]
    jobs += [(source, objects / f"src_{source.stem}.o", flags + how) for source in sorted((ROOT / "src").glob("*.c"))]
    if port:
        flags = [*flags, "-I", str(ROOT / "port"), *how]
        jobs += [(source, objects / f"port_{source.stem}.o", flags)
                 for source in (*sorted((ROOT / "port").glob("*.c")), generated / "port_glue.c")]
        jobs += [(source, objects / f"added_{source.stem}.o", flags) for source in sorted((ROOT / "src" / "added").glob("*.c"))]
    return jobs


def compile_all(cc: str, jobs: list[tuple[Path, Path, list[str]]], folders: list[Path], workers: int) -> bool:
    """Compiles what is older than its source or than any header in the folders."""
    newest_header = max(h.stat().st_mtime for folder in folders for h in folder.glob("*.h"))
    with concurrent.futures.ThreadPoolExecutor(workers) as pool:
        messages = [m for m in pool.map(lambda j: compile_one(cc, j[2], j[0], j[1], newest_header), jobs) if m]
    if messages:
        print("\n".join(messages), file=sys.stderr, flush=True)
    return not any(m.startswith("error:") for m in messages)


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
    parser.add_argument("--exe", help="the boot executable extracted from your disc (SLUS_008.24 for --target us, PSX.EXE "
                                      "for --target p1999): to run the game, or to recompile it")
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
    parser.add_argument("--no-port", action="store_true", help="recompile the game instead of building it from port/, to compare")
    parser.add_argument("--force", action="store_true", help="build even if the executable's hash is not the known one")
    args = parser.parse_args(argv)

    if args.run:
        exe, disc = boot_executable(args)
    kit = toolkit()
    generated = write_game(args, kit)
    build = ROOT / "build"
    suffix = "" if args.target == "us" else f"-{args.target}"
    objects_dir = build / f"obj{suffix}"
    objects_dir.mkdir(parents=True, exist_ok=True)

    cc = args.cc or find_cc()
    if not cc:
        raise SystemExit("no C11 compiler found: install gcc or clang, or give --cc")
    flags = ["-std=c11", "-fwrapv", "-fno-strict-aliasing", "-g", "-I", str(kit / "runtime"), "-I", str(generated)]
    if platform.system() == "Windows":
        flags.append("-D_CRT_SECURE_NO_WARNINGS")       # the C11 library calls are fine as they are
    jobs = build_jobs(args, kit, generated, objects_dir, flags, RUNTIME_SOURCES)
    if not compile_all(cc, jobs, [kit / "runtime", generated, ROOT / "port"], args.jobs):
        return 1
    binary = build / (f"mksf-headless{suffix}.exe" if platform.system() == "Windows" else f"mksf-headless{suffix}")
    link = [cc, *[str(obj) for _, obj, _ in jobs], "-o", str(binary)]
    if platform.system() == "Linux":
        link.append("-rdynamic")       # lets a stop name the functions on the stack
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

#!/usr/bin/env python3
"""Build the windowed runner (psyq-recomp's play front end, SDL3) and, with --run, play.

    python -B tools/build_play.py --exe ../psx-work/extracted/SLUS_008.24 --disc ../psx-work/disc.bin --sdl ../SDL3 --run

The same steps as tools/build_headless.py — check the executable, recompile it, compile — with
psyq-recomp's runtime/play.c in place of headless.c, linked against SDL3, into build/mksf-play.
SDL3 (zlib licence) is not vendored: give its folder with --sdl (on Windows, an unpacked
SDL3-devel archive; its SDL3.dll is copied next to the program) or have pkg-config find it
(Linux and macOS). Keyboard and gamepad drive the pad in slot 1; see runtime/play.c.
"""
from __future__ import annotations

import argparse
import concurrent.futures
import hashlib
import json
import os
import platform
import shutil
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import build_headless as headless     # noqa: E402  (the same build, another main)

ROOT = headless.ROOT
RUNTIME_SOURCES = ([name if name != "headless.c" else "play.c" for name in headless.RUNTIME_SOURCES]
                   + ["gpu_hw.c", "png_io.c"])


def find_sdl(given: str | None, cc: str) -> tuple[list[str], list[str], Path | None]:
    """(compile flags, link flags, the SDL3.dll to copy on Windows)."""
    if given:
        sdl = Path(given)
        cflags = ["-I", str(sdl / "include")]
        if platform.system() == "Windows":
            libdir = sdl / "lib" / "x64"
            dll = libdir / "SDL3.dll"
            if "gcc" in Path(cc).name:                # mingw gcc links the DLL itself
                return cflags, ["-L", str(libdir), "-l:SDL3.dll"], dll
            return cflags, [str(libdir / "SDL3.lib")], dll
        return cflags, ["-L", str(sdl / "lib"), "-lSDL3"], None
    pkg = shutil.which("pkg-config")
    if pkg:
        out = subprocess.run([pkg, "--cflags", "--libs", "sdl3"], capture_output=True, text=True)
        if out.returncode == 0:
            flags = out.stdout.split()
            return [f for f in flags if f.startswith("-I")], [f for f in flags if not f.startswith("-I")], None
    raise SystemExit("SDL3 not found: give --sdl its folder (Windows: an unpacked SDL3-devel archive; "
                     "Linux/macOS: a prefix with include/ and lib/), or install the SDL3 development package")


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--exe", required=True, help="the boot executable extracted from your disc (SLUS_008.24 for --target us, PSX.EXE for --target p1999)")
    parser.add_argument("--target", default="us", help="which build of the game: us (default) or p1999")
    parser.add_argument("--disc", help="your disc's .bin (raw 2352-byte sectors)")
    parser.add_argument("--cdf", help="SF.CDF extracted from your disc, to read the overlays from without --disc")
    parser.add_argument("--sdl", help="the SDL3 folder (default: $SDL3_DIR, else pkg-config)")
    parser.add_argument("--cc", help="the C compiler (default: $CC, else gcc or clang, whichever compiles C11)")
    parser.add_argument("--opt", default="-O1", help="optimisation for the generated C (default -O1)")
    parser.add_argument("--jobs", type=int, default=os.cpu_count() or 2)
    parser.add_argument("--run", action="store_true", help="run it after building")
    parser.add_argument("--input", help="with --run: script the pad by frame (see psyq-recomp's runtime/headless.c)")
    parser.add_argument("--trace", help="with --run: write every BIOS call and register access here")
    parser.add_argument("--waits", type=int, default=0, help="with --run: waits to log and run past before stopping")
    parser.add_argument("--budget", type=int, default=0, help="with --run: stop after this many cycles")
    parser.add_argument("--frames", type=int, default=0, help="with --run: stop after this many frames")
    parser.add_argument("--frame", help="with --run: write the display area as a binary PPM here when the run ends")
    parser.add_argument("--report", help="with --run: write the run report here when the run ends")
    parser.add_argument("--scale", type=int, default=3, help="with --run: the window's initial scale of 320x240")
    parser.add_argument("--mute", action="store_true", help="with --run: no sound")
    parser.add_argument("--unthrottled", action="store_true", help="with --run: no frame pacing (checks)")
    parser.add_argument("--card", help="with --run: memory card image for slot 1 (created formatted if missing)")
    parser.add_argument("--card2", help="with --run: memory card image for slot 2")
    parser.add_argument("--disable-device", help="with --run: comma-separated device models to switch off (sio0,cdrom,gpu,...)")
    parser.add_argument("--instant-cd", action="store_true", help="with --run: skip drive latency on non-streaming direct-disc CD reads")
    parser.add_argument("--renderer", choices=["auto", "gpu", "cpu"], help="with --run: renderer backend (auto, gpu, cpu)")
    parser.add_argument("--res-scale", type=int, help="with --run: internal HD VRAM scale 1..8 (forces gpu renderer when > 1)")
    parser.add_argument("--aspect", choices=["4:3", "16:9-wide", "widescreen", "16:9", "native"], help="with --run: presentation aspect ratio (default 4:3 in gpu mode)")
    parser.add_argument("--widescreen", action="store_true", help="with --run: true expanded-FOV 16:9 widescreen (auto-pillarboxes FMVs & 2D menus)")
    parser.add_argument("--texture-filter", choices=["nearest", "linear"], help="with --run: texture sampling filter in gpu mode")
    parser.add_argument("--dither", action="store_true", help="with --run: enable PS1 4x4 Bayer dithering and 5-bit quantization in gpu mode")
    parser.add_argument("--true-color", action="store_true", help="with --run: force 24-bit true colour in gpu mode")
    parser.add_argument("--gpu-driver", help="with --run: explicit SDL_GPU driver (vulkan, direct3d12)")
    parser.add_argument("--dump-textures", help="with --run: dump unique PS1 textures as RGBA PNGs into this directory")
    parser.add_argument("--texture-pack", help="with --run: load HD replacement PNG textures (<hash>[_*].png) from this directory")
    parser.add_argument("--mouse", action="store_true", help="with --run: enable keyboard (WASD) + mouse aiming & sniper zoom")
    parser.add_argument("--mouse-sens", type=float, help="with --run: mouse aiming sensitivity multiplier (default 1.0)")
    parser.add_argument("--mouse-invert-y", action="store_true", help="with --run: invert vertical mouse aiming")
    parser.add_argument("--mouse-script", help="with --run: deterministic scripted mouse delta file (testing)")
    parser.add_argument("--kb-layout", choices=["classic", "wasd"], help="with --run: keyboard layout (classic or wasd)")
    parser.add_argument("--option", action="append", default=[], metavar="NAME=VALUE",
                        help="with --run: an option of the port's own, such as level=gateway to start a new game "
                             "there (docs/levels.md)")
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
    kit = headless.toolkit()
    generated = ROOT / "generated" / ("slus_00824" if target == "us" else target)
    config = ROOT / "config" / ("slus_00824.json" if target == "us" else f"{target}.json")
    build = ROOT / "build"
    suffix = "" if target == "us" else f"-{target}"
    objects_dir = build / f"obj-play{suffix}"
    objects_dir.mkdir(parents=True, exist_ok=True)

    recompile = [sys.executable, "-B", str(kit / "recomp" / "psxrecomp.py"), str(exe), "--out", str(generated),
                 "--config", str(config)]
    for name, path, base in headless.overlays(kit, args.disc, args.cdf, build / f"overlays{suffix}",
                                              ROOT / "data" / f"overlays-{target}.tsv"):
        recompile += ["--overlay", f"{name}={path}@{base:#x}"]
    port = headless.port_arguments(target, not args.no_port)
    sys.stdout.flush()
    subprocess.run(recompile + port, check=True)

    cc = args.cc or headless.find_cc()
    if not cc:
        raise SystemExit("no C11 compiler found: install gcc or clang, or give --cc")
    sdl_cflags, sdl_libs, sdl_dll = find_sdl(args.sdl or os.environ.get("SDL3_DIR"), cc)
    flags = ["-std=c11", "-fwrapv", "-fno-strict-aliasing", "-g", "-I", str(kit / "runtime"),
             "-I", str(generated), *sdl_cflags]
    if platform.system() == "Windows":
        flags.append("-D_CRT_SECURE_NO_WARNINGS")
    jobs = [(source, objects_dir / f"gen_{source.stem}.o", flags + [args.opt, "-w"])
            for source in sorted([*generated.glob("recomp_*.c"), *generated.glob("ovl_*.c")])]
    jobs += [(kit / "runtime" / name, objects_dir / f"rt_{Path(name).stem}.o", flags + ["-O2", "-Wall"])
             for name in RUNTIME_SOURCES]
    jobs += [(source, objects_dir / f"src_{source.stem}.o", flags + ["-O2", "-Wall"])
             for source in sorted((ROOT / "src").glob("*.c"))]
    jobs += headless.port_jobs(generated, objects_dir, flags, port)
    headers = [*(kit / "runtime").glob("*.h"), *generated.glob("*.h"), *(ROOT / "port").glob("*.h")]
    newest_header = max(h.stat().st_mtime for h in headers)
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        messages = [m for m in pool.map(lambda j: headless.compile_one(cc, j[2], j[0], j[1], newest_header), jobs) if m]
    if messages:
        print("\n".join(messages), file=sys.stderr, flush=True)
    if any(m.startswith("error:") for m in messages):
        return 1
    binary = build / (f"mksf-play{suffix}.exe" if platform.system() == "Windows" else f"mksf-play{suffix}")
    link = [cc, *[str(obj) for _, obj, _ in jobs], *sdl_libs, "-o", str(binary)]
    if platform.system() == "Linux":
        link.append("-rdynamic")       # lets a stop name the recompiled functions on the stack
    elif platform.system() == "Windows":
        link.append("-lws2_32")        # runtime/net.c Winsock2 symbols
    subprocess.run(link, check=True)
    if sdl_dll:
        shutil.copyfile(sdl_dll, build / "SDL3.dll")
    print(f"built {binary.relative_to(ROOT)} from {len(jobs)} sources with {cc}", flush=True)
    if not args.run:
        return 0

    stack = (disc.get("system_cnf") or {}).get("STACK") or f"{int(disc['boot']['s_addr'], 16) - 0xF0:08x}"
    command = [str(binary), str(exe), "--stack", "0x" + stack]
    if args.trace:
        command += ["--trace", args.trace]
    if args.waits:
        command += ["--waits", str(args.waits)]
    if args.budget:
        command += ["--budget", str(args.budget)]
    if args.frames:
        command += ["--frames", str(args.frames)]
    if args.frame:
        command += ["--frame", args.frame]
    if args.disc:
        command += ["--disc", args.disc]
    if args.input:
        command += ["--input", args.input]
    for value in args.option:
        command += ["--option", value]
    if args.scale != 3:
        command += ["--scale", str(args.scale)]
    if args.mute:
        command += ["--mute"]
    if args.unthrottled:
        command += ["--unthrottled"]
    if args.card:
        command += ["--card", args.card]
    if args.card2:
        command += ["--card2", args.card2]
    if args.disable_device:
        command += ["--disable-device", args.disable_device]
    if args.instant_cd:
        command += ["--instant-cd"]
    if args.renderer:
        command += ["--renderer", args.renderer]
    if args.res_scale is not None:
        command += ["--res-scale", str(args.res_scale)]
    if args.aspect:
        command += ["--aspect", args.aspect]
    if args.widescreen:
        command += ["--widescreen"]
    if args.texture_filter:
        command += ["--texture-filter", args.texture_filter]
    if args.dither:
        command += ["--dither"]
    if args.true_color:
        command += ["--true-color"]
    if args.gpu_driver:
        command += ["--gpu-driver", args.gpu_driver]
    if args.dump_textures:
        command += ["--dump-textures", args.dump_textures]
    if args.texture_pack:
        command += ["--texture-pack", args.texture_pack]
    if args.mouse:
        command += ["--mouse"]
    if args.mouse_sens is not None:
        command += ["--mouse-sens", str(args.mouse_sens)]
    if args.mouse_invert_y:
        command += ["--mouse-invert-y"]
    if args.mouse_script:
        command += ["--mouse-script", args.mouse_script]
    if args.kb_layout:
        command += ["--kb-layout", args.kb_layout]
    return headless.run_guest(command, Path(args.report) if args.report else None, windowed=True)


if __name__ == "__main__":
    sys.exit(main())

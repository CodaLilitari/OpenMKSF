"""Produce standalone Windows x64 release ZIPs from clean sources and verified offline dependencies."""
from __future__ import annotations

import argparse
import concurrent.futures
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import build_play  # noqa: E402

LAUNCH = ROOT / "launcher"
sys.path.insert(0, str(LAUNCH))
import setup_game  # noqa: E402

VERSION = "v0.1.0-preview.3"
PYTHON = ("python-3.13.15-embed-amd64.zip", "d1f04d990aee1253d8569e8e5104e30fa9f5fa830899f14843448872d936a2cf")
SDL = ("SDL3-devel-3.4.2-VC.zip", "fd4c60400634df13a86b69432b22b32f23bccd6a2f4c6a34b42b471c65eb4fd2")
COMPILER = ("llvm-mingw-20261215-ucrt-x86_64.zip", "3a8a99a53ba23f48e8f9c41214e3170a97aeb1b0b7d9dd2eb4e2c514669a2797")
CSC = Path(os.environ.get("SystemRoot", "C:/Windows")) / "Microsoft.NET/Framework64/v4.0.30319/csc.exe"
TITLES = {"us": "OpenMKSF-US", "p1999": "OpenMKSF-Prototype"}
GLUE = ("libapi_glue libcd_direct_glue libetc_glue libgpu_direct_glue libmcrd_glue libpad_glue libpress_glue "
        "libspu_glue mksf_aim mksf_game mksf_level mksf_widescreen process_kernel").split()
RECOMP = ("__init__.py psxrecomp.py mips/__init__.py mips/isa.py mips/emit.py mips/analysis.py").split()


def digest(path: Path) -> str:
    sha = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            sha.update(block)
    return sha.hexdigest()


def verified(path, expected):
    if digest(path) != expected:
        raise ValueError(f"Unexpected SHA-256 for {path.name}")
    return path


def copy(source, dest):
    dest.parent.mkdir(exist_ok=True, parents=True)
    shutil.copyfile(source, dest)


def materialize(archive, member, dest):
    dest.parent.mkdir(exist_ok=True, parents=True)
    with archive.open(member) as source, dest.open("wb") as out:
        shutil.copyfileobj(source, out)


def text(path, value):
    path.parent.mkdir(exist_ok=True, parents=True)
    path.write_text(value.rstrip() + "\n", encoding="utf-8", newline="\n")


def build_engine(app, work, kit, sdl_zip):
    """Only compile named clean-room runtime and native port files. No game input."""
    engine = app / "engine"
    with zipfile.ZipFile(verified(sdl_zip, SDL[1])) as z:
        prefix = "SDL3-3.4.2/"
        for name in ("SDL3.dll", "SDL3.lib"):
            materialize(z, prefix + "lib/x64/" + name, engine / name)
        materialize(z, prefix + "LICENSE.txt", app / "notices/SDL3.txt")
        for name in z.namelist():
            if name.startswith(prefix + "include/SDL3/") and name.endswith(".h"):
                materialize(z, name, work / name[len(prefix):])
    sources = [(kit / "runtime" / f, "rt_" + Path(f).stem + ".o") for f in build_play.RUNTIME_SOURCES]
    sources += [(ROOT / "src" / (name + ".c"), "port_" + name + ".o") for name in GLUE]

    def compile_one(item):
        src, name = item
        cmd = [app / "cc/bin/clang.exe", "-std=c11", "-O2", "-fwrapv", "-fno-strict-aliasing",
               "-D_CRT_SECURE_NO_WARNINGS", "-I", kit / "runtime", "-I", work / "include",
               "-ffile-prefix-map=" + str(kit) + "=psyq-recomp", "-ffile-prefix-map=" + str(ROOT) + "=OpenMKSF",
               "-c", src, "-o", engine / name]
        subprocess.run(cmd, cwd=work, check=True, timeout=180)

    with concurrent.futures.ThreadPoolExecutor(max_workers=3) as pool:
        list(pool.map(compile_one, sources))
    text(engine / "objects.json", json.dumps([name for _, name in sources]))
    print(f"Compiled {len(sources)} native runtime and port objects", flush=True)


def common_files(app, kit, python_zip):
    with zipfile.ZipFile(verified(python_zip, PYTHON[1])) as z:
        z.extractall(app / "python")
    for source, name in [(ROOT, "OpenMKSF"), (kit, "psyq-recomp")]:
        for filename in ("LICENSE", "LICENSE-ADDENDUM.md", "NOTICE"):
            copy(source / filename, app / "notices" / name / filename)
    for name in RECOMP:
        copy(kit / "recomp" / name, app / "psyq-recomp/recomp" / name)
    for name in ("runtime/psx.h", "tools/psxdisc.py"):
        copy(kit / name, app / "psyq-recomp" / name)
    for name in ("tools/build_headless.py", "tools/mksf_cdf.py", "tools/mksf_mcp.py"):
        copy(ROOT / name, app / name)
    for name in ("disc_setup.py", "setup_game.py", "update_mksf.py"):
        copy(LAUNCH / name, app / name)
    text(app / "version.txt", VERSION)


def edition_files(app, target, common):
    cfg = "slus_00824" if target == "us" else target
    for name in (f"config/{cfg}.json", f"data/disc-{target}.json", f"data/overlays-{target}.tsv"):
        copy(ROOT / name, app / name)
    runs = f"data/runs-{target}.json"
    copy(ROOT / runs, app / runs)
    cases = json.loads((ROOT / runs).read_text(encoding="utf-8"))["cases"]
    scripts = ("warehouse-forward.txt",) if target == "us" else ("p1999-start.txt", "p1999-sonya.txt")
    if {c["input"] for c in cases if c.get("input")} != {"runs/" + name for name in scripts}:
        raise ValueError("Check the release list of controller scripts against the run manifest")
    for name in scripts:
        copy(ROOT / "runs" / name, app / "runs" / name)
    movie = next(c for c in cases if c["name"] == "movie-1200")
    text(app / "movie.json", json.dumps({"frames": movie["frames"], "expected": movie["expected"]}))
    text(app / "edition.txt", target)
    text(app / "levels.txt", "\n".join("\t".join(level) for level in setup_game.levels(target).items()))
    records = [(p.relative_to(app).as_posix(), digest(p)) for p in sorted(app.rglob("*")) if p.is_file()]
    text(app / "build.txt", hashlib.sha256(json.dumps(common + records).encode()).hexdigest())


def compiler_files(app, archive):
    target = app / "cc"
    names = (LAUNCH / "llvm-mingw-files.txt").read_text(encoding="utf-8").splitlines()
    with zipfile.ZipFile(verified(archive, COMPILER[1])) as z:
        for name in names:
            if not name or ".." in Path(name).parts or Path(name).anchor:
                raise ValueError("Invalid compiler archive path")
            materialize(z, COMPILER[0][:-4] + "/" + name, target / name)
    copy(LAUNCH / "llvm-mingw-wrapper-LICENSE.txt", target / "llvm-mingw-wrapper-LICENSE.txt")


def gui(folder, work, target):
    helper = work / "MakeIcon.exe"
    icon = work / f"{target}.ico"
    if not helper.exists():
        subprocess.run([CSC, "/nologo", "/target:exe", "/out:" + str(helper), LAUNCH / "MakeIcon.cs"],
                       cwd=work, check=True, timeout=60)
    subprocess.run([helper, target, icon], cwd=work, check=True, timeout=30)
    flags = ["/define:PROTOTYPE"] if target == "p1999" else []
    subprocess.run([CSC, "/nologo", "/platform:x64", "/target:winexe", "/optimize+", "/codepage:65001",
                    "/win32manifest:" + str(LAUNCH / "Launcher.manifest"), "/win32icon:" + str(icon),
                    "/out:" + str(folder / (TITLES[target] + ".exe")), *flags, LAUNCH / "Launcher.cs",
                    LAUNCH / "Updates.cs"],
                   cwd=work, check=True, timeout=60)


def level_select(app, target):
    """A double-click for the setup window. Preview 2's updater takes no other file beside the launcher, so it is in app."""
    (app / "Level select.cmd").write_text(f'@start "" "%~dp0..\\{TITLES[target]}.exe" --setup\n', encoding="ascii", newline="\r\n")


def readme(folder, target):
    manifest = json.loads((ROOT / f"data/disc-{target}.json").read_text(encoding="utf-8"))
    edition = "US retail, SLUS-00824" if target == "us" else "May 11, 1999 prototype"
    text(folder / "Start here.txt", f"""OpenMKSF  |  {edition}  |  Windows x64 {VERSION}

One-time setup in the Windows launcher
1. Extract the entire ZIP to its own folder. Keep the app folder beside the launcher.
2. Double-click {TITLES[target]}.exe. In Select Disc Image, click Browse or
   drop your own unmodified {edition} disc image onto the window.
   Select the raw .bin or a single-track MODE2/2352 .cue with its .bin beside it.
3. Click Set up and play. The launcher verifies the image, saves a local copy,
   and compiles the game on this PC. This can take several minutes.
4. Next time, double-click the same EXE to play.

Start at any level
Open "Level select" in the app folder and pick one. It applies to new games until
you close the game. The same window replaces the image and checks for updates.
From a command line, use --setup for that window or --level with a name from
app\\levels.txt.

Upgrading from an earlier preview? Extract into a new folder and run the new EXE.
It can rebuild from your saved disc copy. Back up save.mcd before upgrading.
Illustrated guide  https://github.com/CodaLilitari/OpenMKSF/blob/{VERSION}/docs/windows-launcher.md

Required BIN size  {manifest['image']['bytes']:,} bytes
SHA-256  {manifest['image']['sha256']}

No game or SDK data is included. No uploads or internet connection are needed.
Windows 10/11 x64 with .NET Framework 4.8 is recommended. Allow 650 MB free
during setup in addition to the extracted download. Keep each edition separate.
Do not redistribute your locally built game folder.

Local files  %LOCALAPPDATA%\\OpenMKSF\\{target}
  game       Private disc copy and native player
  save.mcd   Memory card, kept when changing the disc
  setup.log  Last launch and diagnostics

Back up save.mcd before removing the local data. Removing the ZIP or extracted
launcher folder does not delete saves. The launcher needs the whole app folder.

Use a gamepad or WASD and mouse. Enter starts. Space selects. F5 toggles mouse capture.
Escape releases capture first, then quits. F11 toggles fullscreen.
On the GPU renderer F1 changes resolution, F2 filtering and F3 aspect ratio.
Use --setup-only --disc "C:\\path\\disc.bin" for a noninteractive install,
or --smoke-test to check the first 1,200 frames of an installed copy.

Optional updates
Automatic checks are off by default. Use --setup to change the setting for this
edition. Check Now or --check-updates asks GitHub once. Automatic checks run on
launch after setup, once per day after a successful check. Preview builds can
offer newer previews. Approve each download before installation. Keep using the
new folder after updating. Both versions use this edition's local disc and save.

Optional offline agent
After setup, configure a trusted MCP client with absolute paths for this command.
It starts a separate session with no memory card. Screenshots go to the client.
app\\python\\python.exe -I -B -X utf8 app\\tools\\mksf_mcp.py
Try start with {{"preset":"title"}}, then screenshot, step, state and stop.
Point the client at the new folder after installing an update.

Unofficial community project. Game and trademarks belong to their owners.
Sources and issue tracker  https://github.com/CodaLilitari/OpenMKSF
Toolkit  https://github.com/CodaLilitari/psyq-recomp
Attribution and licenses  app\\notices, app\\python\\LICENSE.txt,
app\\cc\\LICENSE.TXT, app\\cc\\llvm-mingw-wrapper-LICENSE.txt and
app\\cc\\x86_64-w64-mingw32\\share\\mingw32
""")


def package(work, out, args):
    kit = build_play.headless.toolkit()
    app = work / "common/app"
    compiler_files(app, args.compiler)
    common_files(app, kit, args.python_zip)
    build_engine(app, work, kit, args.sdl)
    # Share the fixed payload between ZIP writers without duplicating the compiler on disk.
    shared = [p for p in sorted(app.rglob("*")) if p.is_file()]
    common = [(p.relative_to(app).as_posix(), digest(p)) for p in shared]
    sums = []
    for target, title in TITLES.items():
        folder = work / title
        edition_files(folder / "app", target, common)
        gui(folder, work, target)
        level_select(folder / "app", target)
        readme(folder, target)
        dest = out / (title + "-win64.zip")
        with zipfile.ZipFile(dest, "x", compression=zipfile.ZIP_DEFLATED, compresslevel=6) as z:
            for path in shared:
                z.write(path, title + "/app/" + path.relative_to(app).as_posix())
            for path in sorted(folder.rglob("*")):
                if path.is_file():
                    z.write(path, title + "/" + path.relative_to(folder).as_posix())
        sums.append(digest(dest) + "  " + dest.name)
        print(sums[-1], flush=True)
    text(out / "SHA256SUMS.txt", "\n".join(sums))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--python-zip", type=Path, required=True, help=PYTHON[0])
    parser.add_argument("--sdl", type=Path, required=True, help=SDL[0])
    parser.add_argument("--compiler", type=Path, required=True, help=COMPILER[0])
    parser.add_argument("--scratch", type=Path, help="Existing directory for temporary compiler files")
    parser.add_argument("--out", type=Path, required=True, help="New directory outside all checkouts")
    args = parser.parse_args()
    out = args.out.resolve()
    if any((p / ".git").exists() for p in [out, *out.parents]):
        parser.error("Use a separate output directory outside all checkouts")
    out.mkdir(parents=True, exist_ok=False)
    scratch = (args.scratch or out).resolve()
    if any((p / ".git").exists() for p in [scratch, *scratch.parents]):
        parser.error("Use scratch space outside all checkouts")
    with tempfile.TemporaryDirectory(prefix="pack-", dir=scratch) as temp:
        os.environ["TEMP"] = os.environ["TMP"] = temp
        package(Path(temp), out, args)


if __name__ == "__main__":
    main()

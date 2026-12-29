"""Set up and start both editions of the game. The launcher calls this, on Windows and Linux. No network is needed.

The player's disc is checked and copied, and the game's program and overlays are read from the copy. The retail game is C
and comes with the package as a finished player. The prototype has other code, so its player is translated and compiled
from the copy. The result is tried, all in a new folder that takes the place of the old one at the very end. Saves and
settings are outside that folder.
"""
from __future__ import annotations

import argparse
import concurrent.futures
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

APP = Path(__file__).resolve().parent
KIT = next((folder / "psyq-recomp" for folder in (APP, APP.parent, APP.parent.parent)
            if (folder / "psyq-recomp/tools/psxhost.py").is_file()), APP / "psyq-recomp")
sys.path[:0] = [str(APP), str(APP / "tools"), str(KIT / "tools")]
import psxhost  # noqa: E402  what differs between Windows and Linux
from disc_setup import OtherEdition, digest, extract_boot, resolve_disc  # noqa: E402

PROJECT = "OpenMKSF"
EDITIONS = {"us": "slus_00824", "p1999": "p1999"}               # and what each is called in config/ and the engine
TITLES = {"us": PROJECT, "p1999": PROJECT + ", May 1999 prototype"}
NEEDS_DISC, OTHER_EDITION = 10, 11                              # exit codes the launcher acts on
NO_WINDOW = getattr(subprocess, "CREATE_NO_WINDOW", 0)
# What psyq-recomp's tests/check_package.py tries: programs to build, those that are finished, and pages of the launcher.
TARGETS = (EDITIONS["p1999"],)
FINISHED = (EDITIONS["us"],)
PAGES = ("setup", "ready", "working", "wrong", "picture", "controls", "game", "levels", "log", "update")
EDITION_PAGES = tuple(EDITIONS)


def player(target=None):
    return psxhost.program("play")


def home():
    """The user's files: settings.txt, and a folder for each edition with its game, save and log."""
    return psxhost.data_folder() / PROJECT


def say(message):
    print(message, flush=True)


def invoke(command, work, env, stage, timeout=240, expected=0):
    result = subprocess.run(command, cwd=work, env=env, capture_output=True, timeout=timeout, creationflags=NO_WINDOW)
    if result.returncode != expected:
        details = (result.stderr or result.stdout).decode("utf-8", "replace").strip()
        if details:
            say(details[-2200:])
        raise RuntimeError(f"{stage} failed (exit {result.returncode}). See setup.log for details.")


# ---- what the player chose ------------------------------------------------------------------------------------------
def levels(edition):
    """Where a new game can start, {name: title}."""
    rows = [line.split("\t") for line in (APP / "levels.tsv").read_text(encoding="utf-8").splitlines()]
    return {name: title for owner, name, title in rows if owner == edition}


def settings():
    """settings.tsv, which the launcher draws its pages from: {setting: (editions, needs, {value: options}, usual value)}."""
    found = {}
    for line in (APP / "settings.tsv").read_text(encoding="utf-8").splitlines():
        if not line or line.startswith("#"):
            continue
        name, *rest = line.split("\t")
        if name:
            _, _, editions, needs, _ = rest
            setting = found[name] = [editions, needs.split(), {}, None]
        else:
            value, _, options = rest
            if value.endswith("*"):
                value = setting[3] = value[:-1]
            setting[2][value] = options.split()
    return found


def player_options(edition, chosen):
    """The player's options for the lines of settings.txt in `chosen`. Whatever they do not say is as usual."""
    table = settings()
    said = dict(line.split(None, 1) for line in chosen.splitlines() if len(line.split()) == 2)
    now = {name: said[name] if said.get(name) in values else usual for name, (_, _, values, usual) in table.items()}
    options = []
    for name, (editions, needs, values, _) in table.items():
        if editions in ("*", edition) and (not needs or now[needs[0]] == needs[1]):
            options += values[now[name]]
    return options


# ---- building the game ----------------------------------------------------------------------------------------------
def make_player(disc, boot, work, edition):
    """The player's program and SDL3, into `work`"""
    if EDITIONS[edition] in FINISHED:
        shutil.copy(APP / "engine" / psxhost.program(EDITIONS[edition]), work / player())       # and that it can be run
    else:
        compile_game(disc, boot, work, edition)
    shutil.copyfile(APP / "engine" / psxhost.SDL, work / psxhost.SDL)


def compile_game(disc, boot, work, edition):
    import build_headless
    target = EDITIONS[edition]
    with tempfile.TemporaryDirectory(prefix="compile-", dir=work) as temp:
        build = Path(temp)
        cc = psxhost.Compiler(APP, build)
        command = [sys.executable, "-I", "-B", "-X", "utf8", KIT / "recomp/psxrecomp.py",
                   boot, "--out", build, "--config", APP / "config" / f"{target}.json"]
        for name, path, base in build_headless.overlays(
                KIT, str(disc), None, build / "overlays", APP / "data" / f"overlays-{edition}.tsv"):
            command += ["--overlay", f"{name}={path}@{base:#x}"]
        say("Translating your executable and overlays…")
        invoke(command, build, cc.env, "Translation")
        units = sorted(path.name for pattern in ("recomp_*.c", "ovl_*.c") for path in build.glob(pattern))
        if "recomp_table.c" not in units:
            raise RuntimeError("No translated functions were generated. Extract the complete download again.")

        def compile_one(source):
            invoke(cc.compile(source), build, cc.env, f"Compiling {source}")

        say(f"Compiling 0 of {len(units)} files…")
        with concurrent.futures.ThreadPoolExecutor(max_workers=min(os.cpu_count() or 1, psxhost.JOBS)) as pool:
            jobs = [pool.submit(compile_one, source) for source in units]
            for i, job in enumerate(concurrent.futures.as_completed(jobs), 1):
                job.result()
                say(f"Compiling {i} of {len(units)} files…")
        say("Linking the player…")
        invoke(cc.link(target, work / player(), units), build, cc.env, "Linking")


def player_command(directory, manifest):
    stack = (manifest.get("system_cnf") or {}).get("STACK")
    if not stack:
        stack = f"{int(manifest['boot']['s_addr'], 16) - 0xF0:08x}"
    # Narrow C file I/O only sees relative ASCII names, even under a Unicode user profile.
    return [directory / player(), Path(manifest["boot"]["path"]).name, "--disc", "disc.bin",
            "--stack", "0x" + stack, "--disable-device", "sio0,cdrom,gpu,mdec,spu,dma,irq,timers"]


def check_player(directory, manifest, reference=None):
    """Run the player for three frames, or through a recorded run and compare it."""
    env = dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy")
    frames = reference["frames"] if reference else 3
    with tempfile.TemporaryDirectory(dir=directory) as temp:
        folder = Path(temp).name
        report, frame = Path(folder) / "report.txt", Path(folder) / "frame.ppm"
        invoke([*player_command(directory, manifest), "--renderer", "cpu", "--mute", "--unthrottled",
                "--frames", str(frames), "--report", report, "--frame", frame], directory, env,
               "The player's check", timeout=180, expected=6)
        text = (directory / report).read_text(encoding="utf-8", errors="replace")
        if not text.startswith("stop: budget used up at ") or f" cycles, {frames} frames\n" not in text:
            raise RuntimeError("The player did not reach the last frame of its check.")
        if reference:
            expected = reference["expected"]
            if (f"virtual time: {expected['cycles']} cycles," not in text or
                    digest(directory / frame) != expected["frame_sha256"]):
                raise RuntimeError("The opening movie differs from the recorded run.")
            say(f"Verified {frames} frames, {expected['cycles']} cycles and the last frame's picture.")


def cached(directory, manifest, version):
    """Whether `directory` has the whole game, built by this version."""
    try:
        receipt = json.loads((directory / "installed.json").read_text(encoding="utf-8"))
        boot = directory / Path(manifest["boot"]["path"]).name
        return (receipt["version"] == version and
                (directory / "disc.bin").stat().st_size == manifest["image"]["bytes"] and
                digest(directory / "disc.bin") == manifest["image"]["sha256"] and
                digest(boot) == manifest["boot"]["sha256"] and
                digest(directory / player()) == receipt["player"] and
                digest(directory / psxhost.SDL) == receipt["sdl"])
    except (OSError, ValueError, KeyError, TypeError):
        return False


def install(source, folder, edition, manifest, version):
    if shutil.disk_usage(folder).free < 550 * 1024 * 1024:
        raise ValueError(f"Free at least 650 MB where {folder} is and try again.")
    with tempfile.TemporaryDirectory(prefix="setup-", dir=folder) as staging:
        stage = Path(staging)
        game = stage / "game"
        game.mkdir()
        say("Copying your disc…")
        disc = game / "disc.bin"
        shutil.copyfile(source, disc)
        if digest(disc) != manifest["image"]["sha256"]:
            raise ValueError("The copy of the disc did not verify. Please try again.")
        say("Reading the game's program…")
        boot = extract_boot(disc, manifest, game, KIT)
        make_player(disc, boot, game, edition)
        say("Testing the new player…")
        check_player(game, manifest)
        receipt = {"version": version, "player": digest(game / player()), "sdl": digest(game / psxhost.SDL)}
        (game / "installed.json").write_text(json.dumps(receipt), encoding="utf-8")
        # Saves live outside this folder. Do not replace an unrelated one.
        current, old = folder / "game", folder / "previous"
        if current.exists():
            if not (current / "installed.json").is_file() or old.exists():
                raise RuntimeError(f"Please check the game and previous folders in {folder} before you try again.")
            current.rename(old)
        try:
            game.rename(current)
        except OSError:
            if old.exists():
                old.rename(current)
            raise
        if old.is_dir():
            remove_old_install(old, boot.name)
    say("Setup complete.")


def remove_old_install(directory, boot):
    # Remove only files that the launcher installed. Preserve any user additions.
    if not (directory / "installed.json").is_file():
        return
    for name in ("disc.bin", boot, player(), psxhost.SDL, "installed.json"):
        (directory / name).unlink(missing_ok=True)
    try:
        directory.rmdir()
    except OSError:
        say(f"Additional files were preserved in {directory}.")


def disc_of(edition):
    return json.loads((APP / "data" / f"disc-{edition}.json").read_text(encoding="utf-8"))


# ---- playing --------------------------------------------------------------------------------------------------------
def play(command, folder):
    """The game in its window. What the player has to say goes into the log, and its last word into a failure's message."""
    last = "Check the log."
    with subprocess.Popen(command, cwd=folder, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                          creationflags=NO_WINDOW) as running:
        for line in running.stdout:
            line = line.decode("utf-8", "replace").strip()
            if line and not line.startswith("[game]"):          # the game's own debugging messages
                say(line)
                last = line
    if running.returncode not in (0, 5):
        raise RuntimeError(f"The player stopped with exit {running.returncode}. {last}")


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--edition", choices=tuple(EDITIONS), default="us")
    parser.add_argument("--disc", type=Path, help="set the game up from this image")
    parser.add_argument("--level", help="where new games start in this session")
    parser.add_argument("--setup-only", action="store_true")
    parser.add_argument("--smoke-test", action="store_true")
    args = parser.parse_args()
    edition = args.edition
    if args.level is not None and args.level not in levels(edition):
        raise ValueError(f"No level has that name. Choose from {', '.join(levels(edition))}.")
    manifest = disc_of(edition)
    version = (APP / "version.txt").read_text(encoding="ascii").strip()
    folder = home() / edition
    folder.mkdir(parents=True, exist_ok=True)
    current, old = folder / "game", folder / "previous"
    if not current.exists() and (old / "installed.json").is_file():
        old.rename(current)
    if args.disc is None and not (current / "disc.bin").is_file():
        return NEEDS_DISC
    say("Checking the disc and your copy of the game…")
    if args.disc is not None:
        disc = resolve_disc(args.disc, manifest, next(disc_of(other) for other in EDITIONS if other != edition))
    elif cached(current, manifest, version):
        disc = None
    else:
        disc = resolve_disc(current / "disc.bin", manifest)
    if disc:
        install(disc, folder, edition, manifest, version)
    if args.smoke_test:
        cases = json.loads((APP / "data" / f"runs-{edition}.json").read_text(encoding="utf-8"))["cases"]
        check_player(current, manifest, next(case for case in cases if case["name"] == "movie-1200"))
    elif not args.setup_only:
        saved = home() / "settings.txt"
        chosen = player_options(edition, saved.read_text(encoding="utf-8", errors="replace") if saved.is_file() else "")
        if (folder / "textures").is_dir():
            chosen += ["--texture-pack", "../textures"]
        if args.level:
            chosen += ["--option", "level=" + args.level]
        say("PLAYING")
        play([*player_command(current, manifest), "--card", "../save.mcd", "--title", TITLES[edition], *chosen], current)
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except OtherEdition as other:
        print(other, file=sys.stderr, flush=True)
        sys.exit(OTHER_EDITION)
    except (OSError, RuntimeError, ValueError, KeyError, subprocess.TimeoutExpired) as error:
        print(str(error).replace("\n", " "), file=sys.stderr, flush=True)
        sys.exit(1)

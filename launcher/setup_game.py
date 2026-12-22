"""Offline first-run preparation and launch, called by the edition's Windows GUI."""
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
KIT = APP / "psyq-recomp"
sys.path[:0] = [str(APP), str(APP / "tools")]
from disc_setup import digest, extract_boot, resolve_disc  # noqa: E402


def say(message):
    print(message, flush=True)


def invoke(command, work, env, stage, timeout=240, expected=0):
    result = subprocess.run(command, cwd=work, env=env, capture_output=True, timeout=timeout,
                            creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0))
    if result.returncode != expected:
        details = (result.stderr or result.stdout).decode("utf-8", "replace").strip()
        if details:
            say(details[-2200:])
        raise RuntimeError(f"{stage} failed (exit {result.returncode}). See setup.log for details.")


def levels(edition):
    """Where a new game can start, {name: title}. A package has its list, a checkout the runs through every level."""
    listed = APP / "levels.txt"
    if listed.is_file():
        return dict(line.split("\t") for line in listed.read_text(encoding="utf-8").splitlines() if line)
    cases = json.loads((APP.parent / "data" / f"levels-{edition}.json").read_text(encoding="utf-8"))["cases"]
    return {case["options"]["level"]: case["title"] for case in cases if "options" in case}


def compile_game(disc, boot, work, edition):
    import build_headless
    cc = APP / "cc" / "bin" / "clang.exe"
    engine = APP / "engine"
    cfg = "slus_00824" if edition == "us" else edition
    with tempfile.TemporaryDirectory(prefix="compile-", dir=work) as temp:
        build = Path(temp)
        env = dict(os.environ, TEMP=temp, TMP=temp, TMPDIR=temp)
        # Work with the bundled compiler and linker even on a machine with another SDK installed.
        env["PATH"] = os.pathsep.join([str(cc.parent), str(Path(os.environ["SystemRoot"]) / "System32")])
        for variable in ("INCLUDE", "LIB", "CPATH", "C_INCLUDE_PATH", "LIBRARY_PATH", "COMPILER_PATH"):
            env.pop(variable, None)
        command = [sys.executable, "-I", "-B", "-X", "utf8", KIT / "recomp/psxrecomp.py",
                   boot, "--out", build, "--config", APP / "config" / f"{cfg}.json"]
        for name, path, base in build_headless.overlays(
                KIT, str(disc), None, build / "overlays", APP / "data" / f"overlays-{edition}.tsv"):
            command += ["--overlay", f"{name}={path}@{base:#x}"]
        say("Translating your executable and overlays…")
        invoke(command, build, env, "Translation")
        units = sorted([*build.glob("recomp_*.c"), *build.glob("ovl_*.c")])
        if not units or not (build / "recomp_table.c").is_file():
            raise RuntimeError("No translated functions were generated. Please extract the complete release ZIP.")

        def compile_one(source):
            invoke([cc, "-std=c11", "-O1", "-w", "-fwrapv", "-fno-strict-aliasing",
                    "-I", KIT / "runtime", "-c", source.name, "-o", source.stem + ".o"],
                   build, env, f"Compiling {source.name}")

        say(f"Compiling 0 of {len(units)} files…")
        with concurrent.futures.ThreadPoolExecutor(max_workers=min(os.cpu_count() or 1, 3)) as pool:
            jobs = [pool.submit(compile_one, source) for source in units]
            for i, job in enumerate(concurrent.futures.as_completed(jobs), 1):
                job.result()
                say(f"Compiling {i} of {len(units)} files…")
        say("Linking the native player…")
        objects = json.loads((engine / "objects.json").read_text(encoding="utf-8"))
        invoke([cc, "-s", "-o", work / "play.exe", *[s.stem + ".o" for s in units],
                *[engine / obj for obj in objects], engine / "SDL3.lib", "-lws2_32"],
               build, env, "Linking")
        shutil.copyfile(engine / "SDL3.dll", work / "SDL3.dll")


def player_command(directory, manifest):
    stack = (manifest.get("system_cnf") or {}).get("STACK")
    if not stack:
        stack = f"{int(manifest['boot']['s_addr'], 16) - 0xF0:08x}"
    # Narrow C file I/O only sees relative ASCII names, even under a Unicode user profile.
    return [directory / "play.exe", Path(manifest["boot"]["path"]).name, "--disc", "disc.bin",
            "--stack", "0x" + stack, "--disable-device", "sio0,cdrom,gpu,mdec,spu,dma,irq,timers"]


def check_player(directory, manifest, reference=None):
    env = dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy")
    frames = reference["frames"] if reference else 3
    with tempfile.TemporaryDirectory(dir=directory) as temp:
        folder = Path(temp).name
        report, frame = Path(folder) / "report.txt", Path(folder) / "frame.ppm"
        invoke([*player_command(directory, manifest), "--renderer", "cpu", "--mute", "--unthrottled",
                "--frames", str(frames), "--report", report, "--frame", frame], directory, env,
               "Local player check", timeout=180, expected=6)
        text = (directory / report).read_text(encoding="utf-8", errors="replace")
        if not text.startswith("stop: budget used up at ") or f" cycles, {frames} frames\n" not in text:
            raise RuntimeError("The local player did not reach the requested frame.")
        if reference:
            expected = reference["expected"]
            if (f"virtual time: {expected['cycles']} cycles," not in text or
                    digest(directory / frame) != expected["frame_sha256"]):
                raise RuntimeError("The movie check differs from the recorded reference.")
            say(f"Verified {frames} frames, {expected['cycles']} cycles and the movie frame hash.")


def cached(directory, manifest, version):
    try:
        receipt = json.loads((directory / "installed.json").read_text(encoding="utf-8"))
        boot = directory / Path(manifest["boot"]["path"]).name
        return (receipt["version"] == version and
                (directory / "disc.bin").stat().st_size == manifest["image"]["bytes"] and
                digest(directory / "disc.bin") == manifest["image"]["sha256"] and
                digest(boot) == manifest["boot"]["sha256"] and
                digest(directory / "play.exe") == receipt["player"] and
                digest(directory / "SDL3.dll") == receipt["sdl"])
    except (OSError, ValueError, KeyError, TypeError):
        return False


def install(source, home, edition, manifest, version):
    if shutil.disk_usage(home).free < 550 * 1024 * 1024:
        raise ValueError("Free at least 650 MB on the local application data drive and try again.")
    with tempfile.TemporaryDirectory(prefix="setup-", dir=home) as staging:
        stage = Path(staging)
        game = stage / "game"
        game.mkdir()
        say("Copying your disc locally…")
        disc = game / "disc.bin"
        shutil.copyfile(source, disc)
        if digest(disc) != manifest["image"]["sha256"]:
            raise ValueError("The local disc copy did not verify. Please try again.")
        say("Extracting and verifying the boot file…")
        boot = extract_boot(disc, manifest, game, KIT)
        compile_game(disc, boot, game, edition)
        say("Testing the new player…")
        check_player(game, manifest)
        receipt = {"version": version, "player": digest(game / "play.exe"), "sdl": digest(game / "SDL3.dll")}
        (game / "installed.json").write_text(json.dumps(receipt), encoding="utf-8")
        # Saves live outside this directory. Do not replace an unrelated folder.
        current, old = home / "game", home / "previous"
        if current.exists():
            if not (current / "installed.json").is_file() or old.exists():
                raise RuntimeError(f"Please check the existing setup folders in {home} before retrying.")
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
    for name in ("disc.bin", boot, "play.exe", "SDL3.dll", "installed.json"):
        (directory / name).unlink(missing_ok=True)
    try:
        directory.rmdir()
    except OSError:
        say(f"Additional files were preserved in {directory}.")


def play(command, folder):
    """The game in its window. What the player has to say goes into the log, and its last word into a failure's message."""
    last = "Check the launcher log."
    with subprocess.Popen(command, cwd=folder, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                          creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0)) as player:
        for line in player.stdout:
            line = line.decode("utf-8", "replace").strip()
            if line and not line.startswith("[game]"):          # the game's own debugging messages
                say(line)
                last = line
    if player.returncode not in (0, 5):
        raise RuntimeError(f"Player stopped with exit {player.returncode}. {last}")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--disc", type=Path)
    parser.add_argument("--setup-only", action="store_true")
    parser.add_argument("--smoke-test", action="store_true")
    parser.add_argument("--level", help="where new games start in this session")
    args = parser.parse_args()
    edition = (APP / "edition.txt").read_text(encoding="ascii").strip()
    if edition not in ("us", "p1999"):
        raise ValueError("Invalid edition. Please extract the complete release ZIP.")
    if args.level is not None and args.level not in levels(edition):
        raise ValueError(f"No level has that name. Choose from {', '.join(levels(edition))}.")
    manifest = json.loads((APP / "data" / f"disc-{edition}.json").read_text(encoding="utf-8"))
    version = (APP / "build.txt").read_text(encoding="ascii").strip()
    home = Path(os.environ["LOCALAPPDATA"]) / "OpenMKSF" / edition
    home.mkdir(parents=True, exist_ok=True)
    current, old = home / "game", home / "previous"
    if not current.exists() and (old / "installed.json").is_file():
        old.rename(current)
    if args.disc is None and not (current / "disc.bin").is_file():
        return 10
    say("Checking the disc and local installation…")
    if args.disc is not None:
        disc = resolve_disc(args.disc, manifest)
    elif cached(current, manifest, version):
        disc = None
    else:
        disc = resolve_disc(current / "disc.bin", manifest)
    if disc:
        install(disc, home, edition, manifest, version)
    if args.smoke_test:
        reference = json.loads((APP / "movie.json").read_text(encoding="utf-8"))
        check_player(current, manifest, reference)
    elif not args.setup_only:
        say("PLAYING")
        chosen = ["--option", "level=" + args.level] if args.level else []
        play([*player_command(current, manifest), "--card", "../save.mcd", "--title", "OpenMKSF", "--mouse", *chosen], current)
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, RuntimeError, ValueError, KeyError, subprocess.TimeoutExpired) as error:
        print(str(error).replace("\n", " "), file=sys.stderr, flush=True)
        sys.exit(1)

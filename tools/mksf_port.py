#!/usr/bin/env python3
"""The port's tools for this game: what psyq-recomp's tools/port needs to know about it. See docs/port.md.

    python3 -B tools/mksf_port.py setup ../port-work --us SLUS_008.24 "Mortal Kombat - Special Forces (USA).bin"
    python3 -B tools/mksf_port.py read 80016894
    python3 -B tools/mksf_port.py check process_sleep

`setup` notes where your own files are, once. Everything made from the game stays in that folder, which has to be outside
the checkout. MKSF_PORT names it if it is not ../port-work.
"""
from __future__ import annotations

import json
import os
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import build_headless  # noqa: E402

ROOT = build_headless.ROOT
KIT = build_headless.toolkit()
sys.path.insert(0, str(KIT / "tools"))
sys.path.insert(0, str(KIT))
import port  # noqa: E402

WORK = Path(os.environ.get("MKSF_PORT") or ROOT.parent / "port-work").resolve()
CONFIG = {"us": "slus_00824", "p1999": "p1999"}
ADDED = ("bodies", "blood")                             # options for what is ours (src/added): the original knows nothing of it


def files(edition: str) -> dict:
    try:
        return json.loads((WORK / "files.json").read_text(encoding="utf-8"))[edition]
    except (OSError, KeyError):
        raise SystemExit(f"{WORK} knows no files for {edition}: run `mksf_port.py setup` first, or set MKSF_PORT") from None


def overlays(edition: str):
    def found():
        return build_headless.overlays(KIT, files(edition)["disc"], None, WORK / edition / "overlays",
                                       ROOT / "data" / f"overlays-{edition}.tsv")
    return found


class WithCard(list):
    """The arguments of a run that has a memory card. The run writes to it, so each play gets a new one: whoever takes the
    arguments from here to play them finds a card with nothing on it, not even formatted."""

    def __init__(self, arguments: list[str], card: Path):
        super().__init__([*arguments, "--card", str(card)])
        self.card = card

    def __iter__(self):
        self.card.parent.mkdir(parents=True, exist_ok=True)
        blank = self.card.with_suffix(f".{os.getpid()}")
        blank.write_bytes(bytes(128 * 1024))
        blank.replace(self.card)                    # a new file: another play may still have the old one open
        return super().__iter__()


def runs(edition: str):
    """the recorded runs of all sets, as arguments for the headless runner"""
    def found():
        disc = json.loads((ROOT / "data" / f"disc-{edition}.json").read_text(encoding="utf-8"))
        stack = (disc.get("system_cnf") or {}).get("STACK") or f"{int(disc['boot']['s_addr'], 16) - 0xF0:08x}"
        cases = []
        for which in ("runs", "levels", "play"):
            path = ROOT / "data" / f"{which}-{edition}.json"
            if not path.is_file():
                continue
            manifest = json.loads(path.read_text(encoding="utf-8"))
            for case in manifest["cases"]:
                arguments = [files(edition)["exe"], "--stack", "0x" + stack, "--waits", "0", "--frames", str(case["frames"]),
                             "--disc", files(edition)["disc"], "--disable-device", ",".join(manifest["disable_devices"])]
                arguments += ["--input", str(ROOT / case["input"])] if case.get("input") else []
                for name, value in case.get("options", {}).items():
                    if name not in ADDED:
                        arguments += ["--option", f"{name}={value}"]
                for poke in case.get("pokes", []):
                    arguments += ["--poke", poke]
                if case.get("card"):
                    arguments = WithCard(arguments, WORK / edition / "cards" / f"{case['name']}.mcd")
                cases.append((case["name"], arguments))
        return cases
    return found


def sources() -> list[Path]:
    return [*(KIT / "runtime" / name for name in build_headless.RUNTIME_SOURCES), *sorted((ROOT / "src").glob("*.c"))]


def added() -> list[Path]:
    return sorted((ROOT / "src" / "added").glob("*.c"))


def edition(name: str, code: tuple[tuple[int, int], ...], gp: int, switches: tuple[int, ...], shows: int,
            memory: tuple[tuple[int, int], ...] = (), usual: tuple[str, ...] = ()) -> port.Edition:
    disc = json.loads((ROOT / "data" / f"disc-{name}.json").read_text(encoding="utf-8"))
    return port.Edition(name=name, exe_sha256=disc["boot"]["sha256"], config=f"config/{CONFIG[name]}.json", code=code, gp=gp,
                        overlays=overlays(name), exe=lambda: Path(files(name)["exe"]), runs=runs(name),
                        own_overlays=lambda overlay: overlay != "movilib.ovr", switches=switches, shows=(shows,),
                        gives_memory=memory, usual=usual)


GAME = port.Game(
    name="OpenMKSF", root=ROOT, script="tools/mksf_port.py", work=WORK, sources=sources, added=added,
    # the game, then Midway's sound driver, which has parts of Sony's libspu in between
    editions=(edition("us", ((0x80010000, 0x8007D590), (0x80090E4C, 0x80096C64), (0x80097B24, 0x8009823C),
                             (0x8009866C, 0x8009B188)), 0x800B43CC, (0x800164C0, 0x80016538), 0x8008AE38,
                      ((0x80019E2C, 0),),                       # heap_allocate
                      ("g_processes_run=1", "g_running=g_processes")),      # a process runs. Without one, the first sleep is a fault.
              edition("p1999", ((0x80010000, 0x8005F3F0), (0x80070C4C, 0x80076A64), (0x80077924, 0x8007803C),
                                (0x8007846C, 0x8007AF88)), 0x800959B8, (0x800151B0, 0x80015228), 0x8006D228)),
)


def setup(argv: list[str]) -> int:
    import argparse
    parser = argparse.ArgumentParser(prog="tools/mksf_port.py setup")
    parser.add_argument("work", type=Path, help="folder outside the checkout for everything made from the game")
    for name, what in (("us", "SLUS_008.24"), ("p1999", "PSX.EXE")):
        parser.add_argument(f"--{name}", nargs=2, metavar=("EXE", "DISC"), help=f"{what} from your disc, and the disc's .bin")
    args = parser.parse_args(argv)
    work = args.work.resolve()
    if work == ROOT or ROOT in work.parents:
        parser.error("choose a folder outside the checkout")
    work.mkdir(parents=True, exist_ok=True)
    note = work / "files.json"
    known = json.loads(note.read_text(encoding="utf-8")) if note.is_file() else {}
    for name in CONFIG:
        if given := getattr(args, name):
            known[name] = {"exe": str(Path(given[0]).resolve()), "disc": str(Path(given[1]).resolve())}
    note.write_text(json.dumps(known, indent=2) + "\n", encoding="utf-8")
    print(f"{note}: {', '.join(known) or 'nothing yet'}")
    return 0


if __name__ == "__main__":
    sys.exit(setup(sys.argv[2:]) if sys.argv[1:2] == ["setup"] else port.main(GAME))

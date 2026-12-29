"""Build the Windows x64 package, on Linux or Windows: see docs/releasing.md. It takes no disc and no built player."""
import json
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import build_play  # noqa: E402
sys.path.insert(0, str(build_play.headless.toolkit() / "tools"))
import psxpackage  # noqa: E402

TITLE = "OpenMKSF"
EDITIONS = build_play.headless.TARGETS
RECOMPILED = ("p1999",)                                     # on the player's computer, from his own disc


def sources():
    """What the source build compiles, so that a new file cannot be left out of a release. Both editions use all of it."""
    names = sorted(path.name for path in (ROOT / "src").glob("*.c"))
    return {EDITIONS[edition]: names for edition in RECOMPILED}


def ports():
    """The retail game, which is all C: it is in the package as a finished program (docs/port.md)."""
    names = sorted(path.relative_to(ROOT / "src").as_posix() for path in (ROOT / "src").rglob("*.c"))
    places = build_play.headless.overlay_table(ROOT / "data/overlays-us.tsv")
    return {EDITIONS["us"]: psxpackage.Port(config="config/slus_00824.json", sources=tuple(names),
                                            overlays=tuple((name, size, base) for name, (_, base, size) in places.items()))}


def extras():
    """The other files of ours in the package, with the scripts of the recorded runs."""
    files = ["tools/mksf_cdf.py", "tools/mksf_mcp.py"]
    for edition in EDITIONS:
        runs = f"data/runs-{edition}.json"
        cases = json.loads((ROOT / runs).read_text(encoding="utf-8"))["cases"]
        files += [f"data/disc-{edition}.json", f"data/overlays-{edition}.tsv", runs, *[c["input"] for c in cases if c.get("input")]]
    return list(dict.fromkeys(files))


if __name__ == "__main__":
    psxpackage.main(ROOT, TITLE, "", build_play.RUNTIME_SOURCES, sources(), extras(), region="", ports=ports())

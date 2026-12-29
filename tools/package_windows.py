"""Build the Windows x64 package, on Linux or Windows: see docs/releasing.md. It takes no disc and no built player."""
import json
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import build_play  # noqa: E402

TITLE = "OpenMKSF"
EDITIONS = {"us": "slus_00824", "p1999": "p1999"}


def sources():
    """What the source build compiles, so that a new file cannot be left out of a release. Both editions use all of it."""
    names = sorted(path.name for path in (ROOT / "src").glob("*.c"))
    return {target: names for target in EDITIONS.values()}


def extras():
    """The other files of ours in the package, with the scripts of the recorded runs."""
    files = ["tools/mksf_cdf.py", "tools/mksf_mcp.py"]
    for edition in EDITIONS:
        runs = f"data/runs-{edition}.json"
        cases = json.loads((ROOT / runs).read_text(encoding="utf-8"))["cases"]
        files += [f"data/disc-{edition}.json", f"data/overlays-{edition}.tsv", runs, *[c["input"] for c in cases if c.get("input")]]
    return list(dict.fromkeys(files))


if __name__ == "__main__":
    sys.path.insert(0, str(build_play.headless.toolkit() / "tools"))
    import psxpackage
    psxpackage.main(ROOT, TITLE, "", build_play.RUNTIME_SOURCES, sources(), extras(), region="")

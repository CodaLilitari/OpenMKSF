"""Read a user's BIN or single-track CUE and stage this edition's verified boot file."""
from __future__ import annotations

import hashlib
from pathlib import Path, PureWindowsPath
import re
import sys
import tempfile

from psxhost import existing


class OtherEdition(ValueError):
    """A good image, but not of the edition that was chosen."""


def name_of(manifest: dict) -> str:
    return "May 11, 1999 prototype" if manifest.get("target") == "p1999" else "US retail (SLUS-00824)"


def digest(path: Path) -> str:
    sha = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            sha.update(block)
    return sha.hexdigest()


def _cue_bin(sheet: Path) -> Path:
    """Resolve a relative FILE without opening anything outside the CUE directory."""
    with sheet.open("rb") as stream:
        raw = stream.read(65537)
    if len(raw) > 65536:
        raise ValueError("This CUE is unusually large. Select its single BIN file directly.")
    try:
        text = raw.decode("utf-8-sig")
    except UnicodeDecodeError:
        text = raw.decode("cp1252", errors="replace")

    # Both supported editions are single-track raw XA images. The runtime uses
    # the bare BIN from sector zero, so do not silently drop a track offset.
    lines = [line.strip() for line in text.splitlines()
             if re.match(r"^\s*(FILE|TRACK|INDEX)\b", line, re.I)]
    file = re.fullmatch(r'FILE\s+(?:"([^"]+)"|(\S+))\s+BINARY', lines[0], re.I) if lines else None
    if (not file or len(lines) != 3 or not re.fullmatch(r"TRACK\s+0?1\s+MODE2/2352", lines[1], re.I)
            or not re.fullmatch(r"INDEX\s+0?1\s+00:00:00", lines[2], re.I)):
        raise ValueError("Select a single-track MODE2/2352 CUE or its original BIN file.")

    name = file[1] or file[2]
    relative = PureWindowsPath(name)
    if (relative.anchor or ".." in relative.parts or ":" in name or "\0" in name
            or relative.suffix.lower() != ".bin"):
        raise ValueError("The CUE must name a relative BIN file. Select the BIN directly.")
    folder = sheet.parent
    image = existing(folder.joinpath(*relative.parts)).resolve()
    if not image.is_relative_to(folder) or image.suffix.lower() != ".bin":
        raise ValueError("The CUE must point to a BIN within its folder. Select the BIN directly.")
    if not image.is_file():
        raise ValueError("The BIN named in this CUE is missing. Locate it and select it directly.")
    return image


def resolve_disc(selected: Path, manifest: dict, other: dict | None = None) -> Path:
    """Return an absolute path to the raw BIN after checking its size and full SHA-256. `other`: the other edition."""
    edition = name_of(manifest)
    expected = manifest["image"]
    try:
        image = selected.resolve()
        if not image.is_file():
            raise ValueError("The disc file is missing. Select your BIN or CUE again.")
        if image.suffix.lower() == ".cue":
            image = _cue_bin(image)
        elif image.suffix.lower() != ".bin":
            raise ValueError("Select an uncompressed .bin image or its single-track .cue file.")
        if other and image.stat().st_size == other["image"]["bytes"]:
            raise OtherEdition(f"This is an image of the {name_of(other)}.")
        if image.stat().st_size != expected["bytes"]:
            raise ValueError(f"Wrong image size. Select the {edition} BIN ({expected['bytes']:,} bytes).")
        if digest(image) != expected["sha256"]:
            raise ValueError(f"Image checksum mismatch. Select an unmodified {edition} BIN.")
        return image
    except (OSError, RuntimeError) as error:
        raise ValueError("Cannot read the disc file. Check its location and permissions.") from error


def extract_boot(disc: Path, manifest: dict, destination: Path, toolkit: Path) -> Path:
    """Read only the edition's named executable. Publish it after both checks succeed."""
    sys.path.insert(0, str(toolkit / "tools"))
    try:
        import psxdisc
    finally:
        sys.path.pop(0)

    boot = manifest["boot"]
    try:
        with psxdisc.Disc(str(disc)) as source:
            entry = source.find(boot["path"])
            if entry.is_dir or entry.size != boot["bytes"]:
                raise ValueError("Wrong boot file size. Select a fresh copy of this edition's disc.")
            blob = source.read_file(entry)
    except (OSError, psxdisc.DiscError, IndexError) as error:
        raise ValueError("Cannot read the boot file. Check your disc image and try again.") from error
    if hashlib.sha256(blob).hexdigest() != boot["sha256"]:
        raise ValueError("Boot file checksum mismatch. Select a fresh copy of this edition's disc.")

    destination.mkdir(parents=True, exist_ok=True)
    output = destination / Path(boot["path"]).name
    with tempfile.TemporaryDirectory(dir=destination) as folder:
        staged = Path(folder) / output.name
        staged.write_bytes(blob)
        staged.replace(output)
    return output

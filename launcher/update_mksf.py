"""Check public OpenMKSF releases and unpack an approved Windows edition beside this one."""
from __future__ import annotations

import argparse
import hashlib
import http.client
import json
import os
from pathlib import Path
import re
import shutil
import stat
import sys
import tempfile
import time
from typing import NamedTuple
import urllib.parse
import urllib.request
import zipfile
import zlib

ROOT = Path(__file__).resolve().parents[1]
TITLES = {"us": "OpenMKSF-US", "p1999": "OpenMKSF-Prototype"}
API = "https://api.github.com/repos/CodaLilitari/OpenMKSF/releases?per_page=100"
DOWNLOAD = "https://github.com/CodaLilitari/OpenMKSF/releases/download"
MAX_DOWNLOAD = 128 * 1024 * 1024
MAX_UNPACKED = 512 * 1024 * 1024
NUMBER = r"(0|[1-9][0-9]{0,5})"
TAG = re.compile(rf"v{NUMBER}\.{NUMBER}\.{NUMBER}(?:-preview\.{NUMBER})?")
SHA256 = re.compile(r"[0-9a-f]{64}")


class UpdateError(Exception):
    """A short message suitable for the launcher, without local paths or signed URLs."""


class Package(NamedTuple):
    tag: str
    digest: str
    size: int


class Version(NamedTuple):
    major: int
    minor: int
    patch: int
    stable: bool
    preview: int


def version(tag):
    match = TAG.fullmatch(tag) if isinstance(tag, str) else None
    if not match:
        raise UpdateError("Invalid OpenMKSF version.")
    major, minor, patch, preview = match.groups()
    # The final release sorts above every preview of the same version.
    return Version(int(major), int(minor), int(patch), preview is None, int(preview or 0))


class ReleaseRedirect(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, req, fp, code, msg, headers, newurl):
        url = urllib.parse.urlsplit(newurl)
        if (req.full_url == API or url.scheme != "https" or
                url.netloc not in ("release-assets.githubusercontent.com", "objects.githubusercontent.com")):
            raise UpdateError("Unexpected release redirect.")
        return super().redirect_request(req, fp, code, msg, headers, newurl)


def fetch(url, timeout):
    request = urllib.request.Request(url, headers={"User-Agent": "OpenMKSF-updater"})
    return urllib.request.build_opener(ReleaseRedirect()).open(request, timeout=timeout)


def chunks(url, limit, seconds):
    deadline = time.monotonic() + seconds
    with fetch(url, min(seconds, 15)) as response:
        while True:
            chunk = response.read1(256 * 1024)
            if time.monotonic() > deadline:
                raise UpdateError("Update request timed out.")
            if not chunk:
                return
            limit -= len(chunk)
            if limit < 0:
                raise UpdateError("Update response exceeds the expected size.")
            yield chunk


def latest(root, title):
    current = version((root / "app/version.txt").read_text(encoding="ascii").strip())
    releases = json.loads(b"".join(chunks(API, 4 * 1024 * 1024, 5)))
    if not isinstance(releases, list):
        raise UpdateError("Invalid release list.")
    best, selected = current, None
    for release in releases:
        tag = release.get("tag_name")
        if release.get("draft") is not False or not isinstance(tag, str) or not TAG.fullmatch(tag):
            continue
        candidate = version(tag)
        if (current.stable and not candidate.stable) or candidate <= best:
            continue
        preview = not candidate.stable
        if release.get("prerelease") is not preview:
            continue
        best, selected = candidate, release
    if not selected:
        return None

    name = title + "-win64.zip"
    assets = [asset for asset in selected["assets"] if asset["name"] == name]
    if len(assets) != 1 or assets[0].get("state") != "uploaded":
        raise UpdateError("Expected one uploaded ZIP for this edition.")
    asset = assets[0]
    size, digest = asset.get("size"), asset.get("digest")
    if (type(size) is not int or not 0 < size <= MAX_DOWNLOAD or
            not isinstance(digest, str) or not re.fullmatch(r"sha256:[0-9a-f]{64}", digest)):
        raise UpdateError("Missing or invalid release size or SHA-256.")
    return Package(selected["tag_name"], digest[7:], size)


def edition(root):
    target = (root / "app/edition.txt").read_text(encoding="ascii").strip()
    if target not in TITLES:
        raise UpdateError("Unknown OpenMKSF edition.")
    return target


def check(root, manual=False):
    target = edition(root)
    home = Path(os.environ["LOCALAPPDATA"]) / "OpenMKSF" / target
    enabled = (home / "auto-update.txt").is_file()
    stamp = home / "last-update-check"
    if not manual and (not enabled or
                       (stamp.is_file() and 0 <= time.time() - stamp.stat().st_mtime < 86400)):
        return "skip"
    title = TITLES[target]
    result = latest(root, title)
    if enabled:
        stamp.touch()
    if not result:
        return "none"
    if os.path.lexists(root.parent / f"{title}-{result.tag}"):
        return f"exists {result.tag}"
    return f"available {result.tag} {result.digest}"


def download(title, package, path):
    # No URLs or filenames supplied by a response are used to make requests.
    url = f"{DOWNLOAD}/{package.tag}/{title}-win64.zip"
    digest = hashlib.sha256()
    with path.open("xb") as out:
        for block in chunks(url, package.size, 300):
            digest.update(block)
            out.write(block)
        if out.tell() != package.size or digest.hexdigest() != package.digest:
            raise UpdateError("The download size or SHA-256 did not match the approved release.")


def unpack(path, dest, target, tag):
    """Accept only the packager's single tree of regular files in a fresh directory."""
    title = TITLES[target]
    launcher = title + ".exe"
    cfg = "slus_00824" if target == "us" else target
    required = {launcher, "Start here.txt", "app/edition.txt", "app/version.txt", "app/build.txt",
                "app/setup_game.py", "app/update_mksf.py", "app/python/python.exe", "app/cc/bin/clang.exe",
                "app/disc_setup.py", "app/movie.json", "app/tools/mksf_mcp.py", f"app/data/runs-{target}.json",
                "app/tools/build_headless.py", "app/tools/mksf_cdf.py", "app/psyq-recomp/recomp/psxrecomp.py",
                "app/engine/objects.json", "app/engine/SDL3.dll", "app/engine/SDL3.lib",
                f"app/config/{cfg}.json", f"app/data/disc-{target}.json", f"app/data/overlays-{target}.tsv"}
    required.update({"app/runs/warehouse-forward.txt"} if target == "us" else
                    {"app/runs/p1999-start.txt", "app/runs/p1999-sonya.txt"})
    with zipfile.ZipFile(path) as archive:
        files = archive.infolist()
        if len(files) > 4096 or sum(f.file_size for f in files) > MAX_UNPACKED:
            raise UpdateError("Unpacked release exceeds the allowed size or file count.")
        seen = set()
        for member in files:
            parts = member.orig_filename.split("/")
            if (member.filename != member.orig_filename or parts[0] != title or not 2 <= len(parts) <= 24 or
                    any(not re.fullmatch(r"[A-Za-z0-9_+-][A-Za-z0-9_+. -]{0,119}", p) or
                        p.endswith((" ", ".")) or
                        re.fullmatch(r"CON|PRN|AUX|NUL|COM[0-9]|LPT[0-9]", p.split(".")[0].rstrip().upper())
                        for p in parts[1:])):
                raise UpdateError("Invalid path in release ZIP.")
            name = "/".join(parts[1:])
            if ((name not in (launcher, "Start here.txt") and not name.startswith("app/")) or
                    name.lower().endswith((".bin", ".cue", ".iso", ".mcd", ".ovr", ".cdf"))):
                raise UpdateError("Unexpected file in release ZIP.")
            if (name.lower() in seen or stat.S_IFMT(member.external_attr >> 16) not in (0, stat.S_IFREG)
                    or member.flag_bits & 1 or member.compress_type not in (zipfile.ZIP_STORED, zipfile.ZIP_DEFLATED)):
                raise UpdateError("Invalid or duplicate file in release ZIP.")
            seen.add(name.lower())
            if member.file_size:
                required.discard(name)
        if required:
            raise UpdateError("The release is incomplete or for a different edition.")
        for field, expected in (("edition", target), ("version", tag)):
            member = archive.getinfo(f"{title}/app/{field}.txt")
            if member.file_size > 128 or archive.read(member).strip() != expected.encode("ascii"):
                raise UpdateError("The release edition or version does not match.")

        dest.mkdir()
        for member in files:
            out = dest / member.filename.split("/", 1)[1]
            out.parent.mkdir(parents=True, exist_ok=True)
            with archive.open(member) as source, out.open("xb") as output:
                shutil.copyfileobj(source, output)


def install(root, tag, digest):
    if not TAG.fullmatch(tag) or not SHA256.fullmatch(digest):
        raise UpdateError("Invalid update confirmation.")
    target = edition(root)
    title = TITLES[target]
    dest = root.parent / f"{title}-{tag}"
    if any((p / ".git").exists() for p in (root, *root.parents)):
        raise UpdateError("Use an unpacked release outside Git.")
    if os.path.lexists(dest):
        raise UpdateError("The update folder already exists.")
    result = latest(root, title)
    if not result or (result.tag, result.digest) != (tag, digest):
        raise UpdateError("The release changed since confirmation. Check again.")
    # Staging beside the old installation allows a single rename on the same volume.
    # On Windows rename also fails if a new destination appears during that operation.
    with tempfile.TemporaryDirectory(prefix=".mksf-", dir=root.parent) as tmp:
        archive, staged = Path(tmp) / "download.zip", Path(tmp) / "new"
        download(title, result, archive)
        unpack(archive, staged, target, tag)
        if os.path.lexists(dest):
            raise UpdateError("The update folder already exists.")
        staged.rename(dest)
    return f"installed {tag}"


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    action = parser.add_mutually_exclusive_group(required=True)
    action.add_argument("--check", action="store_true")
    action.add_argument("--install", nargs=2, metavar=("TAG", "SHA256"))
    parser.add_argument("--manual", action="store_true", help="Check once regardless of the saved preference.")
    args = parser.parse_args(argv)
    if args.manual and not args.check:
        parser.error("--manual requires --check")
    try:
        print(check(ROOT, args.manual) if args.check else install(ROOT, *args.install))
        return 0
    except UpdateError as error:
        print(error, file=sys.stderr)
    except (OSError, http.client.HTTPException):
        print("Update failed. Check the connection, free space and folder permissions.", file=sys.stderr)
    except (ValueError, TypeError, AttributeError, KeyError, RecursionError, NotImplementedError,
            EOFError, zipfile.BadZipFile, zlib.error):
        print("Invalid release metadata or damaged ZIP file.", file=sys.stderr)
    return 1


if __name__ == "__main__":
    sys.exit(main())

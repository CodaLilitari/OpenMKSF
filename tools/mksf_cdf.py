#!/usr/bin/env python3
"""List and extract Midway CDF archives from Mortal Kombat: Special Forces (SF.CDF and the .cdf files inside it).

Read-only; standard library only; Python 3.10 or newer.

    python -B tools/mksf_cdf.py ls ../psx-work/extracted/SF.CDF
    python -B tools/mksf_cdf.py ls ../psx-work/extracted/SF.CDF --recursive --tsv ../psx-work/cdf.tsv
    python -B tools/mksf_cdf.py extract ../psx-work/extracted/SF.CDF ../psx-work/cdf mot_base.ovr level1.ovr

Format, as read from the US disc (see docs/disc-notes.md): a table of 20-byte
records at the start of the archive. Record 0 holds the archive's own name
(12 bytes, NUL-padded), the number of members (the records that follow it), and
the archive's total size. Every other record holds a name (12 bytes, NUL-padded
unless the name fills all 12), a byte offset from the start of the archive and
a size. In SF.CDF the offsets are multiples of 2048, one CD sector; in the
archives inside it, members are packed from the end of the table. Archives
nest: a record can be another .cdf in the same format. A few nested archives
list the same name twice (with the same contents on the US disc); `extract`
writes the second copy as `name~2.ext`.

The count was first read as including record 0, which dropped the last member
of every archive; the game's own reader showed otherwise (docs/second-run.md).
"""
from __future__ import annotations

import argparse
import hashlib
import os
import struct
import sys
from dataclasses import dataclass

RECORD = struct.Struct("<12sII")


@dataclass
class Member:
    name: str
    offset: int
    size: int
    path: str  # name prefixed with the names of the archives that contain it


class CdfError(Exception):
    pass


def read_table(data: bytes, base: int = 0, prefix: str = "") -> tuple[str, list[Member]]:
    """The archive's own name and its members. `base` is the archive's offset in `data`."""
    if len(data) - base < RECORD.size:
        raise CdfError("too short for a CDF header")
    raw_name, count, total = RECORD.unpack_from(data, base)
    name = raw_name.split(b"\x00", 1)[0].decode("ascii", "replace")
    if not 1 <= count <= 65536 or (count + 1) * RECORD.size > total or base + total > len(data):
        raise CdfError(f"{prefix or 'archive'}: implausible header (count {count}, size {total})")
    members = []
    for index in range(1, count + 1):
        raw, offset, size = RECORD.unpack_from(data, base + index * RECORD.size)
        member_name = raw.split(b"\x00", 1)[0].decode("ascii", "replace")
        if offset + size > total:
            raise CdfError(f"{member_name}: runs past the end of {name}")
        members.append(Member(member_name, base + offset, size, f"{prefix}{member_name}"))
    return name, members


def walk(data: bytes, recursive: bool) -> list[Member]:
    _, members = read_table(data)
    found = []
    for member in members:
        found.append(member)
        if recursive and member.name.lower().endswith(".cdf") and member.size >= RECORD.size:
            try:
                _, inner = read_table(data, member.offset, member.path + "/")
            except CdfError:
                continue
            found.extend(inner)
    return found


def cmd_ls(args: argparse.Namespace) -> int:
    with open(args.archive, "rb") as handle:
        data = handle.read()
    name, _ = read_table(data)
    members = walk(data, args.recursive)
    lines = ["path\toffset\tbytes\tsha256"]
    for member in members:
        digest = hashlib.sha256(data[member.offset:member.offset + member.size]).hexdigest() if args.hash else ""
        lines.append(f"{member.path}\t{member.offset:#x}\t{member.size}\t{digest}")
    if args.tsv:
        with open(args.tsv, "w", encoding="utf-8", newline="\n") as out:
            out.write("\n".join(lines) + "\n")
        print(f"{name}: {len(members)} members written to {args.tsv}")
    else:
        print("\n".join(lines))
    return 0


def cmd_extract(args: argparse.Namespace) -> int:
    with open(args.archive, "rb") as handle:
        data = handle.read()
    members = walk(data, True)
    wanted = {n.lower() for n in args.names}
    chosen = [m for m in members if not wanted or m.name.lower() in wanted or m.path.lower() in wanted]
    missing = wanted - {m.name.lower() for m in chosen} - {m.path.lower() for m in chosen}
    if missing:
        print(f"not in the archive: {', '.join(sorted(missing))}", file=sys.stderr)
        return 1
    paths = {m.path for m in chosen}
    written: dict[str, int] = {}
    for member in chosen:
        if any(other.startswith(member.path + "/") for other in paths):
            continue  # its members are being written into a directory of the same name
        path = member.path
        written[path.lower()] = written.get(path.lower(), 0) + 1
        if written[path.lower()] > 1:  # some archives list a name twice
            stem, dot, ext = path.rpartition(".")
            path = f"{stem}~{written[path.lower()]}{dot}{ext}" if dot else f"{path}~{written[path.lower()]}"
        target = os.path.join(args.out, *path.split("/"))
        os.makedirs(os.path.dirname(target), exist_ok=True)
        with open(target, "wb" if args.overwrite else "xb") as handle:
            handle.write(data[member.offset:member.offset + member.size])
        print(f"{path}  {member.size} bytes")
    return 0


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    sub = parser.add_subparsers(dest="command", required=True)
    p = sub.add_parser("ls", help="list members")
    p.add_argument("archive")
    p.add_argument("--recursive", action="store_true", help="also list members of nested .cdf archives")
    p.add_argument("--hash", action="store_true", help="SHA-256 of each member")
    p.add_argument("--tsv", help="write the list to this file")
    p.set_defaults(func=cmd_ls)
    p = sub.add_parser("extract", help="copy members out (nested archives included)")
    p.add_argument("archive")
    p.add_argument("out", help="a fresh directory outside any Git checkout")
    p.add_argument("names", nargs="*", help="member names or paths; all members if omitted")
    p.add_argument("--overwrite", action="store_true")
    p.set_defaults(func=cmd_extract)
    args = parser.parse_args(argv)
    try:
        return args.func(args)
    except (CdfError, OSError) as error:
        print(f"error: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())

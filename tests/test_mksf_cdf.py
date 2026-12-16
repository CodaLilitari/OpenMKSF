"""Tests for tools/mksf_cdf.py on a synthetic archive built here (no game data)."""
from __future__ import annotations

import io
import os
import struct
import sys
import tempfile
import unittest
from contextlib import redirect_stdout

sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "tools"))
import mksf_cdf  # noqa: E402


def archive(name: bytes, members: list[tuple[bytes, bytes]]) -> bytes:
    """An archive in the SF.CDF layout: table of 20-byte records, members on 2,048-byte boundaries."""
    table_size = 20 * (len(members) + 1)
    offset = (table_size + 2047) // 2048 * 2048
    records = []
    body = bytearray()
    for member_name, data in members:
        records.append((member_name, offset + len(body), len(data)))
        body += data
        body += b"\x00" * (-len(body) % 2048)
    total = offset + len(body)
    out = bytearray(struct.pack("<12sII", name, len(members), total))   # the count leaves out record 0
    for member_name, member_offset, size in records:
        out += struct.pack("<12sII", member_name, member_offset, size)
    out += b"\x00" * (offset - len(out))
    return bytes(out + body)


class CdfTest(unittest.TestCase):
    def setUp(self) -> None:
        inner = archive(b"inner.cdf", [(b"room.map", b"\x01\x02\x03")])
        self.data = archive(b"sf.cdf", [(b"a.ovr", b"\x08\x00\xe0\x03"), (b"inner.cdf", inner),
                                        (b"level10b.ovr", b"x" * 5)])  # a name that fills all 12 bytes

    def test_table(self) -> None:
        name, members = mksf_cdf.read_table(self.data)
        self.assertEqual(name, "sf.cdf")
        self.assertEqual([m.name for m in members], ["a.ovr", "inner.cdf", "level10b.ovr"])
        self.assertEqual(members[0].offset % 2048, 0)
        self.assertEqual(members[2].size, 5)

    def test_nested(self) -> None:
        members = mksf_cdf.walk(self.data, recursive=True)
        nested = [m for m in members if m.path == "inner.cdf/room.map"]
        self.assertEqual(len(nested), 1)
        self.assertEqual(self.data[nested[0].offset:nested[0].offset + 3], b"\x01\x02\x03")

    def test_last_member(self) -> None:
        # The count is the number of members: reading it as including record 0 lost the last one.
        name, members = mksf_cdf.read_table(archive(b"one.cdf", [(b"only.rgb", b"\x00\x80" * 4)]))
        self.assertEqual([m.name for m in members], ["only.rgb"])

    def test_rejects_bad_header(self) -> None:
        with self.assertRaises(mksf_cdf.CdfError):
            mksf_cdf.read_table(struct.pack("<12sII", b"x", 0, 20))
        with self.assertRaises(mksf_cdf.CdfError):   # one member needs two records
            mksf_cdf.read_table(struct.pack("<12sII", b"x", 1, 20) + bytes(20))

    def test_extract(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            path = os.path.join(tmp, "SF.CDF")
            with open(path, "wb") as handle:
                handle.write(self.data)
            out = os.path.join(tmp, "out")
            with redirect_stdout(io.StringIO()):
                self.assertEqual(mksf_cdf.main(["extract", path, out, "room.map"]), 0)
            with open(os.path.join(out, "inner.cdf", "room.map"), "rb") as handle:
                self.assertEqual(handle.read(), b"\x01\x02\x03")
            everything = os.path.join(tmp, "all")
            with redirect_stdout(io.StringIO()):
                self.assertEqual(mksf_cdf.main(["extract", path, everything]), 0)
            self.assertTrue(os.path.isdir(os.path.join(everything, "inner.cdf")))
            self.assertEqual(os.path.getsize(os.path.join(everything, "level10b.ovr")), 5)


if __name__ == "__main__":
    unittest.main()

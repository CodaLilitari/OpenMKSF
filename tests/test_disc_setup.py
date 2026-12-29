"""Disc-free first-run tests. Every image and output is synthetic and temporary."""
import hashlib
from pathlib import Path
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
TOOLKIT = next(p / "psyq-recomp" for p in (ROOT, ROOT.parent) if (p / "psyq-recomp/tools/psxdisc.py").is_file())
sys.path[:0] = [str(ROOT / "launcher"), str(TOOLKIT / "tools")]
from disc_setup import OtherEdition, extract_boot, resolve_disc  # noqa: E402


def synthetic_disc(name, payload):
    """A minimal Mode 2 image with one file in the root directory."""
    def record(filename, lba, length, flags):
        data = bytearray(33 + len(filename))
        data[0] = len(data)
        data[2:6] = lba.to_bytes(4, "little")
        data[10:14] = length.to_bytes(4, "little")
        data[25] = flags
        data[32] = len(filename)
        data[33:] = filename
        return data

    def sector(data):
        header = b"\0" + b"\xff" * 10 + bytes(4) + b"\x02" + bytes(8)
        return (header + data).ljust(2352, b"\0")

    descriptor = bytearray(2048)
    descriptor[:7] = b"\x01CD001\x01"
    descriptor[156:190] = record(b"\0", 17, 2048, 2)
    directory = record(name.encode("ascii") + b";1", 18, len(payload), 0)
    return bytes(16 * 2352) + sector(descriptor) + sector(directory) + sector(payload)


class DiscSetup(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.folder = Path(temp.name).resolve()
        self.image = self.folder / "My disc.BIN"
        self.sheet = self.folder / "different title.cue"
        self.payload = b"Synthetic program"
        self.raw = synthetic_disc("SAMPLE.EXE", self.payload)
        self.image.write_bytes(self.raw)
        self.manifest = {
            "image": {"bytes": len(self.raw), "sha256": hashlib.sha256(self.raw).hexdigest()},
            "boot": {"path": "/SAMPLE.EXE", "bytes": len(self.payload),
                     "sha256": hashlib.sha256(self.payload).hexdigest()},
        }

    def cue(self, name, encoding="utf-8", extra=""):
        self.sheet.write_text(f'FILE "{name}" BINARY\n TRACK 01 MODE2/2352\n INDEX 01 00:00:00\n{extra}',
                              encoding=encoding)

    def test_bin_and_cue_are_read_only(self):
        self.cue(self.image.name)
        before = self.sheet.read_bytes()
        for path in (self.image, self.sheet):
            self.assertEqual(resolve_disc(path, self.manifest), self.image)
        self.assertEqual(self.sheet.read_bytes(), before)
        self.assertEqual(self.image.read_bytes(), self.raw)

    def test_a_cue_may_spell_the_name_in_another_case(self):
        self.cue("MY DISC.bin")
        self.assertTrue(resolve_disc(self.sheet, self.manifest).samefile(self.image))

    def test_an_image_of_the_other_edition_is_recognised(self):
        other = {"target": "p1999", "image": {"bytes": 5}}
        self.assertEqual(resolve_disc(self.image, self.manifest, other), self.image)
        self.image.write_bytes(b"other")
        with self.assertRaisesRegex(OtherEdition, "May 11, 1999 prototype"):
            resolve_disc(self.image, self.manifest, other)

    def test_relative_paths_and_cue_encodings(self):
        subdir = self.folder / "Images"
        subdir.mkdir()
        image = self.image.rename(subdir / "Édition démo.bin")
        for encoding in ("utf-8-sig", "cp1252"):
            with self.subTest(encoding=encoding):
                self.cue("Images\\" + image.name, encoding=encoding)
                self.assertEqual(resolve_disc(self.sheet, self.manifest), image)

    def test_missing_wrong_type_and_wrong_edition(self):
        for path in (self.folder, self.folder / "missing.bin", self.image.rename(self.folder / "raw.iso")):
            with self.assertRaises(ValueError):
                resolve_disc(path, self.manifest)
        self.image.write_bytes(b"short")
        with self.assertRaisesRegex(ValueError, "US retail"):
            resolve_disc(self.image, self.manifest)
        self.manifest["target"] = "p1999"
        self.image.write_bytes(self.raw[:-1] + b"!")
        with self.assertRaisesRegex(ValueError, "checksum mismatch.*prototype"):
            resolve_disc(self.image, self.manifest)

    def test_rejects_unsafe_missing_or_ambiguous_cue(self):
        for name in ("../outside.bin", r"C:\other.bin", r"\\server\track.bin", "missing.bin", "raw.iso"):
            with self.subTest(name=name), self.assertRaises(ValueError):
                self.cue(name)
                resolve_disc(self.sheet, self.manifest)
        self.cue(self.image.name, extra="TRACK 02 AUDIO\n")
        with self.assertRaises(ValueError):
            resolve_disc(self.sheet, self.manifest)
        self.sheet.write_text("FILE track.bin BINARY\nTRACK 01 MODE2/2352\nINDEX 01 00:02:00\n")
        with self.assertRaisesRegex(ValueError, "single-track"):
            resolve_disc(self.sheet, self.manifest)

    def test_exact_boot_only(self):
        destination = self.folder / "work" / "extracted"
        output = extract_boot(self.image, self.manifest, destination, TOOLKIT)
        self.assertEqual(output, destination / "SAMPLE.EXE")
        self.assertEqual(list(destination.iterdir()), [output])
        self.assertEqual(output.read_bytes(), self.payload)
        self.assertEqual(self.image.read_bytes(), self.raw)

    def test_invalid_boot_never_replaces_previous_file(self):
        destination = self.folder / "existing"
        destination.mkdir()
        output = destination / "SAMPLE.EXE"
        output.write_bytes(b"previous")
        for field, value in (("sha256", "0" * 64), ("path", "/ABSENT.EXE"), ("bytes", 100)):
            manifest = {"boot": {**self.manifest["boot"], field: value}}
            with self.subTest(field=field), self.assertRaises(ValueError):
                extract_boot(self.image, manifest, destination, TOOLKIT)
            self.assertEqual(output.read_bytes(), b"previous")


if __name__ == "__main__":
    unittest.main()

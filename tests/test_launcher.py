"""Installation lifecycle checks using a tiny substitute for the local compilation."""
import hashlib
import json
from pathlib import Path
import sys
import tempfile
import unittest
from unittest import mock

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "launcher"))
import setup_game as setup  # noqa: E402


class Launcher(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.home = Path(temp.name)
        self.game = self.home / "game"
        self.source = self.home / "user.bin"
        self.source.write_bytes(b"sample")
        self.save = self.home / "save.mcd"
        self.save.write_bytes(b"existing save")
        self.manifest = {"image": {"bytes": 6, "sha256": hashlib.sha256(b"sample").hexdigest()},
                         "boot": {"path": "/SLUS_008.24", "sha256": hashlib.sha256(b"boot").hexdigest()}}
        for key, value in (("compile_game", self.compile), ("extract_boot", self.extract),
                           ("say", lambda value: None), ("check_player", lambda *_: None)):
            replacement = mock.patch.object(setup, key, value)
            replacement.start()
            self.addCleanup(replacement.stop)
        disk = mock.patch.object(setup.shutil, "disk_usage", return_value=mock.Mock(free=2**30))
        disk.start()
        self.addCleanup(disk.stop)

    def extract(self, image, manifest, directory, kit):
        self.assertEqual(image.read_bytes(), b"sample")
        boot = directory / "SLUS_008.24"
        boot.write_bytes(b"boot")
        return boot

    def compile(self, image, boot, work, edition):
        (work / "play.exe").write_bytes(b"player")
        (work / "SDL3.dll").write_bytes(b"library")

    def install(self, version="one"):
        setup.install(self.source, self.home, "us", self.manifest, version)

    def test_cache_requires_all_files_and_current_build(self):
        self.install()
        self.assertTrue(setup.cached(self.game, self.manifest, "one"))
        self.assertFalse(setup.cached(self.game, self.manifest, "two"))
        for name in ("disc.bin", "SLUS_008.24", "play.exe", "SDL3.dll", "installed.json"):
            with self.subTest(name=name):
                path = self.game / name
                original = path.read_bytes()
                path.write_bytes(b"x" * len(original))
                self.assertFalse(setup.cached(self.game, self.manifest, "one"))
                path.write_bytes(original)

    def test_failed_reinstall_preserves_game_and_card(self):
        self.install()
        for step in ("compile_game", "check_player"):
            with mock.patch.object(setup, step, side_effect=RuntimeError("failed")):
                with self.assertRaises(RuntimeError):
                    self.install("two")
            self.assertTrue(setup.cached(self.game, self.manifest, "one"))
            self.assertEqual(self.save.read_bytes(), b"existing save")
            self.assertEqual(self.source.read_bytes(), b"sample")
            self.assertFalse(list(self.home.glob("setup-*")))

    def test_rebuild_from_private_disc_preserves_other_files(self):
        self.install()
        (self.game / "notes.txt").write_text("mine")
        setup.install(self.game / "disc.bin", self.home, "us", self.manifest, "two")
        self.assertTrue(setup.cached(self.game, self.manifest, "two"))
        self.assertEqual((self.home / "previous/notes.txt").read_text(), "mine")
        self.assertEqual(self.save.read_bytes(), b"existing save")

    def test_bad_copy_rejected_before_translation(self):
        self.source.write_bytes(b"other!")
        with mock.patch.object(setup, "compile_game") as compile_game:
            with self.assertRaises(ValueError):
                self.install()
            compile_game.assert_not_called()
        self.assertFalse(self.game.exists())

    def test_player_uses_correct_stack_and_disc_for_both_editions(self):
        for tag, filename in (("us", "SLUS_008.24"), ("p1999", "PSX.EXE")):
            manifest = json.loads((ROOT / f"data/disc-{tag}.json").read_bytes())
            cmd = setup.player_command(self.game, manifest)
            self.assertEqual(cmd[1:6], [filename, "--disc", "disc.bin", "--stack", "0x801fff00"])


if __name__ == "__main__":
    unittest.main()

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

    def test_a_level_goes_to_the_player_and_only_a_known_one(self):
        app, local = self.home / "app", self.home / "local"
        game = local / "OpenMKSF" / "us" / "game"
        for folder in (app / "data", game):
            folder.mkdir(parents=True)
        manifest = json.loads((ROOT / "data/disc-us.json").read_bytes())
        for name, text in (("edition.txt", "us\n"), ("build.txt", "one\n"), ("levels.txt", "sewer-2\tSewer 2\noutworld\tOutworld\n"),
                           ("data/disc-us.json", json.dumps(manifest))):
            (app / name).write_text(text, encoding="utf-8")
        (game / "disc.bin").touch()
        ran = []
        with (mock.patch.object(setup, "APP", app), mock.patch.object(setup, "cached", return_value=True),
              mock.patch.dict(setup.os.environ, LOCALAPPDATA=str(local)),
              mock.patch.object(setup, "play", side_effect=lambda cmd, folder: ran.append(cmd))):
            for words, extra in (([], []), (["--level", "sewer-2"], ["--option", "level=sewer-2"]), (["--level", "sewer-2", "--setup-only"], None)):
                with self.subTest(words=words), mock.patch.object(sys, "argv", ["setup_game.py", *words]):
                    ran.clear()
                    self.assertEqual(setup.main(), 0)
                    self.assertEqual([cmd[cmd.index("--mouse") + 1:] for cmd in ran], [] if extra is None else [extra])
            with mock.patch.object(sys, "argv", ["setup_game.py", "--level", "attic"]):
                with self.assertRaisesRegex(ValueError, "Choose from sewer-2, outworld"):
                    setup.main()
        for edition, count in (("us", 18), ("p1999", 15)):                      # a checkout, without levels.txt
            self.assertEqual(len(setup.levels(edition)), count)

    def test_the_log_says_why_a_player_stopped(self):
        said = "import sys; print('[game] block should be dirty'); print('../save.mcd: too short', file=sys.stderr); sys.exit(%d)"
        for code in (0, 5, 70):
            with self.subTest(code=code), mock.patch.object(setup, "say") as say:
                command = [sys.executable, "-c", said % code]
                if code == 70:
                    with self.assertRaisesRegex(RuntimeError, "exit 70. ../save.mcd: too short"):
                        setup.play(command, self.home)
                else:
                    setup.play(command, self.home)
                say.assert_called_once_with("../save.mcd: too short")

    def test_player_uses_correct_stack_and_disc_for_both_editions(self):
        for tag, filename in (("us", "SLUS_008.24"), ("p1999", "PSX.EXE")):
            manifest = json.loads((ROOT / f"data/disc-{tag}.json").read_bytes())
            cmd = setup.player_command(self.game, manifest)
            self.assertEqual(cmd[1:6], [filename, "--disc", "disc.bin", "--stack", "0x801fff00"])


if __name__ == "__main__":
    unittest.main()

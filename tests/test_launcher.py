"""The launcher's settings and levels, and the life of an installation with a tiny substitute for the player."""
import hashlib
import json
import os
from pathlib import Path
import re
import sys
import tempfile
import unittest
from unittest import mock

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "launcher"))
import setup_game as setup  # noqa: E402

LAUNCHER = (ROOT / "launcher/launcher.c").read_text(encoding="utf-8")


def rows(name):
    return [line.split("\t") for line in (ROOT / "launcher" / name).read_text(encoding="utf-8").splitlines()
            if not line.startswith("#")]


class Tables(unittest.TestCase):
    def test_the_settings_fit_the_launcher_and_the_player_knows_their_options(self):
        known = set(re.findall(r'argv\[i\], "(--[a-z0-9-]+)"', (setup.KIT / "runtime/play.c").read_text(encoding="utf-8")))
        sizes = {name: int(size) for name, size in re.findall(r"(\w+)\[(\d+)\]", LAUNCHER[LAUNCHER.index("typedef struct choice"):
                                                                                       LAUNCHER.index("static setting settings")])}
        heads = [row for row in rows("settings.tsv") if row[0]]
        self.assertTrue(all(len(row) == (6 if row[0] else 4) for row in rows("settings.tsv")))
        self.assertLessEqual(len(heads), int(re.search(r"settings\[(\d+)\]", LAUNCHER)[1]))
        for row in heads:
            for text, field in zip(row, ("name", "title", "page", "who", "needs", "help")):
                self.assertLess(len(text.encode()), sizes[field], text)
        table = setup.settings()
        self.assertEqual(len(table), len(heads))
        for name, (editions, needs, values, usual) in table.items():
            with self.subTest(name):
                self.assertIn(editions, ("*", *setup.EDITIONS))
                self.assertIn(usual, values)
                self.assertTrue(2 <= len(values) <= sizes["choices"])
                self.assertTrue(all(len(value) < sizes["value"] and " " not in value for value in values))
                if needs:
                    self.assertIn(needs[1], table[needs[0]][2])
                for options in values.values():
                    self.assertFalse([word for word in options if word.startswith("--") and word not in known])

    def test_what_is_chosen_reaches_the_player(self):
        usual = setup.player_options("us", "")
        self.assertEqual(usual, ["--renderer", "auto", "--res-scale", "4", "--true-color", "--kb-layout", "wasd", "--mouse", "--mouse-sens", "1"])
        self.assertEqual(setup.player_options("us", "edition us\nresolution\nresolution 5\nshape 4:3\nattic yes\n"), usual)
        chosen = "renderer cpu\nresolution 8\nshape 16:9\nkeyboard arrows\nspeed fast\ninvert yes\nbodies stay\nblood stay\nwindow full\n"
        self.assertEqual(setup.player_options("us", chosen), ["--renderer", "cpu", "--fullscreen", "--kb-layout", "classic",
                                                              "--option", "bodies=stay", "--option", "blood=stay"])
        self.assertNotIn("--option", setup.player_options("p1999", chosen))

    def test_the_levels_are_those_of_the_recorded_runs(self):
        wanted = []
        for edition in setup.EDITIONS:
            cases = json.loads((ROOT / "data" / f"levels-{edition}.json").read_text(encoding="utf-8"))["cases"]
            wanted += [[edition, case["options"]["level"], case["title"]] for case in cases if "options" in case]
        self.assertEqual(rows("levels.tsv"), wanted)
        self.assertLessEqual(len(wanted), int(re.search(r"title\[40\]; int who; \} levels\[(\d+)\]", LAUNCHER)[1]))
        self.assertEqual(setup.levels("p1999")["techno-club"], "Hong Kong Techno Club")

    def test_the_launcher_and_the_setup_mean_the_same(self):
        codes = {name: int(value) for name, value in re.findall(r"\b([A-Z_]+) = (\d+)", LAUNCHER)}
        self.assertEqual((codes["NEEDS_DISC"], codes["OTHER_EDITION"]), (setup.NEEDS_DISC, setup.OTHER_EDITION))
        self.assertEqual(re.findall(r'\{"(us|p1999)", "', LAUNCHER), list(setup.EDITIONS))
        self.assertIn(f'#define GAME_NAME "{setup.PROJECT}"', LAUNCHER)
        self.assertRegex((ROOT / "launcher/release.txt").read_text(encoding="ascii"), r"\Av\d+\.\d+\.\d+\n\Z")


class Players(unittest.TestCase):
    """Where the player of each edition comes from: the finished one in the package, or the compiler"""

    def test_only_the_prototype_is_compiled(self):
        self.assertEqual({*setup.TARGETS, *setup.FINISHED}, set(setup.EDITIONS.values()))
        with tempfile.TemporaryDirectory() as temp:
            app, work = Path(temp) / "app", Path(temp) / "work"
            (app / "engine").mkdir(parents=True)
            work.mkdir()
            finished = app / "engine" / setup.psxhost.program("slus_00824")
            finished.write_bytes(b"the retail game")
            finished.chmod(0o755)
            (app / "engine" / setup.psxhost.SDL).write_bytes(b"library")
            with mock.patch.object(setup, "APP", app), mock.patch.object(setup, "compile_game") as compile_game:
                setup.make_player(work / "disc.bin", work / "SLUS_008.24", work, "us")
                compile_game.assert_not_called()
                self.assertEqual((work / setup.player()).read_bytes(), b"the retail game")
                self.assertTrue(os.access(work / setup.player(), os.X_OK))
                self.assertEqual((work / setup.psxhost.SDL).read_bytes(), b"library")
                setup.make_player(work / "disc.bin", work / "PSX.EXE", work, "p1999")
                compile_game.assert_called_once_with(work / "disc.bin", work / "PSX.EXE", work, "p1999")


class Installation(unittest.TestCase):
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
        self.files = ("disc.bin", "SLUS_008.24", setup.player(), setup.psxhost.SDL, "installed.json")
        for key, value in (("make_player", self.make), ("extract_boot", self.extract),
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

    def make(self, image, boot, work, edition):
        (work / setup.player()).write_bytes(b"player")
        (work / setup.psxhost.SDL).write_bytes(b"library")

    def install(self, version="one"):
        setup.install(self.source, self.home, "us", self.manifest, version)

    def test_cache_requires_all_files_and_current_build(self):
        self.install()
        self.assertTrue(setup.cached(self.game, self.manifest, "one"))
        self.assertFalse(setup.cached(self.game, self.manifest, "two"))
        self.assertEqual({path.name for path in self.game.iterdir()}, set(self.files))
        for name in self.files:
            with self.subTest(name=name):
                path = self.game / name
                original = path.read_bytes()
                path.write_bytes(b"x" * len(original))
                self.assertFalse(setup.cached(self.game, self.manifest, "one"))
                path.write_bytes(original)

    def test_failed_reinstall_preserves_game_and_card(self):
        self.install()
        for step in ("make_player", "check_player"):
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

    def test_bad_copy_rejected_before_anything_is_made(self):
        self.source.write_bytes(b"other!")
        with mock.patch.object(setup, "make_player") as make_player:
            with self.assertRaises(ValueError):
                self.install()
            make_player.assert_not_called()
        self.assertFalse(self.game.exists())

    def test_the_command_line(self):
        """A session's level, the settings and a folder of textures go to the player. What cannot be played says why."""
        app, local = self.home / "app", self.home / "local"
        game = local / "OpenMKSF" / "us" / "game"
        for folder in (app / "data", game):
            folder.mkdir(parents=True)
        for name in ("settings.tsv", "levels.tsv"):
            (app / name).write_bytes((ROOT / "launcher" / name).read_bytes())
        for edition in setup.EDITIONS:
            (app / f"data/disc-{edition}.json").write_bytes((ROOT / f"data/disc-{edition}.json").read_bytes())
        (app / "version.txt").write_text("one\n", encoding="ascii")
        (game / "disc.bin").touch()
        ran = []
        usual = setup.player_options("us", "")
        level = ["--option", "level=sewer-2"]
        with (mock.patch.object(setup, "APP", app), mock.patch.object(setup, "cached", return_value=True),
              mock.patch.dict(os.environ, LOCALAPPDATA=str(local), XDG_DATA_HOME=str(local)),
              mock.patch.object(setup, "play", side_effect=lambda cmd, folder: ran.append(cmd))):
            def run(*words):
                ran.clear()
                with mock.patch.object(sys, "argv", ["setup_game.py", *words]):
                    return setup.main(), [cmd[cmd.index("OpenMKSF") + 1:] for cmd in ran]
            self.assertEqual(run(), (0, [usual]))
            self.assertEqual(run("--level", "sewer-2"), (0, [usual + level]))
            self.assertEqual(run("--level", "sewer-2", "--setup-only"), (0, []))
            self.assertEqual(run("--edition", "p1999"), (setup.NEEDS_DISC, []))
            (local / "OpenMKSF/settings.txt").write_text("edition us\nblood stay\n", encoding="utf-8")
            (local / "OpenMKSF/us/textures").mkdir()
            self.assertEqual(run("--level", "sewer-2"),
                             (0, [usual + ["--option", "blood=stay", "--texture-pack", "../textures"] + level]))
            with self.assertRaisesRegex(ValueError, "Choose from warehouse, warehouse-boss, sewers"):
                run("--level", "techno-club")
            prototype = self.home / "prototype.bin"
            with prototype.open("wb") as image:
                image.truncate(setup.disc_of("p1999")["image"]["bytes"])
            with self.assertRaisesRegex(setup.OtherEdition, "May 11, 1999 prototype"):
                run("--disc", str(prototype))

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
        for edition, filename in (("us", "SLUS_008.24"), ("p1999", "PSX.EXE")):
            cmd = setup.player_command(self.game, json.loads((ROOT / f"data/disc-{edition}.json").read_bytes()))
            self.assertEqual(cmd[1:6], [filename, "--disc", "disc.bin", "--stack", "0x801fff00"])


if __name__ == "__main__":
    unittest.main()

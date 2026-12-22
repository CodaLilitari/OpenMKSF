"""tools/find_way.py on a made-up game: one room, a wall, and somebody to fight."""
import contextlib
import copy
import io
import struct
import sys
import unittest
from pathlib import Path
from unittest import mock

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import find_way  # noqa: E402

ME, FOE = 0x8013E60C, 0x801428F4


class Room:
    """What find_way.py uses of an Agent. The player walks 12 units a frame and cannot pass the wall at x = 600,
    which is open where z > 400. The foe stands still, hits back every 60 frames, and loses 400 to each Triangle
    from close by. While the player blocks, nothing hurts him."""

    def __init__(self, foe=(1000.0, 0.0), foe_health=1600):
        self.now = {"frame": 1, "x": 0.0, "z": 0.0, "health": 5000, "experience": 0, "foe": foe_health, "checkpoint": -1}
        self.at, self.kept = foe, {}

    @property
    def frame(self):
        return self.now["frame"]

    def step(self, frames, *buttons):
        now = self.now
        close = now["foe"] > 0 and abs(now["x"] - self.at[0]) + abs(now["z"] - self.at[1]) < 170
        for _ in range(frames):
            now["frame"] += 1
            x = now["x"] + 12 * (("up" in buttons) - ("down" in buttons))
            if (now["x"] < 600) == (x < 600) or now["z"] > 400:
                now["x"] = x
            now["z"] += 12 * (("left" in buttons) - ("right" in buttons))
            if close and now["frame"] % 60 == 0 and "r1" not in buttons:
                now["health"] -= 50
        if close and "triangle" in buttons:
            now["foe"] -= 400
            now["experience"] += 93 if now["foe"] <= 0 else 0

    def snap(self, name):
        self.kept[name] = copy.deepcopy(self.now)

    def load(self, name):
        self.now = copy.deepcopy(self.kept[name])

    def peek(self, address, count=1):
        return [0xFFFF0000 if self.now["checkpoint"] < 0 else 0]

    def ram(self):
        ram = bytearray(0x200000)

        def put(address, layout, *values):
            struct.pack_into(layout, ram, address & 0x1FFFFF, *values)

        put(find_way.PLAYER, "<I", ME)
        put(find_way.EXPERIENCE, "<I", self.now["experience"])
        for n, (who, x, z, health) in enumerate(((ME, self.now["x"], self.now["z"], self.now["health"]),
                                                 (FOE, *self.at, self.now["foe"]))):
            thing = 0x80190000 + 0x100 * n
            put(who + find_way.OBJECT, "<I", thing)
            put(thing + find_way.OWNER, "<I", who)
            put(who + find_way.PLACE, "<3i", int(x * 4096), 256 * 4096, int(z * 4096))
            put(who + find_way.HEALTH, "<h", health)
        return bytes(ram)


class FindWay(unittest.TestCase):
    def setUp(self):
        nearby = mock.patch.object(find_way, "CHARACTERS", range(0x8013E000, 0x80143000, 4))     # a smaller search
        nearby.start()
        self.addCleanup(nearby.stop)

    def player(self, **room):
        player = find_way.Player(Room(**room))
        quiet = contextlib.redirect_stdout(io.StringIO())
        quiet.__enter__()
        self.addCleanup(quiet.__exit__, None, None, None)
        return player

    def test_sees_who_is_near_and_alive(self):
        player = self.player()
        view = player.look()
        self.assertEqual((view.x, view.z, view.health, view.experience), (0, 0, 5000, 0))
        self.assertEqual(view.foes, {FOE: (1000, 1000, 0, 1600)})
        self.assertEqual(self.player(foe=(1600.0, 0.0)).look().foes, {})        # too far to matter
        self.assertEqual(self.player(foe_health=0).look().foes, {})

    def test_walks_around_a_wall(self):
        player = self.player(foe_health=0)
        player.do("go", "900", "0")
        now = player.look()
        self.assertLessEqual(max(abs(now.x - 900), abs(now.z)), 45)
        room = self.player(foe_health=0)
        room.game.step = lambda frames, *buttons, step=room.game.step: step(frames, *(b for b in buttons if b != "left"))
        with self.assertRaisesRegex(find_way.Lost, "no way from"):               # the opening is out of reach
            room.do("go", "900", "0")

    def test_fights_whoever_is_in_the_way(self):
        player = self.player(foe=(500.0, 0.0))
        player.do("go", "560", "0")
        now = player.look()
        self.assertEqual((now.experience, now.foes), (93, {}))
        self.assertGreater(now.health, 4700)

    def test_stays_until_there_is_enough_experience(self):
        player = self.player(foe=(300.0, 0.0))
        player.do("beat", "93")
        frame = player.game.frame
        player.do("beat", "93")                                                  # already there
        self.assertEqual(player.game.frame, frame)
        with self.assertRaisesRegex(find_way.Lost, "nobody left to fight, with 93 experience instead of 186"):
            player.do("beat", "186")

    def test_a_defeat_is_not_a_way(self):
        player = self.player(foe=(100.0, 0.0), foe_health=30000)
        player.game.now["health"] = 100
        with self.assertRaisesRegex(find_way.Lost, "every attack ends in defeat"):
            player.do("beat", "93")

    def test_the_other_things_a_file_can_say(self):
        player = self.player(foe_health=0)
        player.do("wait", "40")
        player.do("hold", "up+left", "10")
        player.do("open", "60")
        self.assertEqual((player.game.frame, player.look().x, player.look().z), (114, 120, 120))
        with self.assertRaisesRegex(find_way.Lost, "no checkpoint"):
            player.do("checkpoint")
        player.game.now["checkpoint"] = 2
        player.do("checkpoint")
        with self.assertRaises(SystemExit):
            player.do("fly", "1")

    def test_every_way_has_its_script(self):
        ways = sorted((ROOT / "runs").glob("*.way"))
        self.assertTrue(ways)
        for path in ways:
            steps = find_way.read(path)
            self.assertLessEqual({step[0] for step in steps}, {"wait", "hold", "go", "beat", "open", "checkpoint"}, path.name)
            script = path.with_suffix(".txt").read_text(encoding="utf-8").splitlines()
            self.assertIn(f"# Made by tools/find_way.py from {path.name}.", script[:8])


if __name__ == "__main__":
    unittest.main()

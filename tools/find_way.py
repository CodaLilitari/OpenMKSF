#!/usr/bin/env python3
"""Play a stretch of the retail game by trying things out, and write down the buttons that got through.

    python -B tools/find_way.py runs/warehouse-checkpoint.way --exe ../psx-work/extracted/SLUS_008.24 --disc "../psx-work/Mortal Kombat - Special Forces (USA).bin"

A controller script is timed to the frame, and the game draws its random numbers from that timing. When the
timing changes, a fight goes another way and the rest of the script is lost. A .way file says where to go
instead. This plays it and writes the script next to it, as FILE.txt, for tools/check_runs.py.

One thing a line, and # starts a comment:

    wait FRAME            let go of everything until this frame of the run
    hold BUTTONS FRAMES   as in a controller script
    go X Z                walk there; whoever comes close is fought first
    beat EXPERIENCE       stay and fight until the game counts this much experience
    open FRAMES           press Cross and wait this long for the door
    checkpoint            the game has to have noted a checkpoint by now

It wins a fight by trying: from a snapshot it plays each of a few attacks, reads both sides' health in RAM, goes
on from the one that went best, and starts over. Snapshots need fork, so this runs on Linux and macOS.
"""
import argparse
import json
import math
import struct
import subprocess
import sys
import time
from dataclasses import dataclass
from pathlib import Path

import build_headless

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(build_headless.toolkit() / "tools"))
from psxagent import Agent, AgentError  # noqa: E402

# Where the retail game keeps what the tool looks at.
PLAYER = 0x800B5248             # the player's character
EXPERIENCE = 0x800B543C
CHECKPOINT = 0x801195EA         # a halfword, -1 until the first one
CHARACTERS = range(0x80100000, 0x801B0000, 4)       # they are allocated in here, and have
HEALTH, OBJECT, PLACE = 0x0E, 0x08, 0x38            # health, an object, and x, height and z in 1/4096
OWNER = 0x8C                                        # the object points back at its character

CLOSE, REACH, FAR = 450, 165, 1500                  # who is fought on the way, who can be hit, who matters in a fight
SLACK = 45                                          # near enough to a place
# What to do first, the buttons, and the frames between them. Cross, Cross, Triangle is the first kombo.
ATTACKS = [(first, buttons.split(), gap) for first, buttons, gap in (
    ("close in", "cross cross triangle", 27), ("block", "cross cross triangle", 27), ("wait", "cross cross triangle", 27),
    ("close in", "cross cross triangle", 18), ("close in", "triangle", 37), ("block", "cross cross cross square triangle", 12),
    ("close in", "cross cross cross square triangle", 12), ("", "cross cross triangle", 27), ("block", "triangle", 37))]


class Lost(Exception):
    """The way did not work out."""


@dataclass
class View:
    x: float
    z: float
    health: int
    experience: int
    foes: dict[int, tuple[float, float, float, int]]     # by address: how far, x, z, health

    def nearest(self) -> tuple[float, float, float, int]:
        return min(self.foes.values(), default=(math.inf, 0, 0, 0))


class Player:
    """Jax, seen through RAM and moved through the controller."""

    def __init__(self, game: Agent):
        self.game, self.trying = game, False

    def hold(self, buttons: str, frames: int) -> None:
        if frames > 0:
            self.game.step(frames, *(buttons.split("+") if buttons else ()))

    def look(self) -> View:
        ram = self.game.ram()

        def word(address: int) -> int:
            return struct.unpack_from("<I", ram, address & 0x1FFFFC)[0]

        def place(character: int) -> tuple[float, float, float]:
            x, height, z = struct.unpack_from("<3i", ram, (character + PLACE) & 0x1FFFFC)
            return x / 4096, height / 4096, z / 4096

        def health(character: int) -> int:
            return struct.unpack_from("<h", ram, (character + HEALTH) & 0x1FFFFF)[0]

        me = word(PLAYER)
        x, height, z = place(me)
        foes = {}
        objects = struct.unpack_from(f"<{len(CHARACTERS)}I", ram, CHARACTERS.start & 0x1FFFFC)
        for i, pointer in enumerate(objects):
            character = CHARACTERS.start + 4 * i - OBJECT
            if 0x80010000 <= pointer < 0x801FFF00 and not pointer & 3 and word(pointer + OWNER) == character != me:
                there, left = place(character), health(character)
                far = math.dist((x, z), (there[0], there[2]))
                if left > 0 and far < FAR and abs(there[1] - height) < 300:
                    foes[character] = (far, there[0], there[2], left)
        return View(x, z, health(me), word(EXPERIENCE), foes)

    @staticmethod
    def towards(x: float, z: float, slack: float) -> str:
        """The buttons that move this way. The Warehouse's camera never turns: up is +x and left is +z."""
        return "+".join([name for far, name in ((x, "up"), (-x, "down"), (z, "left"), (-z, "right")) if far > slack])

    def turn(self) -> None:
        now = self.look()
        far, x, z, _ = now.nearest()
        if far < CLOSE:
            self.hold(self.towards(x - now.x, z - now.z, 40), 2)

    def attack(self, first: str, buttons: list[str], gap: int) -> None:
        if first == "close in":
            for _ in range(20):
                now = self.look()
                far, x, z, _ = now.nearest()
                if far < REACH or far == math.inf:
                    break
                self.hold(self.towards(x - now.x, z - now.z, 30), 4 if far < 260 else 8)
            self.turn()
        elif first:
            self.hold("r1" if first == "block" else "", 30)
        for button in buttons:
            self.hold(button, 3)
            self.hold("", gap)
        self.hold("", 12)

    def fight(self) -> View:
        """One exchange: the attack that turns out best from here."""
        before, best = self.look(), None
        self.game.snap("before")
        for attack in ATTACKS:
            self.game.load("before")
            self.attack(*attack)
            after = self.look()
            dealt = sum(foe[3] - after.foes.get(who, (0, 0, 0, 0))[3] for who, foe in before.foes.items())
            taken = before.health - after.health
            worth = dealt - 2 * taken + (300 if after.experience > before.experience else 0) - min(after.nearest()[0], 900) / 10
            if after.health > 0 and (best is None or worth > best[0]):
                best = worth, after
                self.game.snap("best")
                if dealt >= 100 and taken <= 0:
                    break                                   # good enough
        if best is None:
            raise Lost("every attack ends in defeat")
        self.game.load("best")
        return best[1]

    def beat(self, experience: int) -> None:
        waited = 0
        while (now := self.look()).experience < experience:
            if now.nearest()[0] < 900:
                now, waited = self.fight(), 0
                print(f"    frame {self.game.frame}: health {now.health}, against {[foe[3] for foe in now.foes.values()]}", flush=True)
            elif waited < 1800:
                self.hold("", 30)
                waited += 30
            else:
                raise Lost(f"nobody left to fight, with {now.experience} experience instead of {experience}")

    def walk(self, x: float, z: float) -> bool:
        """Straight there, or along what is in the way. False when nothing moves any more, or somebody is close."""
        stuck = 0
        while stuck < 2:
            now = self.look()
            dx, dz = x - now.x, z - now.z
            if abs(dx) <= SLACK and abs(dz) <= SLACK:
                return True
            if now.nearest()[0] < CLOSE and not self.trying:
                return False
            stuck += 1
            for buttons in dict.fromkeys((self.towards(dx, dz, SLACK), self.towards(dx, 0, SLACK), self.towards(0, dz, SLACK))):
                self.hold(buttons, 8 if buttons else 0)
                then = self.look()
                if math.dist((then.x, then.z), (now.x, now.z)) >= 10:
                    stuck = 0
                    break
        return False

    def go(self, x: float, z: float) -> None:
        while not self.walk(x, z):
            now = self.look()
            if now.nearest()[0] < CLOSE:
                self.beat(now.experience + 1)
                continue
            # Something is in the way: try a few steps aside, and take the ones that end nearest.
            best = math.dist((now.x, now.z), (x, z)) - 20, "", 0
            self.game.snap("aside")
            self.trying = True
            for buttons in ("up", "down", "left", "right"):
                for frames in (25, 50, 90):
                    self.hold(buttons, frames)
                    self.walk(x, z)
                    then = self.look()
                    best = min(best, (math.dist((then.x, then.z), (x, z)), buttons, frames))
                    self.game.load("aside")
            self.trying = False
            if not best[1]:
                raise Lost(f"no way from ({now.x:.0f}, {now.z:.0f}) to ({x:.0f}, {z:.0f})")
            self.hold(*best[1:])

    def do(self, verb: str, *words: str) -> None:
        if verb == "wait":
            self.hold("", int(words[0]) - self.game.frame)
        elif verb == "hold":
            self.hold(words[0], int(words[1]))
        elif verb == "go":
            self.go(float(words[0]), float(words[1]))
        elif verb == "beat":
            self.beat(int(words[0]))
        elif verb == "open":
            self.hold("cross", 4)
            self.hold("", int(words[0]))
        elif verb == "checkpoint":
            if self.game.peek(CHECKPOINT & ~3)[0] >> 16 == 0xFFFF:
                raise Lost("no checkpoint")
        else:
            raise SystemExit(f"{verb}: not something a .way file can say")


def read(path: Path) -> list[list[str]]:
    lines = [line.split("#", 1)[0].split() for line in path.read_text(encoding="utf-8").splitlines()]
    return [line for line in lines if line]


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("way", type=Path, help="the .way file")
    parser.add_argument("--exe", required=True, help="SLUS_008.24, extracted from your disc")
    parser.add_argument("--disc", required=True, help="your disc's .bin (raw 2352-byte sectors)")
    parser.add_argument("--late", type=int, default=0, metavar="N", help="start playing N frames later, for other random numbers")
    parser.add_argument("--option", action="append", default=[], metavar="NAME=VALUE", help="an option of the port, such as blood=stay")
    args = parser.parse_args()
    options = dict(option.split("=", 1) for option in args.option)
    steps, script = read(args.way), args.way.with_suffix(".txt")
    begin = max(i for i, step in enumerate(steps) if step[0] == "wait")
    steps[begin] = ["wait", str(int(steps[begin][1]) + args.late)]

    build = subprocess.run([sys.executable, "-B", str(ROOT / "tools" / "build_headless.py"), "--exe", args.exe, "--disc", args.disc])
    if build.returncode != 0:
        return build.returncode
    devices = json.loads((ROOT / "data" / "runs-us.json").read_text(encoding="utf-8"))["disable_devices"]
    started = time.time()
    with Agent(ROOT / "build" / "mksf-headless", args.exe, disc=args.disc, stack=0x801FFF00, disable=devices, options=options) as game:
        player = Player(game)
        for step in steps:
            try:
                player.do(*step)
            except (Lost, AgentError) as problem:
                print(f"{' '.join(step)}: {problem}\nThe game went another way. Try --late 1, 2, 3 ...")
                return 1
            now = player.look()
            print(f"{time.time() - started:5.0f} s  frame {game.frame}: {' '.join(step)} -> ({now.x:.0f}, {now.z:.0f}), "
                  f"health {now.health}, experience {now.experience}", flush=True)
        about = [line for line in args.way.read_text(encoding="utf-8").splitlines() if line.startswith("#")]
        given = "".join(f"--option {option} " for option in args.option)
        about += [f"# Made by tools/find_way.py from {args.way.name}.", f"#   {given}--input runs/{script.name} --frames {game.frame}"]
        script.write_text("\n".join(about) + "\n" + game.script(), encoding="utf-8", newline="\n")
        print(f"wrote {script}. A pinned run of it takes {game.frame} frames (data/levels-us.json).")
    return 0


if __name__ == "__main__":
    sys.exit(main())

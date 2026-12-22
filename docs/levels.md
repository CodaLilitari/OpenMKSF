# Levels

OpenMKSF can start a new game at any level of either edition. This page has the names to use, where each level is on the disc, what state the prototype's unfinished ones are in, and the retail game's hidden button codes. Everything here was read from the discs or tried in the port on 21 and 22 December 2026.

## Start at a level

The [Windows launchers](windows-launcher.md#5-start-at-any-level) have a level list since Preview 3: open **Level select** in the `app` folder, or start the launcher with `--level NAME`. In a source build, add `--option level=NAME` to the [build script](../README.md#or-play-it-in-a-window-retail-or-may-1999-prototype) with `--run`, or to the built player itself:

```sh
python -B tools/build_play.py --exe ../psx-work/extracted/SLUS_008.24 --disc "../psx-work/Mortal Kombat - Special Forces (USA).bin" --sdl ../SDL3 --disable-device sio0,cdrom,gpu,mdec,spu,dma,irq,timers --option level=gateway --run
```

The next new game starts there: choose *start game* on retail's title screen, or an agent in the prototype. A number counts from the top of the table, and a name that does not exist prints the list. The player arrives as at the start of the game, without weapons or experience.

It works by giving the game's own level number another value ([mksf_level.c](../src/mksf_level.c)). In retail the same level starts again after a lost life, and the demo at an idle title keeps its own.

`tools/check_runs.py --set levels` starts every level below, wanders there for a minute of game time and compares the end with a recorded reference. `tools/wander.py` looks for trouble with other random walks. How to get through a level is another matter: so far there is a [way through the first section of the Warehouse](thirteenth-run.md#the-way-out-of-the-warehouse).

## US retail

The table at `0x800ABBB8` gives each level's overlay, and the names are the game's own, from `0x800ABA74`. The order is the order of play.

| `level=` | Name in the game | Overlay | Archive with its objects |
| --- | --- | --- | --- |
| `warehouse` | Warehouse | `level1.ovr` | `test.cdf` |
| `warehouse-boss` | Warehouse boss | `level1b.ovr` | `test.cdf` |
| `sewers` | Sewers | `level2.ovr` | `sewer1.cdf` |
| `sewer-2` | Sewer 2 | `level3.ovr` | `sewer2.cdf` |
| `sewer-3` | Sewer 3 | `level4.ovr` | `sewer3.cdf` |
| `sewer-boss` | Sewer Boss | `level4b.ovr` | `sewerb.cdf` |
| `towers` | Towers | `level11.ovr` | `garage.cdf` |
| `office-1` | Office 1 | `level12.ovr` | `office1.cdf` |
| `office-2` | Office 2 | `level13.ovr` | `office2.cdf` |
| `office-boss` | Office Boss Area | `level13b.ovr` | `officeb.cdf` |
| `sinkiang` | SinKiang | `level8.ovr` | `canyon.cdf` |
| `tunnels` | Tunnels | `level9.ovr` | `tunnels.cdf` |
| `gateway` | Gateway | `level10.ovr` | `gateway.cdf` |
| `gateway-boss` | Gateway Boss | `level10b.ovr` | `gatewayb.cdf` |
| `outworld` | Outworld | `level5.ovr` | `outwrld1.cdf` |
| `outworld-2` | Outworld 2 | `level6.ovr` | `outwrld2.cdf` |
| `outworld-3` | Outworld 3 | `level7.ovr` | `outwrld3.cdf` |
| `outworld-boss` | Outworld Boss | `level7b.ovr` | `outwrldb.cdf` |

![The start of each of the retail game's eighteen levels, with Jax](screenshots/us-levels.jpg)

`sewer-2`, `towers`, `office-1` and `office-2` stopped the port as they loaded until 21 December ([thirteenth run](thirteenth-run.md)).

**Two more names** follow in the game's list and cannot be started:

- **Test Area 000.** Its row in the level table points into `level21.ovr` but names no file. The two files that overlay asks for, `testarea.bsp` and `testarea.txd`, are not on the disc.
- **Fight Arena.** Its row is empty, and so is `level22.ovr`. The archive still holds an arena under other names: `fghtarea.bsp`, `fghtarea.txd`, `fghtarea.TSQ` and `fight.map`.

An unused SELECT LEVEL screen (`0x8005B508`) has an older list of the same twenty (`0x800AAE60`). It calls Towers *Garage* and SinKiang *Canyons*, which is what their files are called.

## May 1999 prototype

A normal game never leaves the Warehouse. The only other way into a level is *restart level* after GAME OVER, which by its code (`0x800132E8`) takes the level that the developers' menu last chose, and nothing opens that menu (`0x80052B6C`). Each level's description (the pointers at `0x8007A944`) has a full title, which no code found so far shows on screen.

| `level=` | Title in the level's data | Files | Triggers |
| --- | --- | --- | --- |
| `warehouse` | Hong Kong Alleyways - Warehouse | `test` | 22, all with an action |
| `sewer` | Smuggler's Island Drainage Sewers | `smugg` | 8, all with an action |
| `resort` | Resort Grounds | `resort` | 2, none has an action |
| `dock` | Smugglers Island Dock | `dockass` | 6, none has an action |
| `cavern` | Smugglers Island Cavern | `cavern` | 13, none has an action |
| `hotel` | Smugglers Island Hotel | `hotel` | 6, none has an action |
| `kashgar` | Kashgar | `kashgar` | 6, none has an action |
| `skiang` | Skiang Bar | `skiang` | none |
| `tunnels` | Kashgar Tunnels | `tunnels` | none |
| `gateway` | Kashgar Skiang Gateway | `gateway` | none |
| `techno-club` | Hong Kong Techno Club | `club` | none |
| `hk-sewers` | Hong Kong Sewers | `hksewer` | none |
| `shokan-sewers` | Shokan Sewers | `sksewer` | none |
| `shokan-garage` | Shokan garage | `garage` | none |
| `kashgar-2` | Smugglers Island Dock | `kashgar` | 6, none has an action |

![The start of each of the prototype's fifteen levels, with Jax](screenshots/p1999-levels.jpg)

All fifteen load and can be walked, with either agent. How finished they are varies, and the triggers show it: the spots in a level that make something happen when the player gets there. Only the Warehouse and the sewers have working ones. In six more they were placed but never connected, so the PlayStation would jump to address 0 at the first one (the call at `0x800231B0`). With `--option level` the port leaves those out. The rest have none. In some levels the player can walk out of the map into darkness. In the dock he can run out of air, and then his health falls below zero and nothing happens.

`kashgar-2` is the town of `kashgar` from another starting point, with a title left over from the dock. It is level 9, and the menu skips it.

**Level 8, Kashgar Temple**, is the one that cannot be started. The menu skips it too. Its geometry is on the disc and complete (`ktemple.bsp`: 2,712 polygons, a single hall), but the textures it asks for, `ktemple.txd`, are not. The disc does have a `TEMPLE.TXD`, in an older format that this build cannot read. It is not the missing file: the geometry uses 20 textures, and no 20 in a row of its 43 have the right sizes. No other texture file on either disc fits. Given another level's textures the temple loads, and the player falls through the dark outside the hall, so it was probably never finished.

By their titles the levels belong to four places: Hong Kong, Smuggler's Island, Kashgar and its surroundings, and a Shokan base. Ed Kirk remembers [seven levels cut to five](prototypes.md#the-may-1999-build-one-engine-two-games).

**What retail kept.** Its archive still has the small `.map` files of `resort`, `smugg`, `hotel`, `cavern`, `dock`, `club`, `hksewer`, `sksewer`, `kashgar` and `skiang`, and two more called `prison` and `tower`. No level uses them, and their geometry and textures are not on that disc.

## Button codes in the retail game

The game compares the last eight presses with three sequences (`0x800143BC`). Two are for *options*, *game settings*:

| Press | What happens |
| --- | --- |
| Left, Right, L1, L2, R1, R2, Square, Circle | Adds a line, *cheats* on or off, to the settings. Saving after the last level unlocks it too: the game says CHEATS MENU ENABLED! |
| Up, Down, Left, Right, R1, R2, R1, R2 | Plays eight movies in a row: the intro, four between levels, the boss room, the ending and the credits |

With the cheats on, pressing Cross four times and then Square four times during play refills Jax's health. All three were tried in the port. What else the cheats do is not known yet.

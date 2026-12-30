# OpenMKSF handoff, December 2026

Andrei started OpenMKSF on 15 December 2026 as a native PC port of *Mortal Kombat: Special Forces* supporting **both the June 2000 US retail release (`--target us`, `SLUS-00824`) and Midway's May 11, 1999 prototype (`--target p1999`, playable Jax & Sonya)**. Read [AGENTS.md](../AGENTS.md) before contributing, and [Direction](../AGENTS.md#direction-a-port-not-an-emulation) before anything else.

## Pick up here (29 December 2026, evening)

**The retail game is a C port.** Andrei asked for it that morning, and Red wrote it over the day with a dozen helpers, each on a part of its own. All of the game's own code is in [port/](../port/) now, 1,855 functions, and nothing of retail is recompiled any more. [The port](port.md) says what is there, how it was compared with the original, and what was not. [What the original gets wrong](mistakes.md) has a page of its own.

- **A build needs no disc.** [build_headless.py](../tools/build_headless.py) and [build_play.py](../tools/build_play.py) compile `port/` for retail. The disc is for running it. `--no-port` recompiles the original instead, to compare the two. The prototype is recompiled as before.
- **A package has the finished retail game in it**, so its setup only checks and copies the disc. That is in [setup_game.py](../launcher/setup_game.py) (`FINISHED`) and the two packagers.
- **What OpenMKSF adds** is asked for by the game's C ([extras.h](../port/extras.h)) and answered in `src/`: the first level, bodies and blood that stay, the wide picture. Without an answer the game is as it was.
- **The game does not slow down any more.** The C takes none of the console's time, so fights go other ways than before, and all 23 recorded runs of retail were recorded again. The scenes are the same a few frames on. The way to the first checkpoint and the first fight were [played again](thirteenth-run.md#the-way-out-of-the-warehouse).
- **The mouse and the gamepad.** Aiming with the mouse went by the register that points to the game's variables. Only recompiled code sets that one, so in the C the mouse did nothing, and no comparison could show it. [mksf_aim.c](../src/mksf_aim.c) goes by the edition now. Retail reads a stick only from a controller whose ANALOG button has been pressed, which no gamepad of today has. So in v0.2.0 a gamepad's sticks do nothing there. The controller is an analog one from the start now ([mksf_game.c](../src/mksf_game.c)), and a gamepad vibrates as the game has its motors turn. Recorded inputs can push the sticks and pull the controller out, and [one run](../runs/play/play-warehouse-sticks.txt) does both. All this was tried with scripts and with SDL's made-up gamepads. Nobody has held a real one.
- **The prototype has captions again** that v0.2.0 lacks, such as HONG KONG before its first level. The library's `SetDrawArea` asks how large video memory is, and nobody had told it. Three of its 19 recorded runs were recorded again for that.
- **The notes on Sony's libraries** in `config/` are names now. They used to tell step by step what those functions do inside. All of them are replaced, from behaviour, and such notes have no place next to that ([rules](../AGENTS.md#clean-room)).

**v0.2.0 is still what people download.** It recompiles both editions on the player's computer. None of this is in a release yet.

**Next:**

1. **A release**, if Andrei wants one. GitHub builds the packages on every push. They were [tried with both discs](releasing.md#with-the-real-discs) on Linux: setup from nothing, setup over v0.2.0 with a saved game, the check of the launcher, the agents' recorded routes. The Windows package was tried under Wine. What is left is a real Windows PC, with a graphics card and with sound.
2. **Play it** from the first level to the last. Nobody has, neither the C nor the recompiled game. The recorded runs start in every level and fight every boss, but many put Jax where they need him.
3. **The prototype in C**, on the same terms ([roadmap](roadmap.md#phase-7-end-state-a-true-port)).
4. The [open threads](#open-threads-roughly-in-order), and [what was not checked](#not-checked-yet) of the new picture.

## v0.2.0 (29 December 2026)

**[v0.2.0](https://github.com/CodaLilitari/OpenMKSF/releases/tag/v0.2.0) is out**, the first release that is not a preview. A player had asked for one launcher with a settings menu in place of two, and for bodies and blood that stay. Red did both, tried the packages with the real discs on Windows and Linux, and published them.

- **[One launcher](launcher.md)** for both editions, on Windows and Linux: [launcher.c](../launcher/launcher.c), with its settings in [settings.tsv](../launcher/settings.tsv), which [setup_game.py](../launcher/setup_game.py) reads as well. A new setting is a few lines in that table. The look is Coda's, from the first launchers. The old C# launchers, their updater and their tests are gone; psyq-recomp's [packagers and updater](https://github.com/CodaLilitari/psyq-recomp/blob/main/docs/packaging.md) do that work now. Existing installations are found, saves included, and built again once.
- **[Bodies and blood](fourteenth-run.md)** of the retail game stay with `--option bodies=stay` and `--option blood=stay`, which are settings in the launcher. The prototype needs neither.
- **GitHub builds both packages** ([Packages](../.github/workflows/packages.yml)) and publishes them ([how to make a release](releasing.md)).
- **The pinned toolkit is on its main branch again,** which draws [as a console does](#the-picture-as-a-console-draws-it-29-december-2026). v0.2.0 came from its branch `openmksf-v0.2` and draws by the older rules.

Small things that came up in its check are still open. The player misses a key that is down for less than a frame, as when a program presses it. The game's window has no icon. On Linux the launcher tells other programs nothing.

### The check of v0.2.0

On Andrei's PC, with Windows 11 (build 26300), 24 processors, a GeForce RTX 5070 Ti and a 4K screen at 300 %. The scripts, logs and pictures are in `E:\OpenMKSF-work\v0.2.0` there, `check2.py` first of all.

**A first build stayed unpublished** because of its launcher: a press on *Close* minimized the window. SDL places a click where it last saw the mouse, and when something makes the pointer jump into the window, as remote control does, that can be the button next to it. The toolkit fixes that now. The same build has two more changes: other programs [can use the launcher](launcher.md#without-a-mouse), and starting it twice brings the open window forward.

**[The files that are out](releases/v0.2.0.sha256):**

- **Without a window:** setup of both editions from the CUE and the BIN, about 20 seconds each, the smoke tests, the exit codes, all seven routes through the [agent server](agent.md), and the toolkit's package check, which draws in a window with Direct3D 12 and with Vulkan.
- **On top of Preview 3** both editions were built again once, and `save.mcd` stayed as it was.
- **All 42 recorded runs** match, 23 of retail and 19 of the prototype, and the recorded fight keeps its dead and its blood when Direct3D 12 draws it. That was done with the games that the first build had made there. This build's are the same files but for the time in their header.
- **By hand:** a double-click opens one sharp window in the middle of the screen, with its icon and without a console. Browse took the CUE. The prototype's image, dropped on the retail tab, led to the right one, and one press set it up. Both games came to the front with Direct3D 12 and sound, walked, aimed with the mouse, and went back to the launcher with Escape twice. Full screen, 16:9 and faster loading work. In a live fight the blood stayed on the floor. Red beat nobody in it, so the dead that stay were only seen in the recorded one.
- **The Linux package,** on Ubuntu 24.04: setup from both BINs, the smoke tests, all seven agent routes, and a session of each edition from its window, with a level chosen from the list. There was no graphics card, so Vulkan drew on the processor.

**Not checked:** a gamepad, the sound by ear (it was measured), a screen reader, what Windows asks about the downloaded program, a file dragged out of Explorer itself (it came from a small window made for this), Windows 10, a graphics card on Linux, and playing a level to its end.

## The picture, as a console draws it (29 December 2026)

Since v0.2.0 the pin is on the toolkit's main branch, at [8e4321e](https://github.com/CodaLilitari/psyq-recomp/commit/8e4321e59e0bfe448534e96e6256785ecc9ef399). Both its renderers follow [rules that were measured on a console](https://github.com/CodaLilitari/psyq-recomp/blob/main/docs/architecture.md#the-picture-measured): a pixel shows what lies at its upper left corner, texels and colors are rounded to the nearest, and the dither pattern is added before the blending. A second Claude session moved the port over and looked at every recorded picture beside its old one. No code of the port had to change.

- **Only pictures changed.** All 42 recorded runs, 23 of retail and 19 of the prototype, end with the same report as before, to the byte: cycles, registers, BIOS calls, disc reads, movie blocks, the state of every voice. The three sound recordings are the same as well. In none of these runs does the game read video memory back, so it cannot notice the difference.
- **Forty of the 42 pictures are recorded again.** The two opening movies stayed as they were. In the others between 0.1 and 82 % of the pixels differ, in most of them by one of a color's 32 steps. The packages of v0.2.0 fit the references [at its tag](https://github.com/CodaLilitari/OpenMKSF/tree/v0.2.0/data), so check them with the [check_mcp.py](../tools/check_mcp.py) from there.
- **What is different in them:**
  - Textures move by up to half a texel. It shows on fences, gratings and tiled floors. The last column of a tile is visible now, so seams look different.
  - Edges move by a pixel. Slivers thinner than a pixel can vanish, such as part of the knife in `level-outworld-boss`.
  - The lines behind the retail title are shaded quads one pixel high. They show the color of their upper edge now, not the one in the middle.
  - Blood, shadows and glows lose their checkerboard. A glow of many layers is a little darker, as each layer is cut to whole steps.
- **Explained, not only looked at.** The drawing commands at the end of each run were recorded and drawn three times: by v0.2.0's renderer, by the new one, and by a separate program that follows the written rules and shares no code with either. The first gives the old picture. The other two give the same new one, to the byte.
- **Black specks and short black lines** along some edges are the game's own, as in `level-office-1` or at the foot of the wall in `level-kashgar-2`. Where one polygon has a corner in the middle of another's edge, whole pixels do not let it lie on that edge. The older pictures have them too, a few pixels off.

### Compared with the original

Red's raw pictures of 23 December show the original programs in [Mednafen](prototypes.md#read-on-23-december-2026-the-original-in-an-emulator), and some of them show the scene of a recorded run or the start of a level. People breathe, smoke drifts and the grid behind the retail title flickers, so only what stands still is compared.

| Scene | Pixels compared | The same in v0.2.0 | The same now |
| --- | --- | --- | --- |
| Prototype: title screen | 76,800, the whole picture | 84.3 % | all |
| Retail: title screen | 108,480 | 88.5 % | all |
| Prototype: `sonya-16000` | 114,000 | 48.6 % | all |
| Prototype: `game-16000` | 112,600 | 62.8 % | all |
| Prototype: start of `kashgar-2` | 114,800 | 24.0 % | all |
| Retail: start of the Gateway | 120,200 | 45.3 % | all |
| Retail: start of the Warehouse | 117,600 | 47.6 % | all but a blinking message that was off in our run |

This also turned up a slip in the toolkit: which corner of a triangle its texture is counted from when two are equally far left. It is put right in the pinned version, and [its notes](https://github.com/CodaLilitari/psyq-recomp/blob/main/docs/architecture.md#the-picture-measured) say what that rests on.

### The window

Tried with retail's player, built with the toolkit one commit before the pinned one. The hardware renderer is the same in both.

- **Drawn by the processor,** it writes the recorded picture of `warehouse-16000` to the byte. With `--widescreen` it stays 4:3 and says so, as the toolkit does now without its hardware renderer.
- **Drawn by the hardware renderer** at 1×, its picture of `level-warehouse` differs from the recorded one in 0.3 % of the color values. In widescreen it was compared with the software picture of the same view, and 0.2 % differ. Cycles are as recorded, but for one more in widescreen.
- **All 42 scenes,** drawn by it at 1× from the recorded commands, differ in less than 0.8 % of the values in 40 of them, mostly by one step. Two are further off. In `level-kashgar-2` it is 1.4 %: the floor is made of very large polygons, and the console's rounded steps add up on them. In `level-gateway-boss` it is 5.3 %: the glow has eight layers, and a graphics card keeps the fractions that a console cuts off each one, so it is brighter.
- **Enlarged, almost nothing changes.** Six of the scenes, drawn at 4× by v0.2.0's hardware renderer and by the new one, differ in at most 0.01 % of their pixels.

### Not checked yet

- **The prototype's player** with this toolkit. Retail's, in C, was built and drew the recorded `warehouse-16000` to the byte, with the processor.
- **The packages with the real discs.** They build, but nobody has set a game up from one yet.
- **A graphics card.** The hardware renderer drew on the processor here, through Mesa's Vulkan.

## The toolkit of 26 December (28 December 2026)

Coda brought psyq-recomp to Previews 5 and 6 on 25 and 26 December, mostly for OpenEhrgeiz: arcade boards, replacement sound packs, native functions that can call the original they replace, launchers with several editions, and packages for Linux. Red went through those commits and moved the port to them. It took one line, `audio_pack.c` in [build_headless.py](../tools/build_headless.py). All 40 recorded runs of both editions came out as before, picture, sound and cycle count. So did both windows' renderers.

## The two prototypes, from the outside (23 December 2026)

Andrei asked for a contribution to Hidden Palace's wiki, whose pages on the two prototypes were stubs. Red ran both in Mednafen, compared the May 10, 2000 build with retail, and wrote the two pages with Andrei's account. Nothing in the port changed. What is new here:

- [The original in an emulator](prototypes.md#read-on-23-december-2026-the-original-in-an-emulator): six unused menus of the May 1999 build and the codes that open them, one of them a working SOUND SETUP, the cutscenes scene by scene, and its items.
- [The May 10, 2000 build](prototypes.md#the-may-10-2000-build), which Andrei has: retail with a few changes still to come.
- [Codes for every level](levels.md#start-at-a-level) in the original programs, and proof that none of the May 1999 maps is in retail.

**The Cutting Room Floor is another matter.** Its [rules](https://tcrf.net/Help:Contents/Rules_%26_Guidelines) forbid language models for "research, editing, writing, etc.", so nothing from an AI collaborator goes there, these notes included.

An idea from it, not started: the port could offer the unused menus of its prototype edition as an option.

## The state on 22 December 2026

Red reviewed everything added since 15 December, went through the levels, and then made a new preview of it all:

- **The libraries** (21 December). The port runs on a toolkit without translated library code, with all eight models of PlayStation devices switched off, in both builds. [Below](#the-libraries-21-december).
- **The levels** (22 December). Every level of both editions starts, and four that stopped the port are fixed. [Below](#the-levels-22-december).
- **Preview 3** (22 December) is the first release with either, and has a level select. [Below](#preview-3-22-december).

### Preview 3 (22 December)

[Windows Preview 3](https://github.com/CodaLilitari/OpenMKSF/releases/tag/v0.1.0-preview.3) is built on [psyq-recomp Preview 4](https://github.com/CodaLilitari/psyq-recomp/releases/tag/v0.1.0-preview.4). Red packaged both ZIPs on Andrei's PC (Windows 11, 24 processors) and tested them there, the first time anything since 19 December ran on a real Windows PC. A first round found four things, all fixed before the release:

- **The level list's field was white** in the picture that Windows makes of a window for a program that asks. Whether it was on the screen too we did not see. The list paints its own field now ([Launcher.cs](https://github.com/CodaLilitari/OpenMKSF/blob/v0.1.0-preview.3/launcher/Launcher.cs)), and it is right in both.
- **The launcher did not say why a game stopped**, only *exit 70*. The player's messages go into `setup.log` now, and the last one into the window.
- **The setup window needed a command line.** `Level select.cmd` in the `app` folder opens it with a double-click. It is in there because Preview 2's updater takes no further file beside the launcher.
- **The game's window** was called *psyq-recomp play* and was small on a 4K screen. It is called OpenMKSF now and takes up to three quarters of the screen.

What the released ZIPs went through there:

- **Setup** from each disc, 40 seconds each. No disc, the other edition's disc, an unknown level and a damaged memory card are refused with a reason.
- **All seven recorded runs** through the packaged [MCP server](agent.md), ending on the recorded picture and cycle count, and **all 33 levels**, each with a picture that Red looked at.
- **Direct3D 12** without a window, at 2× and 4×.
- **A session as a player has it**, in both editions: the launcher started with a level, the game's window, Enter, Space and W sent to that window, a few steps in the level, and the window closed again.
- **Coming from Preview 2**, by starting the new launcher and, with the release out, through Preview 2's own updater: it found Preview 3 in both editions, installed exactly what was built, and that played. The disc copy and the memory card stay.
- **The test suites** of both repositories, 59 and 236 tests.

Not tried: a gamepad, the sound by ear, mouse aiming since the libraries changed, Windows 10, and playing any further than a few steps into a level.

The scripts of this are in `E:\OpenMKSF-work\preview3` on Andrei's PC, `next.py` first of all, with every log and picture. They could become a tool here before the next preview.

**Previews 1 and 2 are withdrawn**, and so are the toolkit's Previews 1 to 3: they were built with the library code that is gone since 21 December. Git still has it under their tags. Take nothing from there.

### The levels (22 December)

- **Four retail levels stopped as they loaded**: Sewer 2, Towers, Office 1 and Office 2. The recompiler had missed functions that only level files name. It finds them now, and eight of the nine roots listed by hand in the config are gone ([thirteenth run](thirteenth-run.md#four-levels-that-stopped-the-port)).
- **`--option level=NAME`** starts a new game at any level ([mksf_level.c](../src/mksf_level.c)). [levels.md](levels.md) has retail's 18 and the prototype's 15, with what is known about each.
- **A second set of pinned runs**, `tools/check_runs.py --set levels`, goes through all of them ([retail](../data/levels-us.json), [prototype](../data/levels-p1999.json)). `tools/wander.py` tries other random walks and keeps the script of any run that stops.
- **The way out of the Warehouse's first section** is found and pinned, up to the first checkpoint ([thirteenth run](thirteenth-run.md#the-way-out-of-the-warehouse)). [find_way.py](../tools/find_way.py) plays it from a list of places, and does it again when the game's timing has changed.
- **Button codes** hidden in the retail game are read and tried ([levels.md](levels.md#button-codes-in-the-retail-game)).

### The libraries (21 December)

- **What went out.** 237 overrides sent library calls to functions that followed the library's code block by block, in the toolkit's `libetc.c`, `libcd.c`, `libgpu.c` and `libgte.c`. The toolkit dropped them ([its handoff](https://github.com/CodaLilitari/psyq-recomp/blob/main/docs/handoff.md) says why), so `src/libcd_glue.c`, `libgpu_glue.c`, `libgte_glue.c` and most of `libetc_glue.c` are gone too. Those library functions run recompiled from the player's disc again.
- **What came in.** [libetc_glue.c](../src/libetc_glue.c) (VSync, callbacks, interrupt masks) and [libapi_glue.c](../src/libapi_glue.c) (root counters) route to replacements written from behaviour. With them the interrupt controller and the timers are off as well. Retail now has 88 overrides and the prototype 77, plus eight each in the movie overlay.
- **How it is checked.** [probes/](../probes/) makes the same calls to each library's original and its replacement ([how to run it](../README.md#compare-the-libraries-with-the-originals)). Retail has libetc, libgpu, libspu, libcd, libpad, libpress and libmcrd; the prototype has the same without libmcrd. Everything they compare matches. The first runs did not: about ten faults came out and are fixed, and the toolkit's handoff lists them.
- **The movie functions**, on 22 December. The toolkit found that its movie ring held less than the original's and never told a game when a movie ended ([its handoff](https://github.com/CodaLilitari/psyq-recomp/blob/main/docs/handoff.md#faults-the-two-games-found)). The repaired ones agree with both editions' libraries on made-up movies, 1,500 for retail and 1,000 for the prototype. Retail reads some of the ring's memory later on, before it sets it, so its references from the Warehouse on were recorded again: the same scenes, half of them at another moment. The prototype's stayed as they were, all 19 of them.
- **References recorded again** on 21 December. The movies, the prototype's title and Sonya's run keep their frames. The retail title, the Warehouse and Jax's run show the same scenes at another phase: the game draws random numbers from cycle timing, and VSync takes different time now. Sound differs wherever a CD stream ends, which used to leave a constant offset behind.
- **Checked on.** Linux with gcc and clang, headless and in the player window with the GPU renderer (Vulkan in software). Windows builds made with mingw-w64 run under Wine to the same cycle counts, frames and sound.

[test_config.py](../tests/test_config.py) keeps the configs, their notes, `src/` and the build lists in agreement.

## Earlier handoff (19 December 2026)

Windows Preview 2 used psyq-recomp Preview 3. Both were [withdrawn on 22 December](#preview-3-22-december). The launchers of the previews had [optional updates](https://github.com/CodaLilitari/OpenMKSF/blob/v0.1.0-preview.3/docs/updates.md) in [Updates.cs](https://github.com/CodaLilitari/OpenMKSF/blob/v0.1.0-preview.3/launcher/Updates.cs) and [update_mksf.py](https://github.com/CodaLilitari/OpenMKSF/blob/v0.1.0-preview.3/launcher/update_mksf.py), and [MCP over stdio](agent.md). The server needs a player built with `--agent-stdio` from the pinned toolkit. Keep the two editions separate and run `python -B -m unittest discover tests -v` before packaging. Run [check_mcp.py](../tools/check_mcp.py) against each installed package to recheck the controller presets against the original manifests and follow the [release steps](releasing.md) when cutting a new version.

### Preview 1

Windows Preview 1, withdrawn as well, brought the separate US retail and May 11, 1999 prototype launchers. Their sources are under [Preview 3's tag](https://github.com/CodaLilitari/OpenMKSF/blob/v0.1.0-preview.3/launcher), with [the archive builder](https://github.com/CodaLilitari/OpenMKSF/blob/v0.1.0-preview.3/tools/package_windows.py).

The Preview 1 ZIPs were built from [4561a22](https://github.com/CodaLilitari/OpenMKSF/commit/4561a226d1171549b9c64ee78c8d0b7016bd5a30) with [toolkit 38da0d5](https://github.com/CodaLilitari/psyq-recomp/commit/38da0d58033b35cf4dca8358846277524b59d79c). For current work, follow the parent repository's submodule pin.

The two packaged players matched cycle counts and final frame hashes on all [three retail](../data/runs-us.json) and [four prototype](../data/runs-p1999.json) routes. Both passed an offscreen Direct3D 12 startup check at 2× for 120 frames. The headless regression suite also checks the recorded audio hashes for the 16,000-frame cases. Full playthroughs remain open.

[check_runs.py](../tools/check_runs.py) now checks fresh outputs, exit status and frame budget before comparing results. Preserve the original manifests unless a reviewed behavior change calls for new references. [Runner tests](../tests/test_runners.py) cover stale results and failed launches.

## Earlier handoff (17 December 2026)

Where this section says six device models, it is eight since 21 December.

Vespera (Antigravity, Google DeepMind) picked up the work from Muse Code's local `5369c58` checkpoint and pivoted to clean-room boundary replacements that genuinely switch off hardware device models, enforced by psyq-recomp's `--disable-device` shutoff gate on both the retail US target (`us`) and the May 11, 1999 prototype (`p1999`):

1. **SIO0 switched off (`3319e98`, `src/libpad_glue.c`)**: all 7 US and 8 p1999 game-called `libpad` entries run on psyq-recomp's `runtime/libpad.c` (zero SIO0 MMIO; eliminated 7.4M US / 12.6M p1999 SIO0 accesses).
2. **CD-ROM & DMA3 switched off (`fa01988`, `src/libcd_direct_glue.c`)**: all 23 US and 23 p1999 game-called `libcd` / STR streaming entries run on psyq-recomp's `runtime/libcd_direct.c` directly over the host disc image (zero CD-ROM MMIO and zero DMA3). `--instant-cd` is plumbed through `tools/build_headless.py` and `tools/build_play.py` to skip non-streaming load latency while keeping STR movies and XA audio paced at drive speed.
3. **Native `libmcrd` over `card.c` (`2fc3637`, `src/libmcrd_glue.c`)**: all 11 US `libmcrd` entries (`0x8008e61c..0x8008fd18`, called from `0x8006f128..0x8006f708`) run on psyq-recomp's `runtime/libmcrd.c`, eliminating `_bu_init`, `InitCard`, `StartCard`, `_card_info`, and all 8 BIOS card event descriptors (verified with `--card`).
4. **GPU MMIO, DMA2 & DMA6 OTC switched off (`f6e28d3`, `src/libgpu_direct_glue.c`)**: all 16 US and 15 p1999 hardware-touching `libgpu` entries run on psyq-recomp's `runtime/libgpu_direct.c`, cutting `T1_COUNT` polling by 96.4% (`8.31M` -> `300k`) and `I_MASK` writes from `221,930` to `6`. `tools/build_play.py` also now supports `--target p1999`.
5. **MDEC, DMA0 & DMA1 switched off (`bddd9ad`, `src/libpress_glue.c`)**: all 8 US (`0x80127674`) and 8 p1999 (`0x801071a0`) hardware-touching `movilib.ovr` `libpress` entries run on psyq-recomp's `runtime/libpress.c` via `"overlay_overrides"` (7/7 cases passed bit-exact on first run).
6. **SPU MMIO, DMA4 & DMA controller switched off (`4c1888e`, `src/libspu_glue.c`)**: all 15 US and 15 p1999 `libspu` entries run on psyq-recomp's `runtime/libspu.c`. The final two one-time `DPCR`/`DICR` writes, in both builds' callback set-up, were skipped under `--disable-device dma`; since 21 December the native `ResetCallback` in `src/libetc_glue.c` does that.
7. **Pinned manifests**: both `data/runs-us.json` (3 cases) and `data/runs-p1999.json` (4 cases, including `sonya-16000`) pin `"disable_devices": ["sio0", "cdrom", "gpu", "mdec", "spu", "dma"]` — **6 of 8 PlayStation hardware device models switched off**, leaving only `I_STAT`, `I_MASK`, `T1_COUNT`/`T1_MODE`, and `T2_MODE`/`T2_TARGET` across every case.
8. **Hardware-accelerated SDL3 GPU renderer (`tools/build_play.py` + `psyq-recomp` `runtime/gpu_hw.c`)**: both `mksf-play` and `mksf-play-p1999` now run hardware-accelerated on Linux Vulkan (SPIR-V) and Windows Direct3D 12 (DXIL) / Vulkan (SPIR-V) with native HD internal resolution (`--res-scale 1..8`, default `4` in GPU mode -> `2048x960` for `512x240`), 24-bit true color or optional PS1 4x4 Bayer dithering, aspect ratio (`--aspect 4:3|16:9|native`), optional transparency-aware bilinear texture filtering, and live `F1`–`F4` hotkeys. Verified across Linux Vulkan, Windows Vulkan, and Windows Direct3D 12 (`0.0000/255` bit-exact on `us/movie-1200` and `p1999/title-6000`; `0.33/255` on 4.2M-polygon Warehouse 3D at 1x; `237.8 fps` at 4x HD on Windows D3D12). Unit suites: `psyq-recomp` **207/207**, `OpenMKSF` **5/5**.
9. **Phase 4 features across both US retail (`us`) and May 11, 1999 prototype (`p1999`) (17 December 2026)**:
    - **True expanded-FOV 16:9 widescreen (`src/mksf_widescreen.c`, `config/slus_00824.json`, `config/p1999.json`)**: pairs `psyq-recomp`'s GTE `3/4` X-projection (`--widescreen` / `F3`) with clean-room sphere-frustum overrides (`US`: `0x800196E8`, `0x800197CC`, `0x80019940`; `p1999`: `0x80017CD8`, `0x80017DBC`) and dynamic `.sdata` portal frustum sync (`US`: `0x800B45D8/DC/E8/EC`, `±262144` -> `±349525`). Exact original 4:3 thresholds & cycle counts when off -> all 7 pinned regression runs remain bit-exact; visually verified 1:1 unstretched proportions with zero outer-edge pop-in on Jax (US Warehouse) and Sonya (`p1999`), plus automatic 4:3 pillarboxing on FMVs and 2D screens.
    - **Texture dumping & HD texture packs (`tools/build_play.py` + `psyq-recomp` `png_io.c` & `gpu_hw.c`)**: `--dump-textures DIR` exports 131–132 unique TIM-sized RGBA PNGs on US Warehouse and 163 on `p1999` Sonya (with identical position-independent 64-bit hashes for shared assets across retail and prototype); `--texture-pack DIR` loads HD replacements recursively with live `F6` toggle. Verified on Windows Direct3D 12 (DXIL) and Windows Vulkan (SPIR-V) with a 131-texture 4x HD pack: **`8,117,894` HD triangle hits**, **227 fps D3D12 / 225 fps Vulkan**, and **`0.0000/255 max=0` bit-exact identity** between D3D12 DXIL and Vulkan SPIR-V (1x accuracy unchanged: `movie-1200` `0.0000/255` at 286 fps, `title-6000` `0.0057/255` at 265 fps).
    - **Keyboard (WASD) + direct mouse aiming & sniper zoom (`src/mksf_aim.c`, `src/mksf_game.c`)**: wired via `psx_game_frame_hook` (`--mouse`, `--mouse-sens`, `--mouse-invert-y`, `--mouse-script`, `--kb-layout wasd|classic`, `F5` capture toggle). Writes zero-inertia yaw/pitch with zoom-scaled sensitivity (`gp+3768`/`gp+2416`) and fractional accumulation plus smooth scroll-wheel sniper zoom (`gp+3832`/`gp+2476`) in 1st-person/sniper mode (`cam_mode == 4 && timer >= 14`), and standing Mouse-X turn (`obj+122` US / `obj+114` p1999) in 3rd person (`cam_mode == 1`). Visually verified yaw/pitch signs and 3rd-person turn on both `us` and `p1999` (Linux Vulkan & Windows Direct3D 12 at 256 fps).
    - Full suites: `psyq-recomp` **224/224**, `OpenMKSF` **5/5**, pinned regressions **7/7 bit-exact** (`us` 3/3 + `p1999` 4/4).
10. **Next**: save states, key rebinding config, deeper gameplay progression / Warehouse exit & cut-level exploration, and Phase 5 Stryker co-op once player entity code is fully mapped.

## Earlier handoff (16 December 2026)

Muse Code picked the work up at Andrei's request. The working checkouts are `C:\Users\Andrei\OpenMKSF` and `C:\Users\Andrei\psyq-recomp`; the E: copies are inputs only.

- **The movies play with sound, memory cards work, and the game stands in the Warehouse walking on scripted input** ([ninth-run.md](ninth-run.md)). The scheduler work is done, processes resume from sleep as a matter of course, and the GTE, drawing, pad, movie, sound and card stops are gone:
  1. **psyq-recomp:** fibers (`fe73ccc`), GTE (`5fef5d1`), VRAM (`b7e4523`), the CPU renderer (`62874bf`), the analog pad (`2b7198e`, `4b86772`), the MDEC (`fb7f4d5`), byte/halfword DMA-register accesses (`16a9667`, the movie fix: libcd enables the CD DMA interrupt by writing DICR's third byte), the SPU's voices and mixer (`f5e051b`), XA-ADPCM into it (`b83db1b`), SPU reverb (`de0d63b`), the SDL3 play front end (`6d481a6`, `17699a3`), memory cards (`e754b3b`) and the native VSync (`90830eb`, [tenth-run.md](tenth-run.md)) are in, each with tests. The submodule here is pinned to `4847995` (libcd's native waits, [twelfth-run.md](twelfth-run.md)).
  2. **Here:** the native scheduler and carry-on are in (`src/process_kernel.c`, under `overrides`). Create (`0x80016CBC`), the tick (`0x80017464`), the exits (`0x80017394`/`0x800173F0`), kill by id (`0x8001699C`) and dispose (`0x80016B5C`) are read; [fourth-run.md](fourth-run.md) has the summary, and the config's `known` entries have the addresses. Seven function starts the analysis missed are in `roots`. The proven input scripts are in `runs/`, retimed in the seventh run (title by frame 6,000 now). `tools/build_headless.py --sound FILE.wav` captures the mix.
  3. **Next:** into the Warehouse and beyond — the game itself, stop by stop; and psyq-recomp's native library replacements. Memory cards are in (16 December, [ninth-run.md](ninth-run.md)): `--card slot1.mcd` on either front end; the game's boot checks find the card and open `bu00:BASLUS-00824` (no save yet, correctly). The window is in too: psyq-recomp's SDL3 play front end (`runtime/play.c`), built here by `tools/build_play.py --sdl <SDL3 folder>`; keyboard/gamepad and sound work, and a `--frames` run through it is frame-identical to headless on Windows and in WSL. The scripted runs are pinned: `tools/check_runs.py` against `data/runs-us.json` (three cases; frame and sound hashes plus report counters), verified identical on Windows and in WSL/Linux on 16 December; both unit suites (psyq-recomp 82 since the twelfth run; here 5) pass on both too.
- **The first native library function** (16 December, [tenth-run.md](tenth-run.md)) was libetc's VSync at `0x80081F8C`, after the linked libraries were named by behaviour (`data/libraries-us.tsv`). It was rewritten on 21 December.
- On 16 December Andrei approved the prototype as a second build target. Its [disc notes](prototypes.md) now identify the May 11 build. See [phase 6](roadmap.md#phase-6-the-may-1999-build-a-second-target) for the current status. Plain addresses and `-us` data still refer to the retail disc.
- **Done, 16 December:** the Windows check of the second and third runs, by Muse Code following Vespera's note; every line matched Linux (`E:\OpenMKSF-work\RESULTS-muse-code-windows.md`).
- **The loader is confirmed** (16 December): every level overlay loads to `0x80122600` (the word at `0x80011878`, through `0x800220BC` and the table at `0x800ABBB8`), `movilib.ovr` and the data file `mot_base.ovr` share `0x80127674` (the word at `0x80011870`, through `0x8002203C`), and `level21.ovr` is never loaded. The [third run's open questions](third-run.md#open-questions) are answered in [disc-notes.md](disc-notes.md#overlays): the reader (`0x80021AE8`) position-checks every sector and restarts the member on a mismatch, which is both the sound files' double read and `mot_base.ovr`'s repeated reads after the movies.
- **Inputs for a new session:** the disc image and the files extracted from it are never in the repositories. On Andrei's PC they are under `E:\OpenMKSF-work\psx-work`:
  - `disc\Mortal Kombat - Special Forces (USA).bin` and `.cue`;
  - `extracted\SLUS_008.24`;
  - and the original archive, `E:\Mortal Kombat - Special Forces (USA).7z`.

  A cloud session copies them in through the device bridge. The bridge's shell on the PC needs about 17 GB free on C:, which it did not have on 15 December, so plan on file copies only.

## Why this project

Andrei asked whether recomps existed of *Mortal Kombat Mythologies: Sub-Zero*, *Mortal Kombat: Shaolin Monks* or *Mortal Kombat: Special Forces*. *Mythologies* has MythologyKombat (PAumedes, PSXRecomp, PlayStation), *Shaolin Monks* has OpenShao (OAleex, from the Xbox version) and MKSM (lagando, from the PlayStation 2 version), and *Special Forces* had nothing: no recomp, no decompilation, no port that we could find. He took *Special Forces* and asked for the same path as OpenDemolition: the same Git and project setup, "not a glorified emulation", and a true replacement of the PlayStation libraries if nobody had built one. Nobody had, so [psyq-recomp](https://github.com/CodaLilitari/psyq-recomp) started the same day ([its prior-art survey](https://github.com/CodaLilitari/psyq-recomp/blob/main/docs/prior-art.md)).

Later that evening Andrei set two things. **The goals** are OpenDemolition's: HD texture packs, keyboard and mouse, and general quality of life; since the game is single-player, online play becomes a co-op mode for later, with **Kurtis Stryker** as the second player. **The baseline**: Red had first proposed skipping OpenDemolition's baseline and checking against an emulator; Andrei asked whether the baseline was not the better reference, now that permissive recompilers exist. It is (same code and timing, call-by-call checks, a playable build early), so OpenMKSF follows OpenDemolition there too, with an emulator only as an occasional independent check. The permissive recompiler is RecompOne (MIT), which the first survey missed; psyq-recomp's [review of it](https://github.com/CodaLilitari/psyq-recomp/blob/main/docs/prior-art.md#recompone-file-by-file) says what can and cannot be taken from it.

On 16 December Andrei called the playable Sonya prototype “practically a whole different game”. The [May 11, 1999 build](prototypes.md) and US retail game now share one engine. Retail remains the reference.

## The approach

- **Recompile Midway's game code, replace PSY-Q natively.** The game's MIPS code (the executable and its overlays) is translated to C ahead of time. Calls into Sony's libraries land in native code: renderer, files, input, sound, saves, movies.
- **A baseline first, as in OpenDemolition.** The libraries recompiled too, over psyq-recomp's device models: the reference every replacement is checked against, and a playable build to hang the goals on early. Not the product.
- **Two repositories, as OpenDemolition has.** psyq-recomp holds everything generic and is a submodule here (`.gitmodules` uses `../psyq-recomp.git`, as OpenDemolition does for katana-recomp). This repository holds what is the game's own.
- **Licence:** the OpenOutwars arrangement, as for OpenDemolition: Apache-2.0 plus the AI Attribution Addendum, with the AI collaborators credited in `NOTICE`.
- **Later:** a separate repository for a matching decompilation, so that game-derived source never lives here.

## Historical baseline (15–16 December 2026)

- **The disc** is identified and hashed ([disc-notes.md](disc-notes.md#the-image)); `tools/mksf_disc.py check` compares an image with [data/disc-us.json](../data/disc-us.json).
- **The archive.** `SF.CDF`'s format is worked out and `tools/mksf_cdf.py` lists and extracts it, nested archives included, 1,405 members ([disc-notes.md](disc-notes.md#sfcdf)). Until the second run it took the member count for the number of records, header included, and missed the last member of each archive.
- **The overlays.** 22 `.ovr` members; the level region at `0x80122600` and the movie overlay at `0x80127674`, with the evidence per file ([data/overlays-us.tsv](../data/overlays-us.tsv)). Part of PSY-Q (the MDEC library) lives in `movilib.ovr`.
- **The survey of the executable** ([disc-notes.md](disc-notes.md#the-executable)): no game function touches an I/O register; 160 library functions are called from game code ([data/library-boundary-us.tsv](../data/library-boundary-us.tsv)); the game uses the GTE inline in 66 functions.
- **The first run** (15 December, evening): `SLUS_008.24` recompiled to C and run headless, with every BIOS call and register access traced, from its entry point through PSY-Q's start-up to its first wait on a device: `CdInit` waiting for the CD controller to answer `CdlNop`, timed in vblanks that never come ([first-run.md](first-run.md)). `tools/build_headless.py` does the recompile, build and run in one step; `config/slus_00824.json` holds the recompiler settings and the names established so far; `src/` holds the game's native code: then only an empty `psx_game_init`; the native process kernel joined it on 16 December.
- **The second run** (the same night), over psyq-recomp's new interrupts, virtual time and first device models, with the disc image: `CdInit` and `ResetGraph` pass, the game finds `SF.CDF`, reads its table, its last member `loadscrn.rgb` (a `loading...` picture, which our archive tool had missed), its sound files and `PERMSFX.LCD`, loads 247 KB into sound RAM, and stops waiting on the controller port in its pad set-up, after 229 frames ([second-run.md](second-run.md)).
- **The third run** (the same night), with the controller port, empty memory card slots and the 20 overlays recompiled: the game reads its pads, finds no memory card, streams its three opening movies (no picture or sound: no MDEC or sound model yet), loads `mot_base.ovr` and enters its game loop, where it stops at Midway's process scheduler, 14,033 frames in ([third-run.md](third-run.md)).
- **The fourth run** (16 December), with the processes on host fibers under the native scheduler in `src/process_kernel.c`: the first waiting process starts and sleeps, the scheduler returns to the frame, and its graphics set-up issues the first GTE command (`MVMVA`), where the run stops, 943 cycles past the third run's stop and otherwise identical ([fourth-run.md](fourth-run.md)).
- **The fifth run** (16 December), with the GTE commands and a drawing GPU in psyq-recomp and seven roots added here: the title screen by frame 18,000, the demo playing at 20,000 (741,029 polygons drawn, a byte-identical frame across two runs), and scripted buttons into the Warehouse, where the game pauses under `controller disconnected` ([fifth-run.md](fifth-run.md)).
- **The sixth run** (16 December), with psyq-recomp's pad an analog pad speaking the configuration protocol, found by counting its commands (`45h` 18,383 times, answered by nothing): the library configures it once and reads it every frame, Jax stands in the Warehouse and walks forward on scripted input ([sixth-run.md](sixth-run.md)).
- **The seventh run** (16 December), with the MDEC in psyq-recomp and byte-wide DICR writes fixed there (the frame-ready interrupt libcd arms per frame): the intro movies decode, the title is up by frame 6,000, and the retimed scripts stand and walk Jax in the Warehouse ([seventh-run.md](seventh-run.md)).
- **The eighth run** (16 December), with the SPU's voices, XA and reverb in psyq-recomp: the same scripted run has sound throughout (444 XA sectors played, 2,236 voices keyed, 267 seconds of WAV), the picture unchanged ([eighth-run.md](eighth-run.md)).
- **The ninth run** (16 December), with memory cards in psyq-recomp: with a card image in slot 1 the game's boot checks find the card and look for `bu00:BASLUS-00824`, finding none, as they should; without a card the pinned runs are unchanged ([ninth-run.md](ninth-run.md)).
- **The tenth run** (16 December): the libraries named by behaviour, and libetc's VSync native, the first library replacement; every counter in the pinned runs is unchanged ([tenth-run.md](tenth-run.md)).
- **The eleventh run** (16 December): the first fight won and the first Warehouse area mapped by coordinates, on the new RAM-dump and per-frame watch tools; the area's exit is unfound ([eleventh-run.md](eleventh-run.md)).
- **The twelfth run** (16 December): libcd's completion waits native, with the A/B evidence for the timing shift written down ([twelfth-run.md](twelfth-run.md)). That code is gone since 21 December. At that point the submodule was `4847995` and the suites had 82 toolkit tests and five port tests.
- **Windows.** Vespera (Gemini in Antigravity) checked the first run on Andrei's PC with LLVM clang: tests and run matched Linux. Her fixes are in `tools/build_headless.py` (it now finds gcc or clang itself, skips a gcc that cannot compile C11, prints warnings, and flushes its output) and in psyq-recomp. Muse Code checked the second and third runs on Windows on 16 December: every line the note named matched Linux.
- Both repositories have been public since 15 December 2026. Vespera set up the early Windows checkouts using Git bundles.

## Updating a checkout

Start with a clean working tree and preserve any local submodule work before updating. From the OpenMKSF checkout with GitHub configured as `origin`, run the following commands.

```sh
git switch main
git pull --ff-only origin main
git submodule update --init --recursive
git submodule status
```

The parent commit selects the toolkit revision. An initialized submodule takes precedence over a sibling checkout. A leading `+` in `git submodule status` indicates a different revision.

## Building outside Git

The source build writes generated C and binaries under the source root. For a disposable build, export both revisions after updating the submodule. Use a new sibling directory and run these commands from the checkout root with Git and tar installed.

```sh
mkdir ../OpenMKSF-build
git archive --format=tar --output=../OpenMKSF-build/port.tar HEAD
tar -xf ../OpenMKSF-build/port.tar -C ../OpenMKSF-build
git -C psyq-recomp archive --format=tar --output=../../OpenMKSF-build/kit.tar HEAD
tar -xf ../OpenMKSF-build/kit.tar -C ../OpenMKSF-build/psyq-recomp
cd ../OpenMKSF-build
```

Follow the [disc and build examples](../README.md#use-your-own-disc) from this export. Keep the export private after building.

## Open threads, roughly in order

1. **Play on.** The Warehouse from its first checkpoint to the boss, and a save made in the game by a player. (A recorded run saves and loads.) Then what a level needs to be finished, level by level. [find_way.py](../tools/find_way.py) and [psyq-recomp's Python client](https://github.com/CodaLilitari/psyq-recomp/blob/main/docs/agent.md#from-python) are the tools for it, and the [thirteenth run](thirteenth-run.md) shows how far they went.
2. The [native port](roadmap.md#phase-7-end-state-a-true-port) of the prototype, function by function, as retail's was done.
3. Save states and configurable key bindings remain on the [player roadmap](roadmap.md#phase-4-andreis-goals). [Stryker co-op](roadmap.md#phase-5-co-op-with-stryker-parked) remains parked.

## Setting up

- Follow [the source instructions](../README.md#use-your-own-disc) for the two editions. The retail checker targets the US disc. The prototype uses `PSX.EXE` with `--target p1999`.
- Run `python -B -m unittest discover tests -v` for the port and `python -B -m unittest discover psyq-recomp/tests -v` for the toolkit. The full suites have 55 and 319 tests. See the [toolkit prerequisites](https://github.com/CodaLilitari/psyq-recomp#try-the-tools-without-a-disc).
- Start with the [bounded headless example](../README.md#build-and-run-headless). Pass `--input FILE` to script the pad or use the [reference checker](../README.md#check-a-run-against-its-reference).

# May 11, 1999 Prototype (`--target p1999`) and Other Prototypes

OpenMKSF supports **two active build targets on the same engine**: the June 2000 US retail release (`--target us`, [disc-notes.md](disc-notes.md), `SLUS-00824`) and **Midway's May 11, 1999 prototype (`--target p1999`, `PSX.EXE`, featuring playable Jax & Sonya and cut menus/levels)**. Both targets run natively with all eight PS1 hardware device models switched off (`--disable-device sio0,cdrom,gpu,mdec,spu,dma,irq,timers`), hardware-accelerated 4x HD Vulkan/Direct3D 12 rendering, true expanded-FOV 16:9 widescreen, HD texture packs, and direct mouse aiming.

[disc-p1999.json](../data/disc-p1999.json) records the disc, boot and archive hashes. See [the overlay table](../data/overlays-p1999.tsv) and [four scripted runs](../data/runs-p1999.json). Players supply their own copy. The [Windows prototype launcher](windows-launcher.md) verifies it before compiling the local player.

## The May 1999 build: one engine, two games

Andrei chose a shared engine on 16 December 2026, describing the prototype as “practically a whole different game”. Each edition now has its own target. Retail remains the primary reference for native code.

The [disc's volume creation field](#read-on-16-december-2026-the-disc-itself) reads 11 May 1999. Some early listings say May 10. The project uses the date on the disc.

- **It exists and is listed.** Hidden Palace's page on the [May 10, 2000 prototype](https://hiddenpalace.org/Mortal_Kombat:_Special_Forces_(May_10,_2000_prototype)) lists another, "Mortal Kombat: Special Forces (May 10, 1999 prototype)".
- **Sonya is playable**, as Andrei said on 16 December 2026.
- **The design it comes from.** Ed Kirk's account on [Unseen64](https://www.unseen64.net/?p=395): "the game was reduced from seven levels down to five", "Sonya was originally playable, but then removed", and "The final release was only half the game that was originally planned". He ties the cuts to John Tobias leaving Midway. The May 1999 build holds sixteen maps, in four places: Hong Kong, Smuggler's Island, Kashgar and a Shokan base. [levels.md](levels.md#may-1999-prototype) lists them; which of them make up his seven is not known here.
- **What was shown that month.** The Real Mortal Kombat's [E3 1999 preview](https://www.trmk.org/features/e3/1999/games/midway/mkspecialforces/preview) says the show build let you "choose from either Jax or Sonya", with a story that could change with your choice and with events in a level, and that it was playable on two Nintendo 64s and two PlayStations. The disc date falls shortly before the show. Whether it was the build shown there remains unverified.

### Initial planning before disc inspection

The following were working hypotheses. The [disc findings](#read-on-16-december-2026-the-disc-itself) below supersede them.

- **The executable.** Its own file name, serial, entry point and size, built from code a year older than the release's. Function addresses will differ throughout, so nothing in `config/slus_00824.json` (roots, overrides, names) carries over by address. Names should carry over by matching functions, as OpenMK4 carries mk4decomp's names into its CD build by evidence (a guess).
- **The archive.** It may have `SF.CDF` in the same format with different members, or a different layout, or no single archive at all. `tools/mksf_cdf.py` should be tried against it before it is assumed to fit.
- **The overlays.** A different set at least, with more levels and Sonya's code, possibly at different load addresses. The overlay loader has to be followed again, as it was for the retail disc ([disc-notes.md](disc-notes.md#overlays)).
- **Midway's process kernel.** The native scheduler in `src/process_kernel.c` overrides the retail addresses (`0x800164C0`, `0x80016538`); the 1999 kernel's addresses and structure layout need reading before the same code can serve it.
- **The PSY-Q libraries.** The retail executable links libraries with RCS dates from 1997 and early 1998 ([disc-notes.md](disc-notes.md#the-executable)), so the prototype may well link the same versions (a guess). psyq-recomp's replacements are generic, but each piece of glue here that names an address needs the prototype's own.
- **The movies and the disc layout.** Any of the thirteen STR movies may be missing, unfinished or different.
- **A prototype disc.** Prototypes are often burnt on CD-R (Hidden Palace notes that the 2000 one was) and may keep debug output that the release drops, which would help the analysis (a guess).

### Read on 16 December 2026: the disc itself

The build's short name is `p1999`. The disc is one MODE2/2352 track of 138,045 sectors, and its volume creation field says 11 May 1999, 01:06:36, matching its name. Hashes for the image, the executable and the archive are in [disc-p1999.json](../data/disc-p1999.json).

- **The executable is `PSX.EXE` and there is no `SYSTEM.CNF`**: the BIOS boots `PSX.EXE` because no `SYSTEM.CNF` names anything else. It is 550,912 bytes (retail: 677,888), loads at `0x80010000` with its stack word at the same `0x801FFFF0`, and enters at `0x8005F3F0`.
- **The same archive.** `SF.CDF` is there, in the retail format: `tools/mksf_cdf.py` reads it as it stands: 198 members, none nested, against retail's 344 records and 1,405 members in all. Only two members are overlays: `mot_base.ovr` (data on retail) and `movilib.ovr`. There are no `level*.ovr` files; the level data is `.LSD`/`.LCD` members, and Sonya's are there beside Jax's (`SFJAXS..`/`SFSYAS..`/`SFSNYA..`).
- **The movies changed entirely.** Eight STR files: `MIDWAY`, `TITLE` and six named `SONYA` to `SONYA6`. None of retail's `LEGAL`, `INTRO`, `TRANS*`, `BOSSROOM`, `ENDING`, `CREDITS` or `JAXSPCH*` files is on this disc.
- **The same PSY-Q libraries.** The four RCS/`Library Programs` strings in the executable match retail's, word for word. The guess above holds.
- **It recompiles with no help, and it boots.** psyq-recomp with no roots and no overrides found 1,668 functions and 100,671 instructions that day, with no load-delay hazards (since 21 December, 1,807 and 105,629; retail has 2,316 and 138,410). `tools/build_headless.py` now takes `--target` (`us` stays the default and means retail everywhere it did before; `p1999` names this build's disc record, config, generated code and binary beside them). The initial run used an empty config before the [current overrides](../config/p1999.json) were added. On the unchanged baseline models, it passes its `ResetGraph` and `CD_init`, reads its archive, sets its pad and sound up, and by frame 600 it is streaming a movie (a `ReadS`, XA playing, the MDEC decoding). `movilib.ovr` loads at `0x801071A0`, proven byte for byte from a RAM dump at the run that stopped on its threshold ([overlays-p1999.tsv](../data/overlays-p1999.tsv)).
- **Reaching the title.** At frame 1,438 the original run stopped on a misaligned read through a bad `gp` at `0x8001557C`. The register saves at `0x800151B0` and `0x80015228` correspond to retail's `0x800164C0` and `0x80016538`. The list head moved to `0x800EF400`, the mask to `0x80095DC8`, the current process to `0x80095DCC`, stamps and next to `0x80095DD4`, `0x80095DD8` and `0x80095F04`, and the saved stack to `0x80095DE8`. With the per-build layout in [process_kernel.c](../src/process_kernel.c) and the two entry overrides, the title screen runs to the 6,000-frame budget.
- **Reproducing gameplay.** [runs-p1999.json](../data/runs-p1999.json) covers the movie at 1,200 frames, the title at 6,000, [Jax](../runs/p1999-start.txt) at 16,000 and [Sonya](../runs/p1999-sonya.txt) at 16,000. Both gameplay cases include sound hashes. The prototype calls BIOS `strstr` (A(24h)) after the mission brief. Its own debug messages, including `malloc block ... should be dirty`, can appear as the level loads.
- **Choosing an agent.** The process at `0x80052254` checks the pad word at `0x80095E0C` for Start or Cross (mask `0x0840` in the game's byte-swapped order) and calls the selection screen at `0x80051C4C`. Press Start at the title to open SELECT YOUR SPECIAL FORCES AGENT. Jax is highlighted by default. Press Right and then Cross for Sonya. The executable also names SELECT PLAYER (`0x80011A0C`), SELECT LEVEL, SELECT FMV, CONTROLLER SETUP and SOUND SETUP. The code that draws the level and movie menus is there (`0x80052B6C`, `0x80052D5C`), but nothing calls it and nothing writes their choices (`0x80095C6E`, `0x80095C6C`).
- **The other levels** (21 December). The first level is always the first entry of the menu's table at `0x8007A904`, so a normal game sees only the Warehouse. `--option level=NAME` makes the choice the menu would have made. Fifteen levels start that way and can be walked with Jax or Sonya. [levels.md](levels.md#may-1999-prototype) says what state they are in, and why the sixteenth, a temple in Kashgar, cannot be started.
- **The per-build glue came by function matching.** The two binaries carry the same library build, so a function's size, its hardware-touch counts and its order in the block identify it across builds; joining the two scanner tables matches nearly every named libcd function uniquely (the streaming handler is the same 2,332 bytes at `0x8006833C`). The matched names are in [p1999.json](../config/p1999.json). Since 21 December the same calls in [probes/](../probes/) run against this build's own libraries, which confirms the matches by what the functions do.
- **Since 17 December 2026: the shared library boundary and Phase 4 features.** `p1999` shares its native library replacements with retail (`libpad`, `libcd`, `libgpu`, `movilib.ovr`'s `libpress`, `libspu`, and since 21 December `libetc` and `libapi`'s root counters). All four pinned runs in `data/runs-p1999.json` pass with all eight device models off. It builds natively for the SDL3 GPU hardware renderer via `tools/build_play.py --target p1999`, and supports true expanded-FOV 16:9 widescreen (`src/mksf_widescreen.c`, widening `0x80017CD8` & `0x80017DBC`), VRAM-hashed texture dumping/HD packs (163 unique textures dumped on `sonya-16000`, sharing hashes with retail where assets match), and direct zero-inertia 1st-person/sniper mouse aiming + scroll-wheel zoom (`src/mksf_aim.c`, `gp = 0x800959B8`).

| Prototype Title Screen (`4x` HD) | Cut Agent Select Screen — Jax & Sonya (`4x` HD) |
| :---: | :---: |
| ![May 1999 Prototype Title Screen](screenshots/p1999-title-4x.png) | ![May 1999 Prototype Select Your Special Forces Agent](screenshots/p1999-select-agent-4x.png) |

| Playable Jax — Hong Kong (`16:9-wide`) | Playable Sonya — Prison (`16:9-wide`) |
| :---: | :---: |
| ![May 1999 Prototype Jax 16:9-wide](screenshots/p1999-jax-4x-wide.png) | ![May 1999 Prototype Sonya 16:9-wide](screenshots/p1999-sonya-4x-wide.png) |

| Sonya with 4x HD Texture Pack (`--texture-pack`) | Sonya First-Person Mouse Aim (`--mouse`) |
| :---: | :---: |
| ![May 1999 Prototype Sonya 4x HD Texture Pack](screenshots/p1999-sonya-4x-wide-hdpack.png) | ![May 1999 Prototype Sonya First-Person Mouse Aim](screenshots/p1999-sonya-fp-mouse-wide.png) |

### How it fits the repository

- Retail uses `--target us` by default and [slus_00824.json](../config/slus_00824.json). Unqualified addresses in project notes refer to retail.
- The prototype uses `--target p1999` with [p1999.json](../config/p1999.json). The shared [build script](../tools/build_headless.py) selects the target's own boot hash, overlays and generated code directory.
- Native code keeps addresses in per-build layouts where the games share behavior. See [process_kernel.c](../src/process_kernel.c). The library glue only names each build's entry points. Generic work belongs in psyq-recomp. The matching library strings make the prototype a limited test of cross-game signatures.

### Restoring Sonya and the cut levels

- **In the 1999 target**, Sonya comes with the build itself, and so do its fifteen startable levels ([levels.md](levels.md#may-1999-prototype)): nothing to restore, only to run.
- **In the retail game**, loading prototype characters or levels from the player's own second disc remains a proposal. The retail disc itself kept too little of the cut levels to bring them back alone. The released launchers keep the two editions separate.
- **Co-op with Stryker** ([phase 5](roadmap.md#phase-5-co-op-with-stryker-parked)) may learn from it. The 1999 build's choice of Jax or Sonya is the only place in either build where the engine handles more than one player character, so reading it should help plan a second player (a guess).

### No game data

The prototype is game data like the retail disc. No images of it, no files from it, nothing converted from it and no recompiled code go into the repositories ([AGENTS.md](../AGENTS.md#never-commit-game-files)). Players supply their own copy, kept outside the checkout as the retail disc is.

## The May 10, 2000 build

Hidden Palace's [page](https://hiddenpalace.org/Mortal_Kombat:_Special_Forces_(May_10,_2000_prototype)) lists it as built on 10 May 2000, from a CD-R, "Released, redump needed", and gives the US final build as 12 June 2000, the date on the retail executable. A month before release, it should be close to the retail game; no target is planned for it. It could serve as a cross-check if a question about the release needs one (a guess).

## Other finds

- **A 2018 find.** Unseen64 reports that Rhythm Lunatic found a playable prototype "from the beta / unreleased version of the game" in mid-2018 ([the same page](https://www.unseen64.net/?p=395)). Whether it is one of the two above is not known here.
- **Nintendo 64.** Unseen64 says a Nintendo 64 version was planned, and The Real Mortal Kombat's preview says it was playable at E3 1999. No Nintendo 64 build has surfaced in what we have read.

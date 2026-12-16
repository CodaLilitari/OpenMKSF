# Prototypes, and the May 1999 build as a second target

The US retail disc ([disc-notes.md](disc-notes.md), SLUS-00824, its executable dated 12 June 2000) is OpenMKSF's target and the reference for everything else. Two prototypes of the PlayStation game are known. One of them, the May 1999 build, is planned as a second target, after the retail game runs ([roadmap, phase 6](roadmap.md#phase-6-the-may-1999-build-a-second-target-later)).

That was true until 16 December 2026, when Andrei pointed at his own copies of both prototypes. The May 1999 copy has now been read (kept outside the checkout, like the retail disc): its hashes and file list are in [disc-p1999.json](../data/disc-p1999.json), and the first facts sit under "Read on 16 December 2026" below. The older text is kept where it still holds; where the disc settled a guess, the guess says so.

## The May 1999 build: one engine, two games

Andrei agreed to this on 16 December 2026. The 1999 build is "practically a whole different game", in his words, so rather than only being mined for the retail game, it becomes a build target in its own right: one engine, two games, the June 2000 release and the May 1999 cut. OpenMK4 does something similar with Mortal Kombat 4's two PC executables, the 1998 CD and GOG's, with the CD build as its reference and GOG's second. The retail release stays the primary target here and the reference that native code is checked against; the 1999 build comes later. Restoring Sonya and the cut levels follows from that.

What is known about it:

- **It exists and is listed.** Hidden Palace's page on the [May 10, 2000 prototype](https://hiddenpalace.org/Mortal_Kombat:_Special_Forces_(May_10,_2000_prototype)) lists another, "Mortal Kombat: Special Forces (May 10, 1999 prototype)".
- **Sonya is playable**, as Andrei said on 16 December 2026.
- **The design it comes from.** Ed Kirk's account on [Unseen64](https://www.unseen64.net/?p=395): "the game was reduced from seven levels down to five", "Sonya was originally playable, but then removed", and "The final release was only half the game that was originally planned". He ties the cuts to John Tobias leaving Midway. How many of those seven levels the May 1999 build holds is not known here.
- **What was shown that month.** The Real Mortal Kombat's [E3 1999 preview](https://www.trmk.org/features/e3/1999/games/midway/mkspecialforces/preview) says the show build let you "choose from either Jax or Sonya", with a story that could change with your choice and with events in a level, and that it was playable on two Nintendo 64s and two PlayStations. The build's date, 10 May 1999, falls just before that show; it may be the show build or close to it (a guess).

### What will differ, for planning

All of this is unverified until a copy is read.

- **The executable.** Its own file name, serial, entry point and size, built from code a year older than the release's. Function addresses will differ throughout, so nothing in `config/slus_00824.json` (roots, overrides, names) carries over by address. Names should carry over by matching functions, as OpenMK4 carries mk4decomp's names into its CD build by evidence (a guess).
- **The archive.** It may have `SF.CDF` in the same format with different members, or a different layout, or no single archive at all. `tools/mksf_cdf.py` should be tried against it before it is assumed to fit.
- **The overlays.** A different set at least, with more levels and Sonya's code, possibly at different load addresses. The overlay loader has to be followed again, as it was for the retail disc ([disc-notes.md](disc-notes.md#overlays)).
- **Midway's process kernel.** The native scheduler in `src/process_kernel.c` overrides the retail addresses (`0x800164C0`, `0x80016538`); the 1999 kernel's addresses and structure layout need reading before the same code can serve it.
- **The PSY-Q libraries.** The retail executable links libraries with RCS dates from 1997 and early 1998 ([disc-notes.md](disc-notes.md#the-executable)), so the prototype may well link the same versions (a guess). psyq-recomp's replacements are generic, but each piece of glue here that names game words (VSync's counter at `0x800ADA30` in `src/libetc_glue.c`, for one) needs the prototype's own.
- **The movies and the disc layout.** Any of the thirteen STR movies may be missing, unfinished or different.
- **A prototype disc.** Prototypes are often burnt on CD-R (Hidden Palace notes that the 2000 one was) and may keep debug output that the release drops, which would help the analysis (a guess).

### Read on 16 December 2026: the disc itself

The build's short name is `p1999`. The disc is one MODE2/2352 track of 138,045 sectors, and its volume creation field says 11 May 1999, 01:06:36, matching its name. Hashes for the image, the executable and the archive are in [disc-p1999.json](../data/disc-p1999.json).

- **The executable is `PSX.EXE` and there is no `SYSTEM.CNF`**: the BIOS boots `PSX.EXE` because no `SYSTEM.CNF` names anything else. It is 550,912 bytes (retail: 677,888), loads at `0x80010000` with its stack word at the same `0x801FFFF0`, and enters at `0x8005F3F0`.
- **The same archive.** `SF.CDF` is there, in the retail format: `tools/mksf_cdf.py` reads it as it stands: 198 members, none nested, against retail's 344 records and 1,405 members in all. Only two members are overlays: `mot_base.ovr` (data on retail) and `movilib.ovr`. There are no `level*.ovr` files; the level data is `.LSD`/`.LCD` members, and Sonya's are there beside Jax's (`SFJAXS..`/`SFSYAS..`/`SFSNYA..`).
- **The movies changed entirely.** Eight STR files: `MIDWAY`, `TITLE` and six named `SONYA` to `SONYA6`. None of retail's `LEGAL`, `INTRO`, `TRANS*`, `BOSSROOM`, `ENDING`, `CREDITS` or `JAXSPCH*` files is on this disc.
- **The same PSY-Q libraries.** The four RCS/`Library Programs` strings in the executable match retail's, word for word. The guess above holds.
- **It recompiles with no help, and it boots.** psyq-recomp with no roots and no overrides finds 1,668 functions and 100,671 instructions (retail: 2,141 and 133,977), with no load-delay hazards. `tools/build_headless.py` now takes `--target` (`us` stays the default and means retail everywhere it did before; `p1999` names this build's disc record, config, generated code and binary beside them). With an empty [config/p1999.json](../config/p1999.json) the prototype builds and runs on the unchanged baseline models: it passes its `ResetGraph` and `CD_init`, reads its archive, sets its pad and sound up, and by frame 600 it is streaming a movie (a `ReadS`, XA playing, the MDEC decoding). `movilib.ovr` loads at `0x801071A0`, proven byte for byte from a RAM dump at the run that stopped on its threshold ([overlays-p1999.tsv](../data/overlays-p1999.tsv)).
- **It stopped where retail needed fibers, and the same fix carries it to its title.** At frame 1,438 the first run died on a misaligned read through a bad `gp` at `0x8001557C`, just after the second movie starts. The register-push pairs at `0x800151B0` and `0x80015228` with their `jr v0` exits are this build's process dispatch and carry-on: read against retail's `0x800164C0`/`0x80016538`, the code is instruction for instruction the same, with its globals moved (list head `0x800EF400`, mask `0x80095DC8`, current `0x80095DCC`, stamps and next at `0x80095DD4`/`0x80095DD8`/`0x80095F04`, saved stack `0x80095DE8`) and the process structure's fields at the same offsets. `src/process_kernel.c` now takes those as a layout per build, the config overrides the two entries, and with processes on fibers the build runs 6,000 frames to its title screen ("START GAME", 25,106 polygons in, still going at the budget). Its 6,000-frame cycle count lands 15 cycles from retail's title case. - **It plays, and it has pinned runs of its own.** `tools/check_runs.py` takes the same `--target`, and [runs-p1999.json](../data/runs-p1999.json) pins three cases: a movie frame at 1,200, the title at 6,000, and a scripted run ([p1999-start.txt](../runs/p1999-start.txt)) that presses Start, pages through the "MISSION BRIEF: HONG KONG" text with Cross, and stands Jax in the first area at 16,000 frames with the run's sound hashed. One generic gap fell out on the way: past the brief the build calls BIOS `strstr` (A(24h)), which psyq-recomp now answers (`0f3078e` there), and its own debug prints stay on — `malloc block ... should be dirty` scrolls past as the level loads, as the CD-R guess above hoped. - **The player choice is in the data; its door is not the title screen.** The executable's own text holds a menu set — SELECT PLAYER (at `0x80011A0C`), SELECT LEVEL naming eight levels, SELECT FMV, CONTROLLER SETUP and SOUND SETUP — and a table near the title data pairs JAX with SONYA. Probed so far: on the title, Down does nothing, Start and Cross both start as Jax straight into the brief, and holding Select+L1+R1 (then Select alone) opens nothing. So the E3 preview's character choice exists in this build's data, but what opens those menus — a code, a second pad, a build switch — is still to find.
- **The per-build glue is under way, by function matching.** The two binaries carry the same library build, so a function's size, its hardware-touch counts and its order in the block identify it across builds; joining the two scanner tables matches nearly every named libcd function uniquely (the streaming handler is the same 2,332 bytes at `0x8006833C`), and each match is read in the generated code before it is trusted. Native so far for this build: the process kernel, VSync, six libgte entries, and libcd group by group — the position conversions, the getters and callbacks, the waits, CD_cw and the control sends, CD_init and CdInit, file search and the read family (CdReadFile, the read start, wait and set-up, and the sector-count and data callbacks), and the streaming family (start, set-up, ring release and read, stop, sector count, reset and the data handler) — with this build's state words in the same `src/` glue files under `mksf_p1999_` names, each group held to the pinned runs (all three still exact, the movie case included, so the streaming handler's charges match its guest body). The named libcd boundary is now native on this build too, as it already was on retail.

### How it fits the repository

- The retail disc keeps its meaning: plain addresses, the `-us` data files, `config/slus_00824.json` and `runs/` all mean the retail game.
- The 1999 build gets its own set beside them when the work starts: its hashes and file list, its overlay table, its config, its pinned runs and its notes. The tools should take the build as an option rather than being copied. File names and the build's short name (for example `proto-1999`) are settled when the first copy is read.
- Native code in `src/` keeps the game's addresses in a layout per build, as `src/libetc_glue.c` already does, so that the same code can serve both builds where they match.
- Anything generic still goes to psyq-recomp. The prototype is also a second binary for psyq-recomp's analysis, though a weak test of its signature sets, since it probably links the same libraries (a guess).

### Restoring Sonya and the cut levels

- **In the 1999 target**, Sonya and whatever levels the build has come with the build itself: nothing to restore, only to run.
- **In the retail game**, bringing Sonya or a level across from the 1999 build would mean the release's code loading data from the player's own copy of the prototype at run time. It waits until both builds run.
- **Co-op with Stryker** ([phase 5](roadmap.md#phase-5-co-op-with-stryker-parked)) may learn from it. The 1999 build's choice of Jax or Sonya is the only place in either build where the engine handles more than one player character, so reading it should help plan a second player (a guess).

### No game data

The prototype is game data like the retail disc. No images of it, no files from it, nothing converted from it and no recompiled code go into the repositories ([AGENTS.md](../AGENTS.md#never-commit-game-files)). Players supply their own copy, kept outside the checkout as the retail disc is.

## The May 10, 2000 build

Hidden Palace's [page](https://hiddenpalace.org/Mortal_Kombat:_Special_Forces_(May_10,_2000_prototype)) lists it as built on 10 May 2000, from a CD-R, "Released, redump needed", and gives the US final build as 12 June 2000, the date on the retail executable. A month before release, it should be close to the retail game; no target is planned for it. It could serve as a cross-check if a question about the release needs one (a guess).

## Other finds

- **A 2018 find.** Unseen64 reports that Rhythm Lunatic found a playable prototype "from the beta / unreleased version of the game" in mid-2018 ([the same page](https://www.unseen64.net/?p=395)). Whether it is one of the two above is not known here.
- **Nintendo 64.** Unseen64 says a Nintendo 64 version was planned, and The Real Mortal Kombat's preview says it was playable at E3 1999. No Nintendo 64 build has surfaced in what we have read.

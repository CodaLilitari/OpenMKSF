# OpenMKSF handoff, December 2026

Andrei started OpenMKSF on 15 December 2026. Read [AGENTS.md](../AGENTS.md) before contributing, and [Direction](../AGENTS.md#direction-a-port-not-an-emulation) before anything else.

## Pick up here (end of 15 December 2026)

Andrei paused the work at about 22:00 Eastern. Everything is committed and pushed. The code is as of OpenMKSF `faa45be` and psyq-recomp `0f5b522`; the commits after those change only the documentation.

- **The game stops at Midway's process scheduler.** The third run ends when `0x800164C0` jumps to a sleeping process's resume address, in the middle of a function ([third-run.md](third-run.md)). The next job is to run the game's processes on host fibers:
  1. **psyq-recomp:** a fiber module (`ucontext` on Linux and macOS, Windows fibers), and `psx_stop` made safe inside a fiber (switch to the main fiber first, then leave the run). Add a test with two guest processes that take turns.
  2. **Here:** native versions of the scheduler `0x800164C0` and its "carry on" entry `0x80016538`, in `src/`, named under `overrides` in [config/slus_00824.json](../config/slus_00824.json). [third-run.md](third-run.md#midways-process-kernel-as-the-code-shows-it) has the process structure, how sleep (`0x80016894`) saves a process, and the plan.
  3. **Still to read:** how processes are created and killed. Leads are the code that uses the list head at `0x801044F0`, found by a scan for `lui 0x8010` with the offset `0x44F0` and checked against the recompiled functions:
     - `0x80016844` clears it;
     - `0x8001699C`, `0x80016A10`, `0x80016A98`, `0x80017344`, `0x80017464`, `0x8001C428` and `level1.ovr 0x80124330` read it, as the scheduler does;
     - `0x800145B4` (which calls the scheduler), `0x80017EF4` and `0x8001CA68` take its address.

     Besides sleep, `0x80017394` and `0x800173F0` call the carry-on entry.
  4. **Rerun.** The next stop will probably be the first GTE command or the GPU's drawing.
- **Waiting for Andrei's go-ahead:** Vespera's Windows check of the second and third runs. Her note is at `E:\OpenMKSF-work\HANDOFF-for-Vespera-2.md`. It also brings the repositories on E: up to date; they are still at the first run's commits (`2f8617c`, `589c7b1`).
- **Open questions** are listed in [third-run.md](third-run.md#open-questions): `mot_base.ovr` read 23 times after the movies, and the sound files read twice.
- **Inputs for a new session:** the disc image and the files extracted from it are never in the repositories. On Andrei's PC they are under `E:\OpenMKSF-work\psx-work`:
  - `disc\Mortal Kombat - Special Forces (USA).bin` and `.cue`;
  - `extracted\SLUS_008.24`;
  - and the original archive, `E:\Mortal Kombat - Special Forces (USA).7z`.

  A cloud session copies them in through the device bridge. The bridge's shell on the PC needs about 17 GB free on C:, which it did not have on 15 December, so plan on file copies only.

## Why this project

Andrei asked whether recomps existed of *Mortal Kombat Mythologies: Sub-Zero*, *Mortal Kombat: Shaolin Monks* or *Mortal Kombat: Special Forces*. *Mythologies* has MythologyKombat (PAumedes, PSXRecomp, PlayStation), *Shaolin Monks* has OpenShao (OAleex, from the Xbox version) and MKSM (lagando, from the PlayStation 2 version), and *Special Forces* had nothing: no recomp, no decompilation, no port that we could find. He took *Special Forces* and asked for the same path as OpenDemolition: the same Git and project setup, "not a glorified emulation", and a true replacement of the PlayStation libraries if nobody had built one. Nobody had, so [psyq-recomp](https://github.com/CodaLilitari/psyq-recomp) started the same day ([its prior-art survey](https://github.com/CodaLilitari/psyq-recomp/blob/main/docs/prior-art.md)).

Later that evening Andrei set two things. **The goals** are OpenDemolition's: HD texture packs, keyboard and mouse, and general quality of life; since the game is single-player, online play becomes a co-op mode for later, with **Kurtis Stryker** as the second player. **The baseline**: Red had first proposed skipping OpenDemolition's baseline and checking against an emulator; Andrei asked whether the baseline was not the better reference, now that permissive recompilers exist. It is (same code and timing, call-by-call checks, a playable build early), so OpenMKSF follows OpenDemolition there too, with an emulator only as an occasional independent check. The permissive recompiler is RecompOne (MIT), which the first survey missed; psyq-recomp's [review of it](https://github.com/CodaLilitari/psyq-recomp/blob/main/docs/prior-art.md#recompone-file-by-file) says what can and cannot be taken from it.

## The approach

- **Recompile Midway's game code, replace PSY-Q natively.** The game's MIPS code (the executable and its overlays) is translated to C ahead of time. Calls into Sony's libraries land in native code: renderer, files, input, sound, saves, movies.
- **A baseline first, as in OpenDemolition.** The libraries recompiled too, over psyq-recomp's device models: the reference every replacement is checked against, and a playable build to hang the goals on early. Not the product.
- **Two repositories, as OpenDemolition has.** psyq-recomp holds everything generic and is a submodule here (`.gitmodules` uses `../psyq-recomp.git`, as OpenDemolition does for katana-recomp). This repository holds what is the game's own.
- **Licence:** the OpenOutwars arrangement, as for OpenDemolition: Apache-2.0 plus the AI Attribution Addendum, with the AI collaborators credited in `NOTICE`.
- **Later:** a separate repository for a matching decompilation, so that game-derived source never lives here.

## Where things stand

- **The disc** is identified and hashed ([disc-notes.md](disc-notes.md#the-image)); `tools/mksf_disc.py check` compares an image with [data/disc-us.json](../data/disc-us.json).
- **The archive.** `SF.CDF`'s format is worked out and `tools/mksf_cdf.py` lists and extracts it, nested archives included, 1,405 members ([disc-notes.md](disc-notes.md#sfcdf)). Until the second run it took the member count for the number of records, header included, and missed the last member of each archive.
- **The overlays.** 22 `.ovr` members; the level region at `0x80122600` and the movie overlay at `0x80127674`, with the evidence per file ([data/overlays-us.tsv](../data/overlays-us.tsv)). Part of PSY-Q (the MDEC library) lives in `movilib.ovr`.
- **The survey of the executable** ([disc-notes.md](disc-notes.md#the-executable)): no game function touches an I/O register; 160 library functions are called from game code ([data/library-boundary-us.tsv](../data/library-boundary-us.tsv)); the game uses the GTE inline in 66 functions.
- **The first run** (15 December, evening): `SLUS_008.24` recompiled to C and run headless, with every BIOS call and register access traced, from its entry point through PSY-Q's start-up to its first wait on a device: `CdInit` waiting for the CD controller to answer `CdlNop`, timed in vblanks that never come ([first-run.md](first-run.md)). `tools/build_headless.py` does the recompile, build and run in one step; `config/slus_00824.json` holds the recompiler settings and the names established so far; `src/` holds the game's native code: so far only an empty `psx_game_init` in `src/mksf_game.c`.
- **The second run** (the same night), over psyq-recomp's new interrupts, virtual time and first device models, with the disc image: `CdInit` and `ResetGraph` pass, the game finds `SF.CDF`, reads its table, its last member `loadscrn.rgb` (a `loading...` picture, which our archive tool had missed), its sound files and `PERMSFX.LCD`, loads 247 KB into sound RAM, and stops waiting on the controller port in its pad set-up, after 229 frames ([second-run.md](second-run.md)).
- **The third run** (the same night), with the controller port, empty memory card slots and the 20 overlays recompiled: the game reads its pads, finds no memory card, streams its three opening movies (no picture or sound: no MDEC or sound model yet), loads `mot_base.ovr` and enters its game loop, where it stops at Midway's process scheduler, 14,033 frames in ([third-run.md](third-run.md)).
- **Windows.** Vespera (Gemini in Antigravity) checked the first run on Andrei's PC with LLVM clang: tests and run matched Linux. Her fixes are in `tools/build_headless.py` (it now finds gcc or clang itself, skips a gcc that cannot compile C11, prints warnings, and flushes its output) and in psyq-recomp. The second and third runs have not been built on Windows yet.
- **On GitHub, public, since 15 December 2026**: [CodaLilitari/OpenMKSF](https://github.com/CodaLilitari/OpenMKSF) and [CodaLilitari/psyq-recomp](https://github.com/CodaLilitari/psyq-recomp), pushed from the cloud workspace. Andrei's PC also has the history as Git bundles in `E:\OpenMKSF-work\git`, and Git repositories made from them in `E:\OpenMKSF-work\OpenMKSF` ([The copy on Andrei's PC](#the-copy-on-andreis-pc)).

## The copy on Andrei's PC

`E:\OpenMKSF-work` holds Git bundles of both repositories (`git\`), replaced at the end of each session that changes them, and the two repositories themselves (`OpenMKSF\`, with the toolkit in `OpenMKSF\psyq-recomp\`), which Vespera made from the bundles on 15 December. The remote file tools cannot write inside `.git`, so the cloud workspace delivers bundles, not commits. To bring the repositories up to date, offline, from `E:\OpenMKSF-work\OpenMKSF`:

```bat
git fetch ..\git\OpenMKSF.bundle main
git merge --ff-only FETCH_HEAD
cd psyq-recomp
git fetch ..\..\git\psyq-recomp.bundle main
git merge --ff-only FETCH_HEAD
```

Or connect them to GitHub once (`git remote add origin https://github.com/CodaLilitari/OpenMKSF.git`, and the same with `psyq-recomp.git` in `psyq-recomp\`) and `git pull origin main` in each. A fresh `git clone --recursive https://github.com/CodaLilitari/OpenMKSF.git` elsewhere works too. Vespera's unpacked disc and extracted executable are in `E:\OpenMKSF-work\psx-work`.

## Open threads, roughly in order

1. **The process kernel**, where the game stops now. Midway's scheduler at `0x800164C0` (and `0x80016538`, where it carries on after a process sleeps) switches stacks and jumps into the middle of functions. [third-run.md](third-run.md#midways-process-kernel-as-the-code-shows-it) has the structures, the scheduler and sleep (`0x80016894`), and the plan: host fibers in psyq-recomp, and native versions of the two entries here (`overrides` in the config, code in `src/`). Still to find: how processes are created and killed.
2. **After the kernel**, as the game asks: the GTE commands, the GPU's drawing (the loading picture is the first frame to check), the MDEC for the movies, sound. Also the open questions in the [third run](third-run.md#open-questions): `mot_base.ovr` read 23 times, the sound files read twice.
3. **The loader.** The second run shows the archive reader at work: `0x80021F04` given `sf.cdf`, then members looked up by name (`0x80021E6C` gives the size) and read into a buffer (`0x80021C34`), each sector going through a buffer at `0x8010F120` ([second-run.md](second-run.md#the-loading-picture)). Follow it from the overlays' names (the executable references `level1.ovr`, `movilib.ovr` and `mot_base.ovr`) to confirm the load addresses of the "probable" and "assumed" overlays, and how the executable chooses its calls into the level region. Also why it reads `MKMSF.WMD` and `MKMSF.WSD` twice each.
4. **The baseline** (psyq-recomp's phase 3), then `SLUS_008.24` on it: movies, title screen, the Warehouse ([roadmap](roadmap.md#phase-2-the-baseline-started)). Runs that need buttons use `--input` scripts; keep the ones the docs cite in a `runs/` folder.
5. **Names for the boundary**, starting with libetc, libcd and libgpu, in a symbol map under `symbols/` (the format OpenOutwars and OpenDemolition use).
6. **The goals** once the baseline runs: texture packs, keyboard and mouse, widescreen and resolution, save states ([roadmap](roadmap.md#phase-4-andreis-goals)). Andrei raised keyboard and mouse again on 15 December. In the baseline the keyboard will drive the pad model (`psx_pad_buttons`); in the product the native pad library takes the keyboard and mouse, with mouse aiming as game glue.
7. **Co-op with Stryker**, parked: it needs the player code understood first ([roadmap](roadmap.md#phase-5-co-op-with-stryker-parked)).

## Setting up

- Clone with `--recursive`, or run `git submodule update --init`, to get `psyq-recomp/`.
- Verify your disc with `python -B tools/mksf_disc.py check game.cue` (track SHA-256 `3d954700…7e8925ab`). Keep game files and everything extracted from them outside the checkout.
- `python -B -m unittest discover tests` runs the tests here; `python -B -m unittest discover psyq-recomp/tests` runs the toolkit's (two of them compile C: they need gcc or clang, or the compiler `CC` names).
- `python -B tools/build_headless.py --exe ../psx-work/extracted/SLUS_008.24 --disc "../psx-work/Mortal Kombat - Special Forces (USA).bin" --run --trace build/trace.txt` recompiles (with the overlays, read from the disc image into `build/overlays/`), builds and runs the game headless. Without `--disc` the CD drive has no disc and the overlays are left out (`--cdf` takes an extracted `SF.CDF` for them instead); `--input FILE` scripts the pad. It needs gcc or clang (on Windows, LLVM's clang; `--cc` or `CC` picks one) and writes only under `generated/` and `build/`, which are never committed.

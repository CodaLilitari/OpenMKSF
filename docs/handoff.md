# OpenMKSF handoff, December 2026

Andrei started OpenMKSF on 15 December 2026. Read [AGENTS.md](../AGENTS.md) before contributing, and [Direction](../AGENTS.md#direction-a-port-not-an-emulation) before anything else.

## Pick up here (16 December 2026)

Muse Code picked the work up at Andrei's request. The working checkouts are `C:\Users\Andrei\OpenMKSF` and `C:\Users\Andrei\psyq-recomp`; the E: copies are inputs only.

- **The movies play with sound, memory cards work, and the game stands in the Warehouse walking on scripted input** ([ninth-run.md](ninth-run.md)). The scheduler work is done, processes resume from sleep as a matter of course, and the GTE, drawing, pad, movie, sound and card stops are gone:
  1. **psyq-recomp:** fibers (`fe73ccc`), GTE (`5fef5d1`), VRAM (`b7e4523`), the CPU renderer (`62874bf`), the analog pad (`2b7198e`, `4b86772`), the MDEC (`fb7f4d5`), byte/halfword DMA-register accesses (`16a9667`, the movie fix: libcd enables the CD DMA interrupt by writing DICR's third byte), the SPU's voices and mixer (`f5e051b`), XA-ADPCM into it (`b83db1b`), SPU reverb (`de0d63b`), the SDL3 play front end (`6d481a6`, `17699a3`) and memory cards (`e754b3b`) are in, each with tests. The submodule here is pinned to `e754b3b`.
  2. **Here:** the native scheduler and carry-on are in (`src/process_kernel.c`, under `overrides`). Create (`0x80016CBC`), the tick (`0x80017464`), the exits (`0x80017394`/`0x800173F0`), kill by id (`0x8001699C`) and dispose (`0x80016B5C`) are read; [fourth-run.md](fourth-run.md) has the summary, and the config's `known` entries have the addresses. Seven function starts the analysis missed are in `roots`. The proven input scripts are in `runs/`, retimed in the seventh run (title by frame 6,000 now). `tools/build_headless.py --sound FILE.wav` captures the mix.
  3. **Next:** into the Warehouse and beyond — the game itself, stop by stop; and psyq-recomp's native library replacements. Memory cards are in (16 December, [ninth-run.md](ninth-run.md)): `--card slot1.mcd` on either front end; the game's boot checks find the card and open `bu00:BASLUS-00824` (no save yet, correctly). The window is in too: psyq-recomp's SDL3 play front end (`runtime/play.c`), built here by `tools/build_play.py --sdl <SDL3 folder>`; keyboard/gamepad and sound work, and a `--frames` run through it is frame-identical to headless on Windows and in WSL. The scripted runs are pinned: `tools/check_runs.py` against `data/runs-us.json` (three cases; frame and sound hashes plus report counters), verified identical on Windows and in WSL/Linux on 16 December; both unit suites (psyq-recomp 77, here 5) pass on both too.
- **Done, 16 December:** the Windows check of the second and third runs, by Muse Code following Vespera's note; every line matched Linux (`E:\OpenMKSF-work\RESULTS-muse-code-windows.md`).
- **The loader is confirmed** (16 December): every level overlay loads to `0x80122600` (the word at `0x80011878`, through `0x800220BC` and the table at `0x800ABBA8`), `movilib.ovr` and the data file `mot_base.ovr` share `0x80127674` (the word at `0x80011870`, through `0x8002203C`), and `level21.ovr` is never loaded. The [third run's open questions](third-run.md#open-questions) are answered in [disc-notes.md](disc-notes.md#overlays): the reader (`0x80021AE8`) position-checks every sector and restarts the member on a mismatch, which is both the sound files' double read and `mot_base.ovr`'s repeated reads after the movies.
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
- **The first run** (15 December, evening): `SLUS_008.24` recompiled to C and run headless, with every BIOS call and register access traced, from its entry point through PSY-Q's start-up to its first wait on a device: `CdInit` waiting for the CD controller to answer `CdlNop`, timed in vblanks that never come ([first-run.md](first-run.md)). `tools/build_headless.py` does the recompile, build and run in one step; `config/slus_00824.json` holds the recompiler settings and the names established so far; `src/` holds the game's native code: then only an empty `psx_game_init`; the native process kernel joined it on 16 December.
- **The second run** (the same night), over psyq-recomp's new interrupts, virtual time and first device models, with the disc image: `CdInit` and `ResetGraph` pass, the game finds `SF.CDF`, reads its table, its last member `loadscrn.rgb` (a `loading...` picture, which our archive tool had missed), its sound files and `PERMSFX.LCD`, loads 247 KB into sound RAM, and stops waiting on the controller port in its pad set-up, after 229 frames ([second-run.md](second-run.md)).
- **The third run** (the same night), with the controller port, empty memory card slots and the 20 overlays recompiled: the game reads its pads, finds no memory card, streams its three opening movies (no picture or sound: no MDEC or sound model yet), loads `mot_base.ovr` and enters its game loop, where it stops at Midway's process scheduler, 14,033 frames in ([third-run.md](third-run.md)).
- **The fourth run** (16 December), with the processes on host fibers under the native scheduler in `src/process_kernel.c`: the first waiting process starts and sleeps, the scheduler returns to the frame, and its graphics set-up issues the first GTE command (`MVMVA`), where the run stops, 943 cycles past the third run's stop and otherwise identical ([fourth-run.md](fourth-run.md)).
- **The fifth run** (16 December), with the GTE commands and a drawing GPU in psyq-recomp and seven roots added here: the title screen by frame 18,000, the demo playing at 20,000 (741,029 polygons drawn, a byte-identical frame across two runs), and scripted buttons into the Warehouse, where the game pauses under `controller disconnected` ([fifth-run.md](fifth-run.md)).
- **The sixth run** (16 December), with psyq-recomp's pad an analog pad speaking the configuration protocol, found by counting its commands (`45h` 18,383 times, answered by nothing): the library configures it once and reads it every frame, Jax stands in the Warehouse and walks forward on scripted input ([sixth-run.md](sixth-run.md)).
- **The seventh run** (16 December), with the MDEC in psyq-recomp and byte-wide DICR writes fixed there (the frame-ready interrupt libcd arms per frame): the intro movies decode, the title is up by frame 6,000, and the retimed scripts stand and walk Jax in the Warehouse ([seventh-run.md](seventh-run.md)).
- **The eighth run** (16 December), with the SPU's voices, XA and reverb in psyq-recomp: the same scripted run has sound throughout (444 XA sectors played, 2,236 voices keyed, 267 seconds of WAV), the picture unchanged ([eighth-run.md](eighth-run.md)).
- **Windows.** Vespera (Gemini in Antigravity) checked the first run on Andrei's PC with LLVM clang: tests and run matched Linux. Her fixes are in `tools/build_headless.py` (it now finds gcc or clang itself, skips a gcc that cannot compile C11, prints warnings, and flushes its output) and in psyq-recomp. Muse Code checked the second and third runs on Windows on 16 December: every line the note named matched Linux.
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

1. **Sound** is done ([eighth-run.md](eighth-run.md)): XA-ADPCM to the SPU, the SPU's voices and mixer, and reverb, in psyq-recomp from psx-spx.
3. **The loader** is followed and confirmed ([disc-notes.md](disc-notes.md#overlays)): one destination word per region (levels `0x80122600`, movie/`mot_base` `0x80127674`), the level table at `0x800ABBA8`, three fixed entry addresses in the level region, and the position-checking reader whose restarts explain the double reads. Also answered along the way: `level21.ovr` is never loaded and no longer recompiled, and `mot_base.ovr` is data that shares the movie region, so it stays out of the recompile set (`tools/build_headless.py` skips TSV rows whose status says data).
4. **The baseline** (psyq-recomp's phase 3), then `SLUS_008.24` on it: movies, title screen, the Warehouse ([roadmap](roadmap.md#phase-2-the-baseline-started)). Runs that need buttons use `--input` scripts; keep the ones the docs cite in a `runs/` folder.
5. **Names for the boundary**, starting with libetc, libcd and libgpu, in a symbol map under `symbols/` (the format OpenOutwars and OpenDemolition use).
6. **The goals** once the baseline runs: texture packs, keyboard and mouse, widescreen and resolution, save states ([roadmap](roadmap.md#phase-4-andreis-goals)). Andrei raised keyboard and mouse again on 15 December. In the baseline the keyboard will drive the pad model (`psx_pad_buttons`); in the product the native pad library takes the keyboard and mouse, with mouse aiming as game glue.
7. **Co-op with Stryker**, parked: it needs the player code understood first ([roadmap](roadmap.md#phase-5-co-op-with-stryker-parked)).

## Setting up

- Clone with `--recursive`, or run `git submodule update --init`, to get `psyq-recomp/`.
- Verify your disc with `python -B tools/mksf_disc.py check game.cue` (track SHA-256 `3d954700…7e8925ab`). Keep game files and everything extracted from them outside the checkout.
- `python -B -m unittest discover tests` runs the tests here; `python -B -m unittest discover psyq-recomp/tests` runs the toolkit's (two of them compile C: they need gcc or clang, or the compiler `CC` names).
- `python -B tools/build_headless.py --exe ../psx-work/extracted/SLUS_008.24 --disc "../psx-work/Mortal Kombat - Special Forces (USA).bin" --run --trace build/trace.txt` recompiles (with the overlays, read from the disc image into `build/overlays/`), builds and runs the game headless. Without `--disc` the CD drive has no disc and the overlays are left out (`--cdf` takes an extracted `SF.CDF` for them instead); `--input FILE` scripts the pad. It needs gcc or clang (on Windows, LLVM's clang; `--cc` or `CC` picks one) and writes only under `generated/` and `build/`, which are never committed.

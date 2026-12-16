# OpenMKSF handoff, December 2026

Andrei started OpenMKSF on 15 December 2026. Read [AGENTS.md](../AGENTS.md) before contributing, and [Direction](../AGENTS.md#direction-a-port-not-an-emulation) before anything else.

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
- **The archive.** `SF.CDF`'s format is worked out and `tools/mksf_cdf.py` lists and extracts it, nested archives included ([disc-notes.md](disc-notes.md#sfcdf)).
- **The overlays.** 22 `.ovr` members; the level region at `0x80122600` and the movie overlay at `0x80127674`, with the evidence per file ([data/overlays-us.tsv](../data/overlays-us.tsv)). Part of PSY-Q (the MDEC library) lives in `movilib.ovr`.
- **The survey of the executable** ([disc-notes.md](disc-notes.md#the-executable)): no game function touches an I/O register; 159 library functions are called from game code ([data/library-boundary-us.tsv](../data/library-boundary-us.tsv)); the game uses the GTE inline in 58 functions.
- **The first run** (15 December, evening): `SLUS_008.24` recompiled to C and run headless, with every BIOS call and register access traced, from its entry point through PSY-Q's start-up to its first wait on a device: `CdInit` waiting for the CD controller to answer `CdlNop`, timed in vblanks that never come ([first-run.md](first-run.md)). `tools/build_headless.py` does the recompile, build and run in one step; `config/slus_00824.json` holds the recompiler settings and the names established so far; `src/` holds the game's native code, empty for now.
- **On GitHub, public, since 15 December 2026**: [CodaLilitari/OpenMKSF](https://github.com/CodaLilitari/OpenMKSF) and [CodaLilitari/psyq-recomp](https://github.com/CodaLilitari/psyq-recomp), pushed from the cloud workspace. Andrei's PC also has the history as Git bundles in `E:\OpenMKSF-work\git`, with the files unpacked beside them in `E:\OpenMKSF-work\OpenMKSF`; the remote file tools may not write `.git` or `.gitmodules`, so that folder is not a clone ([The copy on Andrei's PC](#the-copy-on-andreis-pc)).

## The copy on Andrei's PC

`E:\OpenMKSF-work` holds Git bundles of both repositories (`git\`) and their files unpacked (`OpenMKSF\`, with the toolkit in `OpenMKSF\psyq-recomp\`), replaced at the end of each session that changes them. To work from Git there:

- **A fresh clone** is simplest: `git clone --recursive https://github.com/CodaLilitari/OpenMKSF.git` into a new folder.
- **Or turn the unpacked folders into repositories** from the bundles, offline: in `E:\OpenMKSF-work\OpenMKSF`, `git init -b main`, `git fetch ..\git\OpenMKSF.bundle main`, `git reset --hard FETCH_HEAD`; in its `psyq-recomp` folder the same with `..\..\git\psyq-recomp.bundle`. `git remote add origin` with the GitHub address then connects each one.

## Open threads, roughly in order

1. **Past `CdInit`**: interrupts, the CD controller and the vblank in psyq-recomp ([first-run.md](first-run.md#what-this-asks-for-next)), then the GPU for `ResetGraph`.
2. **The process kernel.** Midway's scheduler at `0x800164C0` (and `0x80016538`, where it carries on after a process sleeps) switches stacks and jumps into the middle of functions. Find the sleep, create and kill functions that go with it, then give each process a host fiber and answer those functions natively (`overrides` in the config, code in `src/`).
3. **The loader.** Find the function that reads overlays from `SF.CDF` (the executable references `level1.ovr`, `movilib.ovr` and `mot_base.ovr` by name) to confirm the load addresses of the "probable" and "assumed" overlays, and how the executable chooses its calls into the level region.
4. **The baseline** (psyq-recomp's phase 3), then `SLUS_008.24` on it: movies, title screen, the Warehouse ([roadmap](roadmap.md#phase-2-the-baseline)).
5. **Names for the boundary**, starting with libetc, libcd and libgpu, in a symbol map under `symbols/` (the format OpenOutwars and OpenDemolition use).
6. **The goals** once the baseline runs: texture packs, keyboard and mouse, widescreen and resolution, save states ([roadmap](roadmap.md#phase-4-andreis-goals)).
7. **Co-op with Stryker**, parked: it needs the player code understood first ([roadmap](roadmap.md#phase-5-co-op-with-stryker-parked)).

## Setting up

- Clone with `--recursive`, or run `git submodule update --init`, to get `psyq-recomp/`.
- Verify your disc with `python -B tools/mksf_disc.py check game.cue` (track SHA-256 `3d954700…7e8925ab`). Keep game files and everything extracted from them outside the checkout.
- `python -B -m unittest discover tests` runs the tests here; `python -B -m unittest discover psyq-recomp/tests` runs the toolkit's (its `test_emit.py` needs gcc).
- `python -B tools/build_headless.py --exe ../psx-work/extracted/SLUS_008.24 --run --trace build/trace.txt` recompiles, builds and runs the game headless. It needs gcc or clang (on Windows, MSYS2's mingw-w64 gcc) and writes only under `generated/` and `build/`, which are never committed.

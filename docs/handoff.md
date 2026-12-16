# OpenMKSF handoff, December 2026

Andrei started OpenMKSF on 15 December 2026. Read [AGENTS.md](../AGENTS.md) before contributing, and [Direction](../AGENTS.md#direction-a-port-not-an-emulation) before anything else.

## Why this project

Andrei asked whether recomps existed of *Mortal Kombat Mythologies: Sub-Zero*, *Mortal Kombat: Shaolin Monks* or *Mortal Kombat: Special Forces*. *Mythologies* has MythologyKombat (PAumedes, PSXRecomp, PlayStation), *Shaolin Monks* has OpenShao (OAleex, from the Xbox version) and MKSM (lagando, from the PlayStation 2 version), and *Special Forces* had nothing: no recomp, no decompilation, no port that we could find. He took *Special Forces* and asked for the same path as OpenDemolition: the same Git and project setup, "not a glorified emulation", and a true replacement of the PlayStation libraries if nobody had built one. Nobody had, so [psyq-recomp](https://github.com/CodaLilitari/psyq-recomp) started the same day ([its prior-art survey](https://github.com/CodaLilitari/psyq-recomp/blob/main/docs/prior-art.md)).

## The approach

- **Recompile Midway's game code, replace PSY-Q natively.** The game's MIPS code (the executable and its overlays) is translated to C ahead of time. Calls into Sony's libraries land in native code: renderer, files, input, sound, saves, movies.
- **Two repositories, as OpenDemolition has.** psyq-recomp holds everything generic and is a submodule here (`.gitmodules` uses `../psyq-recomp.git`, as OpenDemolition does for katana-recomp). This repository holds what is the game's own.
- **Licence:** the OpenOutwars arrangement, as for OpenDemolition: Apache-2.0 plus the AI Attribution Addendum, with the AI collaborators credited in `NOTICE`.
- **Later:** a separate repository for a matching decompilation, so that game-derived source never lives here.

## Where things stand

- **The disc** is identified and hashed ([disc-notes.md](disc-notes.md#the-image)); `tools/mksf_disc.py check` compares an image with [data/disc-us.json](../data/disc-us.json).
- **The archive.** `SF.CDF`'s format is worked out and `tools/mksf_cdf.py` lists and extracts it, nested archives included ([disc-notes.md](disc-notes.md#sfcdf)).
- **The overlays.** 22 `.ovr` members; the level region at `0x80122600` and the movie overlay at `0x80127674`, with the evidence per file ([data/overlays-us.tsv](../data/overlays-us.tsv)). Part of PSY-Q (the MDEC library) lives in `movilib.ovr`.
- **The survey of the executable** ([disc-notes.md](disc-notes.md#the-executable)): no game function touches an I/O register; 159 library functions are called from game code ([data/library-boundary-us.tsv](../data/library-boundary-us.tsv)); the game uses the GTE inline in 58 functions.
- **Not yet on GitHub.** The first session had no GitHub credentials in the cloud workspace, the shell on Andrei's PC would not start (not enough free space on C:), and the remote file tools may not write `.git` or `.gitmodules`. So both repositories reached Andrei's PC as Git bundles in `E:\OpenMKSF-work\git`, with their files unpacked beside them in `E:\OpenMKSF-work\OpenMKSF` (see [Publishing](#publishing)).
- Nothing is recompiled yet.

## Publishing

For Coda, or whoever holds the CodaLilitari account. Each repository has one commit and no remote.

1. Turn the unpacked folders into the repositories (the files are already there; this adds the history and restores `.gitmodules`):
   - in `E:\OpenMKSF-work\OpenMKSF`: `git init -b main`, `git fetch ..\git\OpenMKSF.bundle main`, `git reset --hard FETCH_HEAD`;
   - in `E:\OpenMKSF-work\OpenMKSF\psyq-recomp`: the same with `..\..\git\psyq-recomp.bundle`.
2. Create `CodaLilitari/psyq-recomp` and `CodaLilitari/OpenMKSF` on GitHub, public and empty (no README or licence from GitHub).
3. In the toolkit folder: `git remote add origin https://github.com/CodaLilitari/psyq-recomp.git`, then `git push -u origin main`. In the game folder: the same with `OpenMKSF.git`, then `git submodule init` (it takes the toolkit's address from `.gitmodules`, relative to the new remote) and, if you like, `git submodule absorbgitdirs`.
4. Mirror both to GitLab as OpenDemolition and katana-recomp are, if wanted.

## Open threads, roughly in order

1. **Andrei: how replacements get checked.** An emulator run outside the project as the reference (Red's recommendation), or an in-repo baseline of device models as katana-recomp has ([the question](https://github.com/CodaLilitari/psyq-recomp/blob/main/docs/architecture.md#reference-behaviour-an-open-question)). No device model until he decides.
2. **Andrei: goals for this port.** OpenDemolition's are online play, HD textures and mouse and keyboard. None are set here yet.
3. **Publish** (above).
4. **The loader.** Find the function that reads overlays from `SF.CDF` (the executable references `level1.ovr`, `movilib.ovr` and `mot_base.ovr` by name) to confirm the load addresses of the "probable" and "assumed" overlays, and how the executable chooses its calls into the level region.
5. **The recompiler** (psyq-recomp phases 1 to 3), then the first headless run of `SLUS_008.24` to its first library call, with every library entry a logged stub.
6. **Names for the boundary**, starting with libetc, libcd and libgpu, in a symbol map under `symbols/` (the format OpenOutwars and OpenDemolition use).

## Setting up

- Clone with `--recursive`, or run `git submodule update --init`, to get `psyq-recomp/`.
- Verify your disc with `python -B tools/mksf_disc.py check game.cue` (track SHA-256 `3d954700…7e8925ab`). Keep game files and everything extracted from them outside the checkout.
- `python -B -m unittest discover tests` runs the tests here; `python -B -m unittest discover psyq-recomp/tests` runs the toolkit's.

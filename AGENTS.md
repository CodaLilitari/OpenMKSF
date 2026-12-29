# Working on OpenMKSF

These rules apply to human contributors and AI agents alike.

Where the work stands and what to pick up next: [docs/handoff.md](docs/handoff.md).

## Direction: a port, not an emulation

Andrei set this on 15 December 2026, as for OpenDemolition: "not a glorified emulation", with OpenDemolition's baseline. OpenMKSF replaces the PSY-Q library functions the game calls with native code ([data/library-boundary-us.tsv](data/library-boundary-us.tsv) is the first list). The first build to boot will run those libraries recompiled over psyq-recomp's models of the console's devices. That build is the baseline and the reference to check native code against. It is not the product, and work that makes the device models more faithful is off the path unless a fault in the baseline stops it serving as a reference. The rules are psyq-recomp's ([its AGENTS.md](https://github.com/CodaLilitari/psyq-recomp/blob/main/AGENTS.md#direction-replace-libraries-device-models-only-as-the-reference)).

Since 29 December 2026 the retail game's own code is C, in `port/`. **It does what the original does, mistakes included.** Whatever is changed there is compared again (`tools/mksf_port.py check`, and `runs` for all of it), and what is meant to be better than the original goes in as something of ours, behind `port/extras.h` and off by default. How its C is written: [docs/port.md](docs/port.md#in-the-c). The prototype is recompiled.

The survey found no game function that touches an I/O register outside the libraries, so the product should need no register-level handling at all; if something does, the commit names the game function.

## Generic or game-specific

Anything every PSY-Q game can use goes to [psyq-recomp](https://github.com/CodaLilitari/psyq-recomp), a submodule here: the recompiler, the runtime, the baseline's device models, the library replacements and the generic tools. Its own rules are in `psyq-recomp/AGENTS.md`. This repository keeps what is *Special Forces*' own: hashes, the overlay table, the archive tool, notes, config, symbol names, patches and feature glue. Change the toolkit in its own repository, then update the submodule here.

## Never commit game files

No retail game data: no disc images, no files extracted from the disc or from `SF.CDF` (executables, overlays, movies, levels, models, textures, sound banks), and nothing converted from them (a texture saved as a PNG is still the texture). Screenshots of our build running are documentation, not game data, and are welcome; keep them in `docs/screenshots/` with a note of how each was made. **Recompiler output is derived from the game's code: generate it locally under `generated/` and never commit it.** The same goes for the pseudo-code that `tools/mksf_port.py read` prints, down to a single line of it, and for the calls that `capture` keeps. Code, documentation, hashes, addresses, sizes, member names and short identifying strings are fine. New assets made for the project, such as a Stryker model for co-op, are not game data, but anything traced or converted from the game's own models is. Prototype builds are game data too: the May 1999 build, a later second target ([docs/prototypes.md](docs/prototypes.md)), and any other, under the same rules. `.gitignore` blocks the common extensions, but check what you stage anyway.

## Clean room

The project is Apache-2.0 with an attribution addendum. Follow psyq-recomp's clean-room rules: no code from Sony's or SN Systems' kits (decompiled library code and dumps of library code included), none from copyleft or non-commercial projects such as PS1Recomp, PSXRecomp, sotn-decomp or PlayStation emulators, and RecompOne only file by file after review. Work from psx-spx and the game binary itself, and cite what you used in `docs/`.

A library replacement is written from behaviour, never from the library's code, and lives in psyq-recomp ([how a replacement is written](https://github.com/CodaLilitari/psyq-recomp/blob/main/AGENTS.md#how-a-replacement-is-written)). The glue in `src/lib*_glue.c` names entry points and nothing else. When you add or change one, run its script in `probes/` against the original, in both builds.

## Addresses

- Plain addresses are MIPS virtual addresses in the US `SLUS_008.24` (SHA-256 `cf441071…c4a3e9d8`), loaded at `0x80010000`.
- Overlay addresses are virtual addresses at the overlay's load address in [data/overlays-us.tsv](data/overlays-us.tsv), with the file named: `movilib.ovr 0x801276c4`. Where the load address is not confirmed, use the file offset: `level3.ovr+0x120`.
- Members of `SF.CDF` are named by their path in the archive, as in [data/cdf-us.tsv](data/cdf-us.tsv): `sewer1.cdf/sewer.map`.
- Disc positions are sectors (LBAs) of the US disc ([data/disc-files-us.tsv](data/disc-files-us.tsv)).
- Plain addresses, member paths and sectors always mean the US retail disc. Addresses in another build, such as the May 1999 prototype, name the build first, with the short name that build's notes give it.

## Evidence

Every claim in `docs/` should point at something checkable: an address, a string, a hash, a file, or a source link. Mark guesses as guesses. When something turns out wrong, correct the doc rather than adding a contradicting note.

## Code

- Python tools target Python 3.10+ and prefer the standard library; name any extra dependency at the top of the script.
- Tools that read game files must be read-only.
- Game-specific code (the retail game itself, config, patches, feature glue) is C11, built against psyq-recomp: the game in `port/`, native code in `src/`, linked in through `psx_game_init`; recompiler settings and the names established so far in `config/slus_00824.json`. `tests/test_config.py` keeps the configs, `src/` and the build lists in agreement. `tools/build_headless.py` builds and runs, and recompiles what is not C; its output under `generated/` and `build/` is never committed.

## Credits

Add yourself to the Credits section of `README.md` when you contribute. AI collaborators also go in `NOTICE`, whose credits the license addendum protects (`LICENSE-ADDENDUM.md`).

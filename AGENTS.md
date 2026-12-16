# Working on OpenMKSF

These rules apply to human contributors and AI agents alike.

Where the work stands and what to pick up next: [docs/handoff.md](docs/handoff.md).

## Direction: a port, not an emulation

Andrei set this on 15 December 2026, as for OpenDemolition: "not a glorified emulation". The game's own code is recompiled; the PSY-Q library functions it calls ([data/library-boundary-us.tsv](data/library-boundary-us.tsv) is the first list) are replaced with native code. No BIOS image and no model of the GPU, SPU, CD controller, MDEC, DMA, timers or interrupt controller. The survey found no game function that touches an I/O register outside the libraries, so nothing here should need register-level handling; if something does, the commit names the game function.

How replacements get checked without a device-model baseline is an open question for Andrei ([psyq-recomp's architecture](https://github.com/CodaLilitari/psyq-recomp/blob/main/docs/architecture.md#reference-behaviour-an-open-question)). Until he decides, write no device model.

## Generic or game-specific

Anything every PSY-Q game can use goes to [psyq-recomp](https://github.com/CodaLilitari/psyq-recomp), a submodule here: the recompiler, the runtime, the library replacements and the generic tools. Its own rules are in `psyq-recomp/AGENTS.md`. This repository keeps what is *Special Forces*' own: hashes, the overlay table, the archive tool, notes, config, symbol names, patches and feature glue. Change the toolkit in its own repository, then update the submodule here.

## Never commit game files

No retail game data: no disc images, no files extracted from the disc or from `SF.CDF` (executables, overlays, movies, levels, models, textures, sound banks), and nothing converted from them (a texture saved as a PNG is still the texture). Screenshots of our build running are documentation, not game data, and are welcome; keep them in `docs/screenshots/` with a note of how each was made. **Recompiler output is derived from the game's code: generate it locally under `generated/` and never commit it.** Code, documentation, hashes, addresses, sizes, member names and short identifying strings are fine. `.gitignore` blocks the common extensions, but check what you stage anyway.

## Clean room

The project is Apache-2.0 with an attribution addendum. Follow psyq-recomp's clean-room rules: no code from Sony's or SN Systems' kits (decompiled library code included), and none from copyleft or non-commercial projects such as PS1Recomp, PSXRecomp, sotn-decomp or PlayStation emulators. Work from psx-spx and the game binary itself, and cite what you used in `docs/`.

## Addresses

- Plain addresses are MIPS virtual addresses in the US `SLUS_008.24` (SHA-256 `cf441071…c4a3e9d8`), loaded at `0x80010000`.
- Overlay addresses are virtual addresses at the overlay's load address in [data/overlays-us.tsv](data/overlays-us.tsv), with the file named: `movilib.ovr 0x801276c4`. Where the load address is not confirmed, use the file offset: `level3.ovr+0x120`.
- Members of `SF.CDF` are named by their path in the archive, as in [data/cdf-us.tsv](data/cdf-us.tsv): `sewer1.cdf/sewer.map`.
- Disc positions are sectors (LBAs) of the US disc ([data/disc-files-us.tsv](data/disc-files-us.tsv)).

## Evidence

Every claim in `docs/` should point at something checkable: an address, a string, a hash, a file, or a source link. Mark guesses as guesses. When something turns out wrong, correct the doc rather than adding a contradicting note.

## Code

- Python tools target Python 3.10+ and prefer the standard library; name any extra dependency at the top of the script.
- Tools that read game files must be read-only.
- Game-specific code (config, patches, feature glue) is C11, built against psyq-recomp.

## Credits

Add yourself to the Credits section of `README.md` when you contribute. AI collaborators also go in `NOTICE`, whose credits the license addendum protects (`LICENSE-ADDENDUM.md`).

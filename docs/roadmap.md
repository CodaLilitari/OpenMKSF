# Roadmap

The generic work happens in [psyq-recomp](https://github.com/CodaLilitari/psyq-recomp/blob/main/docs/roadmap.md); this page orders what *Special Forces* needs from it.

## Phase 0: know the disc (done, 15 December 2026)

Disc hashes, file list, the `SF.CDF` format and its tool, the overlay map, the first library survey and boundary. [disc-notes.md](disc-notes.md).

## Phase 1: the code, all of it

- The overlay loader found and every overlay's load address confirmed.
- Function lists for the executable and each overlay, with the calls between them.
- The executable and the overlays recompiled to C by psyq-recomp, compiling cleanly.

## Phase 2: first run, no device models

- Headless: `SLUS_008.24` runs from its entry point to its first library call; every boundary call is logged and answered by a stub.
- Then libetc and libapi (VSync, callbacks, events), libcd (reads from the image, `SF.CDF` members and overlays) and libgpu with the GTE: the Midway logo movie skipped or decoded, the title screen drawn.

## Phase 3: play

Controllers, sound (the `MKMSF.WMD`/`.WSD` set through libspu or libsnd), memory-card saves, the STR movies through the MDEC library in `movilib.ovr`.

## Phase 4: features

Andrei's to choose. Candidates the library boundary makes possible: higher resolution, widescreen, precise vertices, texture packs, keyboard and mouse, analog movement.

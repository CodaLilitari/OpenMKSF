# The tenth run, 16 December 2026

Picking up from the [ninth run](ninth-run.md). Two things landed: the linked libraries are named by behaviour, and the first library function runs natively — libetc's VSync, psyq-recomp's Phase 4 order's first slice. The game reaches exactly the same places; the pinned references moved a little, for a reason measured below. Pictures stay on Andrei's PC.

**Later:** the VSync described here worked on the library's own variables. It was replaced on 21 December by one that keeps its own state ([handoff](handoff.md#pick-up-here-21-december-2026)), and the references have moved since. The library names still stand.

To repeat it:

```sh
python -B tools/check_runs.py --exe ../psx-work/extracted/SLUS_008.24 --disc "../psx-work/Mortal Kombat - Special Forces (USA).bin"
```

## What changed

- **Library identification** ([disc-notes.md](disc-notes.md#the-executable), `data/libraries-us.tsv`): `psxscan.py --identify` in psyq-recomp labels 355 of 622 library functions from the registers they touch, their GTE use, the BIOS calls they make and the strings they print, then by callees and locality. VSync itself is the known mislabel: it polls GPUSTAT, so the tool files it under libgpu; it is libetc's, as the config already said. The same pass corrected SF.CDF's nested member count in `data/disc-us.json`: 1,405, not 1,387 (the older number predates the tool's own count fix; verified against a fresh extraction).
- **Native VSync** (psyq-recomp `90830eb`, pinned here): `runtime/libetc.c` implements VSync from the observed behaviour of this game's copy at `0x80081F8C` — the vblank counter at `0x800ADA30`, timer 1 read twice through the word at `0x800AC8FC` (it holds `1F801110h`), GPUSTAT through `0x800AC8F8`. Mode -1 returns the counter, 1 returns elapsed hblanks, 0 waits one vblank, n waits n. The game's own vblank handler still increments the counter; only VSync itself is native (`src/libetc_glue.c` carries the addresses as a layout). Waits hop the virtual clock from event to event (`psx_wait_event`), so interrupts land as they do inside recompiled code.

## What ran

1. **Synthetic proof in psyq-recomp**: a guest handler counts vblanks while the replacement waits on them, all four modes against hand-worked values (79 tests pass there, 5 here, on Windows and in WSL alike).
2. **The pinned runs**, rebuilt with the override: every counter is unchanged — sectors, XA, macroblocks, samples mixed, voices keyed, and the Warehouse frame at 16,000. Five values moved: the three cycle totals by at most 21 in 9 billion, the title frame at 6,000, and the Warehouse run's sound.
3. **Why those five moved.** With the override off again (a local A/B build), the old hashes reproduce exactly, so nothing else drifted. The title frame differs by one 5-bit step of green across about 7,400 pixels: a fade sitting a moment earlier. It moves monotonically with a test pad added to the native return (dimmer with none, brighter with 80 cycles), which is the mark of a fine clock read: the native call returns right after the vblank edge, the spinning guest loop returns after its exit path, and the fade follows accumulated hblank elapsed. The sound agrees sample-for-sample until about 94 seconds, then lands in different sample blocks — the same phase shift, one level down. Neither point is the hardware's own; the baseline's block costs are estimates too. The references were re-recorded with `check_runs.py --update` for this reason, and WSL (gcc) reproduces the new values exactly.

Honest edges: the library's "VSync: timeout" give-up path is not modelled (a counter that can never advance would end in the runtime's spin stop); VSync's wait helper at `0x80082104` stays recompiled and now serves only any other callers; signature sets still wait for a second surveyed PSY-Q game, and none is on hand.

## Next

- **Into the Warehouse and beyond:** real gameplay stops are the way forward now.
- More of psyq-recomp's Phase 4 order: libcd next, then libgpu and the GTE functions.

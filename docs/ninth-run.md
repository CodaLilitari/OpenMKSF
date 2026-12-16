# The ninth run, 16 December 2026

Picking up from the [eighth run](eighth-run.md). Memory cards work: with a card image in slot 1 the game's boot-time card checks succeed — `_card_info` is answered, the directory loads, and the game looks for its save file `bu00:BASLUS-00824` and finds none, as it should. With no card, everything is exactly as before (the pinned references still pass). Pictures and card images stay on Andrei's PC.

To repeat it:

```sh
python -B tools/build_headless.py --exe ../psx-work/extracted/SLUS_008.24 --disc "../psx-work/Mortal Kombat - Special Forces (USA).bin" --run --frames 16000 --input runs/warehouse-forward.txt --card slot1.mcd
```

## What changed

- **Memory cards in psyq-recomp** (`e754b3b`, pinned here): `runtime/card.c` holds a 128 KB image per slot in psx-spx's data format, and the BIOS answers through it — `_card_info` and `_card_load` on SwCARD, the sector functions on HwCARD (spec 0004h done, 2000h unformatted, 0100h timeout as before with no card), and the `bu00:`/`bu10:` file functions (create at a fixed block count, read, write, seek, delete, rename, firstfile/nextfile, format), writing each frame back to the image file as it changes. Front ends take `--card`/`--card2`; a missing image is created formatted.
- **One new root here** (`0x8009044C`): the success path calls code the analysis had never reached while cards always timed out.

## What ran

1. **Boot with a card.** InitCard, StartCard, then `_card_info` answered at the next vblank (event `f4000001,0004`); the game's libcard polling ends instead of timing out for ever. It clears the card-changed flag the hardware way (a write to sector 63), loads the directory, and opens `bu00:BASLUS-00824` for reading — no save there, correctly. The report reads "memory card slot 1: formatted, 0 files".
2. **The standard scripted run with a card** completes 16,000 frames with Jax at the Warehouse gate, and **without a card the three pinned cases still match** (`tools/check_runs.py`), so the default path is untouched.
3. The card's file layer is proven synthetically in psyq-recomp's tests (create two blocks, write, read back, list, delete, across two runs over one image; the image bytes match psx-spx's directory format).

Honest edges: the game has not yet been driven to a save point (that is past the Warehouse door), so an actual in-game save is unproven; the card is answered at the BIOS layer, not modelled on the SIO0 wire; synchronous file reads and writes copy at once rather than over frames.

## Next

- **Into the Warehouse and beyond:** real gameplay stops are the way forward now.
- psyq-recomp's native library replacements, in its roadmap's order.

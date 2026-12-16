# The third run, 15 December 2026

Later the same night as the [second run](second-run.md). psyq-recomp gained the controller port, empty memory card slots and overlays. The game got through its set-up, streamed its three opening movies and reached its game loop, where Midway's process scheduler stops it: that needs host fibers, the next piece of work.

To repeat it (the overlays are now read from your disc image too, checked against [data/overlays-us.tsv](../data/overlays-us.tsv), into `build/overlays/`, which is never committed):

```sh
python -B tools/build_headless.py --exe ../psx-work/extracted/SLUS_008.24 --disc "../psx-work/Mortal Kombat - Special Forces (USA).bin" --run --trace build/trace.txt
```

The run is deterministic: two runs give the same stop after the same 7,946,048,949 cycles.

## What psyq-recomp gained

- **The controller port** (`runtime/sio0.c`): byte transfers at the rate `JOY_BAUD` sets, the RX FIFO, `/ACK` and IRQ7, from psx-spx. A standard digital pad sits in slot 1; nothing is in slot 2.
- **Memory cards: none.** `_card_info`, `_card_load` and sector reads and writes return at once, and at the next vblank the BIOS's card handling delivers the timeout event, as it does with no card.
- **Overlays.** `recomp/psxrecomp.py --overlay NAME=FILE@BASE` recompiles each overlay into its own functions. A call into an overlay region goes to the overlay whose code is in RAM at that moment.
- **Scripted input.** `--input FILE` holds pad buttons from given frames, so runs past a title screen stay repeatable. A window build will feed the same pad state from the keyboard.

## The recompile

- The executable as before: 2,131 functions.
- **20 overlays**, 122 functions in all: `movilib.ovr` (16) at `0x80127674`, and the level overlays at `0x80122600`, from `level1.ovr` (26) down to `level8.ovr` (1). `mot_base.ovr` is data and `level22.ovr` is empty.
- The executable calls three addresses in the level region, `0x80122860`, `0x80122A80` and `0x80123C5C`, meant for whichever level overlay is loaded. Each overlay takes them as function starts only where they fit. In `level4b.ovr`, `0x80122A80` is a delay slot inside another function, so it is meant for another overlay.

## What ran

10.6 seconds on the host for 14,033 frames: 7.9 billion cycles, about 3 minutes 54 seconds of PlayStation time, with 76,193 interrupts.

1. **As in the second run**, up to the controller port.
2. **The pads.** The pad library reads slot 1 with `42h`, tries `43h` (a DualShock's configuration command, answered here like a read) and `45h` (no answer after the address byte), and keeps checking every few frames. Slot 2 never answers. 3,944 pad reads in all.
3. **Memory cards.** `InitCard` and `StartCard`, eight card events opened with handlers (`0x8009044C` to `0x800904D8`), then `_card_info(00h)` from the vblank handler. It gets the timeout event, and the game carries on without a card.
4. **More files**: `movilib.ovr` (one sector, then all 36), `level1.ovr`, `JAXWHSE1.LCD`, `PERMSFX.LSD`, `JAXWHSE1.LSD` and `attract.txd`.
5. **The movies.** The first overlay call is `0x800388F4` calling `movilib.ovr 0x801276c4`. `LEGAL.STR`, `MIDWAY.STR` and `TITLE.STR` follow, each streamed with `ReadS` at double speed with XA audio on (`Setmode C0h`). The movie code feeds the MDEC by DMA. Without an MDEC model there is no picture, and the XA audio sectors are skipped (1,224). The run read 35,064 sectors in all.
6. **`mot_base.ovr`**, sector 494, is read 21 times. Then the game sets `Setmode A0h` again, and two more reads follow, one after a seek. An open question, below.
7. **The game loop.** Main (`0x80014144`) calls Midway's scheduler (`0x800164C0`, from `0x800145B4`). It starts the game's processes. One of them sleeps, and when it comes back the scheduler jumps to its resume address: `0x80016118`, inside `0x800160C4`, right after that function's call to sleep. Recompiled code cannot jump into the middle of a function, so the run stops there:

   `stop: call to 80016118, where no function is known (from 800165b8)`, from `80016538 < 80016894 < 800160C4 < 80016538 < 80016894 < 8005B1B4 < 800164C0 < 800145B4 < 80014144 < 8007D590`.

## Midway's process kernel, as the code shows it

This is what the next step works from (addresses in `SLUS_008.24`).

- **The process list** starts at the word at `0x801044F0`. Each process is a structure:

  | Offset | Holds |
  | ---: | --- |
  | +0 | the next process |
  | +8 | flags, ANDed with the mask at `0x800B4C08` |
  | +12 | state: negative to start, 0 to resume, positive while sleeping |
  | +16 | the start or resume address |
  | +20 to +48 | `s0` to `s7` |
  | +52 | `fp` |
  | +56 | `gp` |
  | +60 | `sp` |
  | +64 | a time stamp |

  The current process is at `0x800B4C0C`, and the next one to look at is at `0x800B4C18`.
- **`0x800164C0`, the scheduler**, runs the list once per call:
  1. It pushes its caller's registers and saves `sp` at `0x800B4C28`.
  2. For each runnable process, it loads the saved registers and jumps to the process's address. A process that is starting also gets `a0` to `a3` from `s0` to `s3`, and `ra` from `s7`.
  3. At the end of the list, it restores its caller's registers and returns.
- **`0x80016894`, sleep(frames)**, is called from 120 functions in the executable (195 calls) and from 45 in the level overlays (92 calls), so a process can also sleep inside overlay code:
  1. It records the frames, its caller's return address (`0x800166CC` reads it from its own frame) and its caller's stack pointer.
  2. It saves `s0` to `s7`, `fp` and `gp` (`0x800166E4`) and keeps some timing.
  3. It goes on with the list through `0x80016538`, which is also reached from `0x80017394` and `0x800173F0`.
- **The plan:** one host fiber per process, plus native versions of `0x800164C0` and `0x80016538` that switch fibers instead of stacks. A sleeping process then resumes inside its own chain of C calls, with `sp` set to sleep's own frame so that sleep returns normally. The kernel's bookkeeping (the structures and the timing) stays guest code. The fibers are generic and belong in psyq-recomp. The overrides are this game's own and belong in `src/` and `config/slus_00824.json`.

## Open questions

- **`mot_base.ovr` read 23 times in all.** The movies leave the drive in `Setmode C0h`, which gives 2,048-byte sectors. The game's loader takes 2,060 bytes per sector (header and data) through its buffer at `0x8010F120`, so it may be failing its header check until it resets the mode (a guess). Check whether the movie code restores the mode on hardware, perhaps on a path the missing MDEC model never takes.
- **The sound files read twice** ([second run](second-run.md#what-ran)): still open.

## Input: keyboard and mouse

Andrei asked again for keyboard and mouse support, eventually. It is one of the [goals](roadmap.md#phase-4-andreis-goals), and this run puts the first hook in place. In the baseline, the pad's buttons come from `psx_pad_buttons`. Headless runs set them from a script; a window build will set them from the keyboard and gamepads. In the product, the native replacement for the pad library takes the keyboard and mouse directly, with mouse aiming as glue in the game's own code.

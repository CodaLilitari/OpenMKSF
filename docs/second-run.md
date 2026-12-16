# The second run, 15 December 2026

The same night as the [first run](first-run.md), with interrupts, virtual time and the first device models in psyq-recomp. The goal: get past `CdInit` and `ResetGraph`, and stop at the next wait. It did, and stopped on the controller port.

To repeat it with your own disc (the `.bin` with raw 2,352-byte sectors, as redump has it):

```sh
python -B tools/build_headless.py --exe ../psx-work/extracted/SLUS_008.24 --disc "../psx-work/Mortal Kombat - Special Forces (USA).bin" --run --trace build/trace.txt
```

The run is deterministic: gcc and clang builds give the same stop after the same 130,102,592 cycles.

## What psyq-recomp gained

Its [architecture, section 4](https://github.com/CodaLilitari/psyq-recomp/blob/main/docs/architecture.md#4-what-exists-15-december-2026) has the details.

- **Virtual time.** Each block of recompiled code adds its estimated cycles to a clock, and device events are scheduled on it.
- **Interrupts the BIOS's way.** The interrupt controller, then what the BIOS's exception handler does: the root counters' events, the handlers queued with `SysEnqIntRP`, the exit set with `SetCustomExitFromException`, `ReturnFromException`.
- **First models** of the timers, the GPU's registers and video timing (nothing drawn), DMA, the CD controller reading sectors from the disc image, and the SPU's registers and sound RAM (nothing played).

## The recompile

- 2,131 functions and 133,727 instructions, 79.1% of the executable's text (the first run had 2,060 and 75.7%). The analysis now also follows callbacks that code installs with a `lui`/`addiu` pair, the way the interrupt set-up at `0x8008285C` installs `0x800828B4`, and the second return of `setjmp`, where the exception exit comes back (`0x80082398`, in the interrupt set-up at `0x80082330`).
- 44 switch tables, 57 BIOS call stubs, no load delay hazards. Eleven calls to the same eight addresses in the overlay regions.
- One indirect jump is new: `0x80090C7C` jumps to `0xA000DFAC`, inside the BIOS's kernel in RAM. Library code beside the BIOS stubs installs it (`0x80090CA4`, `0x80090DA8`); it looks like a patch to the kernel (a guess). The run never went there.

## What ran

Under three seconds on the host: 130,102,592 cycles, 229 frames (3.8 seconds of PlayStation time), 1,219 interrupts (490 from the CD controller, 385 from timer 2, 190 from the vblank, 154 from DMA, by the line that raised each).

1. **PSY-Q start-up and `CdInit`.** As in the first run, then `Getstat`, `Init` and `Demute` answered by interrupt. libcd prints `CD_init:` and `addr=800addf8` and no errors this time.
2. **Graphics.** `ResetGraph` prints `ResetGraph:jtb=800b3e48,env=800b3e90`; `GPU_cw` gets its answer; the GTE set-up (presumably libgte's `_patch_gte`) reads the C0 table (`GetC0Table`, `FlushCache`); two ordering tables are cleared by DMA (4,128 and 768 entries); the GPU gets its first commands by DMA, a linked list of 13 words.
3. **Sound set-up**, presumably libspu's by its register writes: all voices keyed off, the transfer mode set, the reverb cleared, an event for SPU transfers opened. Then timer 2's event is opened with a handler in the libraries at `0x80092370`. Timer 2 counts to `87A2h` at the system clock over eight, about 122 times a second; the handler ran 385 times (a sound driver's tick, perhaps; a guess).
4. **The disc.** A file search (presumably libcd's `CdSearchFile`) reads the volume descriptor (sector 16), the path table (18) and the root directory (22) and finds `SF.CDF;1`. Ten reads in all, every one at double speed; the drive model read 561 sectors, and 414 of them went to RAM by DMA:

   | First sector | Sectors | What |
   | ---: | ---: | --- |
   | 16, 18, 22 | 1 each | ISO 9660 volume descriptor, path table, root directory |
   | 355 | 5 | `SF.CDF`'s table, its first sectors |
   | 10,627 | 15 | `loadscrn.rgb`, the archive's last member ([below](#the-loading-picture)) |
   | 359 | 6, twice | `MKMSF.WMD` |
   | 365 | 129, twice | `MKMSF.WSD` |
   | 2,393 | 121 | `PERMSFX.LCD` |

   The sound files are each read twice in a row, the same sectors both times; whether that is the game's loader or a fault in the model is not known yet. The other 147 sectors came after reads the game ended without `Pause`: the drive keeps reading until its next command, and the game lets those sectors go.
5. **The screen.** Between the archive's table and the sound files, the GPU gets the same 180×80 image twice (the `loading...` picture, [below](#the-loading-picture)), from RAM at `0x8014F1AC`, at (166, 80) and (166, 336) in VRAM: the middle of a 512×240 screen at the top of VRAM and of a second one 256 lines below it. `GP1(08h)` then sets that display mode, 512×240, and `GP1(03h)` switches the display on.
6. **Sound RAM.** After `PERMSFX.LCD`, 150 DMA transfers move 246,912 bytes into sound RAM: the size of `PERMSFX.LCD` less 320 bytes, so presumably its samples after a header (a guess).
7. **The controller port.** The game's `0x8006F178` calls the library function `0x8007DCA8`. Its first call, `0x8007DF38`, sets the port up (`JOY_CTRL`, then `JOY_MODE` `000Dh` and `JOY_BAUD` `0088h`: the usual 250 kHz link, by psx-spx). Its second, `0x8007E26C`, leads through `0x8007F15C` to `0x8007E334`, which reads `JOY_DATA` once and waits for `JOY_STAT` bit 0, transmit ready. Nothing models the port, so `JOY_STAT` reads 0, and after two million identical reads the runner stops.

The call chain at the stop, innermost first: `8007E334 < 8007F15C < 8007E26C < 8007DCA8 < 8006F178 < 80070724 < 80018A60 < 80014144 < 8007D590`.

**So the next device the game waits on is the controller and memory-card port**, while it sets up its pads.

## The loading picture

The game's `0x80014288`, called from main (`0x80014144`), puts it on screen:

- it looks `loadscrn.rgb` up in `sf.cdf` by name (`0x80021E6C` gives its size, 28,800 bytes), takes a buffer from the game's allocator (`0x80019E2C`) and reads the member into it (`0x80021C34`): the 15 sectors from 10,627;
- it swaps the two bytes of every 16-bit pixel, which the file stores the other way round;
- it uploads the picture twice through libgpu (`0x8008A8B4`), at the rectangle kept at `0x800B43E0` (x 166, y 80, 180 by 80) and 256 lines lower: the middle of both 512×240 screens;
- it sets the drawing and display environments, waits for a vblank, switches the display on (`0x8008A570` with 1) and gives the buffer back (`0x80019FDC`).

The picture is the word `loading...` in white and light grey (`FFFFh`, `FBDEh`) on black (`8000h`, the mask bit set). A breakpoint on the GPU transfer (gdb on the headless runner) confirmed that the GPU receives the member's bytes with each pair swapped. Once the GPU model keeps VRAM and shows the display area, it is the first thing the baseline will show.

**Our archive tool had missed this member.** `tools/mksf_cdf.py` read the count in `SF.CDF`'s first record as including that record, and so dropped the last member of every archive, 18 in all. The game's own reader settled it: the count is the number of members. The tool, its tests and [data/cdf-us.tsv](../data/cdf-us.tsv) (now 1,405 members) are corrected, and so are the [disc notes](disc-notes.md#sfcdf).

## BIOS calls

`InitHeap`, `malloc`, `std_out_puts`, `printf`, `SaveState`, `SetCustomExitFromException`, `ChangeClearPad`, `ChangeClearRCnt`, `CdRemove`, `GPU_cw`, `GetC0Table`, `GetB0Table`, `FlushCache`, `srand`, `OpenEvent`, `EnableEvent`, `TestEvent`, `DeliverEvent`, `ReturnFromException`, `SysEnqIntRP`, `SysDeqIntRP`, `InitCard`, `StartCard`, `_bu_init`, the string functions and `memcpy`, `bzero`; `build/report.txt` counts each. `InitCard`, `StartCard` and `_bu_init` are answered but do nothing yet: the BIOS's memory-card handling is not there.

## What this asks for next

In psyq-recomp, in this order:

1. **The controller port**: a digital pad on port 1 that answers the pad protocol, with the `/ACK` interrupt; nothing on port 2 and no memory cards for now.
2. **The GTE commands**, for the game's first 3D work: its own code has 1,764 GTE instructions.
3. **Host fibers for Midway's process kernel** at `0x800164C0`, as soon as the game starts its processes.
4. **The GPU's drawing**, starting with VRAM and the display area, so a headless run can write frames: the loading picture is the first test.

Here: why the sound files are read twice; and the archive reader the loading picture goes through (`0x80021F04`, given `sf.cdf` first, then `0x80021E6C` and `0x80021C34`) is the lead for the loader thread in the [handoff](handoff.md#open-threads-roughly-in-order).

The controller port, empty memory card slots and the overlays came the same night: [third-run.md](third-run.md).

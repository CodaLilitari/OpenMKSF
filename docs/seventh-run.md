# The seventh run, 16 December 2026

Picking up from the [sixth run](sixth-run.md). The movies play: the MDEC exists in psyq-recomp, and a byte-wide write to the DMA interrupt register that the old model mishandled turned out to be what kept every frame from ever being presented. The timeline moved with working movies, so the input scripts in `runs/` were retimed. As before, the pictures stay on Andrei's PC; this note has the numbers.

To repeat it:

```sh
python -B tools/build_headless.py --exe ../psx-work/extracted/SLUS_008.24 --disc "../psx-work/Mortal Kombat - Special Forces (USA).bin" --run --frames 1200 --frame frame-1200.ppm
```

Two runs of that give a byte-identical frame (a close-up from the comic-panel intro) and the same report: 679,437,305 cycles, 59,400 macroblocks decoded from 1,910,828 words in to 11,404,800 words out, 2,936 sectors read.

## What changed

- **The MDEC in psyq-recomp** (`fb7f4d5`): the three commands, run-length decode with dequantizing (the Huffman half stays on the guest CPU, as on hardware), the matrix IDCT over the scale table from psx-spx, YUV to RGB, output at 4, 8, 15 or 24 bit, fed and drained by DMA0 and DMA1. Colored macroblocks come out in raster order, which is the RAM layout the hardware DMA1 scatter produces.
- **Byte and halfword accesses to the DMA registers** (`16a9667`, pinned here). This was the real movie fault, and it predates the MDEC: with no decoder at all the movies had already never presented a frame. The game's stream callback enables the CD channel's DMA interrupt *only for a frame's last sector*, by writing DICR's third byte; that interrupt's callback is what marks the frame ready. The old DMA model treated a byte write as a word write (and a byte read as the low byte), so the enable landed in bits 0-7 instead of 16-23, the interrupt never came, the first assembled frame sat in the ring forever, and the player eventually fed the MDEC an untouched buffer (`F7FFFFFFh` as a would-be command) and timed out in `MDEC_in_sync`. How it was found: the 225 MB trace to the first timeouts, the library disassembly it led to (the frame-end function is the DMA channel-3 callback), and a RAM dump showing the first frame assembled correctly with its ready flag never cleared.

## What ran

1. **The intro movies decode.** At frame 1,200 the picture is a coherent movie frame; the comic-panel intro, the logo, and the title follow, with the title screen up by frame 6,000 (it was 18,000 when the movies were black). No more `MDEC_in_sync timeout` lines. Sound is still missing: XA sectors are skipped (128 by frame 1,200) and there is no SPU voice model.
2. **The attract loop keeps its new pace:** demo play by frame 8,000, title again by 14,000.
3. **The start script works at the new times.** `runs/title-to-warehouse.txt` now presses at 6,200 and 6,400; Jax stands in the Warehouse by frame 14,000 (a real start, `exp 0 / 253`), and `runs/warehouse-forward.txt` walks him to the gate by 16,000.

## Next

- **XA and the SPU's voices and mixer**, so the movies and game have sound.
- **The overlay loader**, still to be followed to confirm the "probable" and "assumed" addresses ([handoff](handoff.md)).
- Then the pinned scripted runs, and a window.

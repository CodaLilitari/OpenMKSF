# The eighth run, 16 December 2026

Picking up from the [seventh run](seventh-run.md). The game has sound: the SPU's voices and mixer, XA-ADPCM into it, and its reverb exist in psyq-recomp, all from psx-spx. The picture is unchanged. As before, the pictures and now the sound stay on Andrei's PC; this note has the numbers.

To repeat it ([build_headless.py](../tools/build_headless.py) gained `--sound`, mirroring `--frame`):

```sh
python -B tools/build_headless.py --exe ../psx-work/extracted/SLUS_008.24 --disc "../psx-work/Mortal Kombat - Special Forces (USA).bin" --run --frames 16000 --input runs/warehouse-forward.txt --frame frame-16000.ppm --sound run.wav
```

## What changed

- **The SPU's voices and mixer in psyq-recomp** (`f5e051b`): SPU-ADPCM blocks with loop and end handling through `ENDX`, pitch through psx-spx's 4-point gaussian table with pitch modulation, ADSR and sweep volumes through the one envelope operation, the noise generator, the capture buffers, the IRQ address and IRQ9, and a mixer that hands 44.1 kHz stereo to `psx_spu_sink` (`headless --sound FILE.wav`). Samples are made in blocks of 32 on a scheduled event, one sample exactly 768 cycles.
- **XA-ADPCM from the CD controller to the SPU** (`b83db1b`): XA audio sectors are decoded as they stream and passed to the SPU as CD input (the emphasis bit is ignored; the SPU resamples to 44.1 kHz with a linear resampler, not the hardware's 25-point zigzag filter). That is the movies' sound.
- **SPU reverb** (`de0d63b`, pinned here): the book's formula at 22050 Hz over the ESA work area, with its 39-tap FIR resampling in and out. The vIIR -8000h negation bug is not modelled.

## What ran

1. **The standard scripted run, with sound throughout.** Over 16,000 frames (9,059,774,537 cycles): 16,705 sectors read, 444 XA audio sectors played, 362,400 macroblocks decoded, 11,796,576 samples mixed and 2,236 voices keyed on. The WAV holds exactly the mixed count: 267.5 seconds, nonzero nearly everywhere, with peaks between 9,000 and 22,000 in every 20-second window and nothing at full scale.
2. **The picture is where the seventh run left it:** title, demo, and Jax walking to the Warehouse gate on `runs/warehouse-forward.txt`, `exp 0 / 253` at frame 16,000.

Honest edges: the sound has been counted and measured, not listened to or compared against hardware; CD-DA (`Play`) is still not played, and the mixer conventions (where the CD and reverb paths meet the main volume, linear CD resampling) are the model's, documented in psyq-recomp's `spu.c`.

## Next

- **The overlay loader**, still to be followed to confirm the "probable" and "assumed" addresses ([handoff](handoff.md)).
- Then the pinned scripted runs, and a window.

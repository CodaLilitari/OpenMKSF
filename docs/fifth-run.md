# The fifth run, 16 December 2026

Picking up from the [fourth run](fourth-run.md). psyq-recomp gained the GTE commands and a GPU that draws, and the game runs: past its opening movies to its title screen, and with scripted buttons into the Warehouse. The pictures themselves stay on Andrei's PC with the other game material; this note has the numbers.

To repeat it:

```sh
python -B tools/build_headless.py --exe ../psx-work/extracted/SLUS_008.24 --disc "../psx-work/Mortal Kombat - Special Forces (USA).bin" --run --frames 20000 --frame frame-20000.ppm
```

Two runs of that give the same report and a byte-identical frame: 11,324,730,495 cycles, 20,000 frames, 104,906 interrupts, 46,092 sectors read. The stop is ours, not the game's: the frame budget runs out inside the frame function at `0x800145B4`.

## What changed

- **The GTE commands in psyq-recomp** (`5fef5d1`), from psx-spx's GTE chapter, `MVMVA` first because the game asked for it first. The fourth run's stop is gone, and with it the question it left open: processes do now resume from sleep, many times a frame.
- **Video memory and drawing in psyq-recomp** (`b7e4523`, `62874bf`): VRAM with its transfers and quick fill, then a CPU renderer for the primitives, and `--frame` in the headless runner writes the display area as a PPM when a run ends. `tools/build_headless.py` passes `--frame` through.
- **Seven function starts the analysis missed**, added to `roots` in [config/slus_00824.json](../config/slus_00824.json) with a note each. `level1.ovr` calls six of them directly (`jal`); `0x8006C8C0` is reached by a register jump from `0x8001A874`, where the run stopped with only the GTE in. They are ordinary code the static pass did not reach, not new behaviour.

## What ran

1. **The opening movies stream as before** (no picture or sound: still no MDEC or sound model). The frame at 14,000 is black; by 16,000 the game shows its `loading...` picture, 512 by 240, with `demo mode` under it.
2. **The title screen is up by frame 18,000**: the green *special forces* logo over its grid, `start game` and `Options` under it.
3. **Left alone, the demo plays.** At frame 20,000 Jax is on a Warehouse floor under the HUD (lives times 2, `exp 0 / 253`), with `demo mode` at the bottom. The 20,000-frame report counts 741,029 polygons, 7,670 lines and 2,668 fills drawn, 342,742 words sent to VRAM.
4. **Scripted buttons start the game.** With `--input` pressing `start` at frame 18,100 and `cross` at 18,300, the run is in the Warehouse by frame 26,000 — and stops there in a way of its own: the pause menu is open (`continue mission`, `abort mission`) under the words `controller disconnected`. Extra `start` presses change the picture (a plain pause, no disconnected line), so the game is deciding our pad has gone away. That is a pad-model question, and it is next.

The report's other lines say what the game asked for on the way: 1,224 XA audio sectors skipped, the MDEC registers written 18 times from the movie library's area, and SPU voices keyed on and off throughout. None of those have models behind them yet, and the game did not stop for any of them.

## Next

- **The pad.** psyq-recomp's pad answers `43h` like a read and nothing for the other DualShock configuration commands; that was recorded as a guess. Find out which commands this game sends once a mission starts, and give the pad the configuration protocol from psx-spx if that is what it wants.
- **The MDEC**, so the movies have pictures; **XA and the SPU's voices**, so they and the game have sound.
- **The overlay loader**, still to be followed to confirm the "probable" and "assumed" addresses ([handoff](handoff.md)).
- Then the pinned scripted runs: the 20,000-frame run above is the natural first one.

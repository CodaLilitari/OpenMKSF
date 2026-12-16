# The sixth run, 16 December 2026

Picking up from the [fifth run](fifth-run.md), which ended paused in the Warehouse under `controller disconnected`. The pad was the fault, and the fix is in psyq-recomp. Jax now stands in the Warehouse and walks forward on scripted buttons. As before, the pictures stay on Andrei's PC; this note has the numbers.

To repeat it:

```sh
python -B tools/build_headless.py --exe ../psx-work/extracted/SLUS_008.24 --disc "../psx-work/Mortal Kombat - Special Forces (USA).bin" --run --frames 26000 --input runs/title-to-warehouse.txt --frame frame-26000.ppm
```

## What the game was asking for

psyq-recomp's report first learned to count pad selections by command (`2b7198e`), because a full register trace was too much to read. The fifth run's numbers were plain: by frame 26,000 the game had sent `42h` 3,677 times, `43h` 3,677 times, and `45h` 18,383 times — and every unanswered selection on slot 1 was a `45h`, which our digital pad did not answer after the address. Without its type answer, the game's pad library kept retrying, and the mission code eventually decided no controller was there.

## What changed

- **An analog pad in psyq-recomp** (`4b86772`), pinned here. Slot 1 now holds the SCPH-1200 form from psx-spx (its "Controllers - Configuration Commands" and "Vibration/Rumble Control" chapters): digital until `44h` turns the analog LED on, config mode under `43h` (ID 5AF3h, nine bytes), `45h` to `48h` and `4Ch` answered with the analog pad's constants, the `4Dh` rumble byte mapping kept (there are no motors to drive), and the config watchdog resetting the pad to digital after about a second of silence. The sticks sit centred; there are no host sticks yet. A new test in psyq-recomp walks the whole sequence; 69 tests pass there, 5 here.
- **The library now configures the pad once and reads it.** The same 26,000-frame run counts `42h` 25,721 times — a read a frame — with the configuration commands sent once each (`43h` four times, `45h`, `46h` and `47h` twice, `4Ch` three times, `4Dh`). Eleven selections go unanswered, all before the configuration settles.

## What ran

1. **The Warehouse, unpaused.** With `runs/title-to-warehouse.txt`, the frame at 26,000 shows Jax standing in the Warehouse lift under the HUD. No pause menu, no disconnected line.
2. **Movement.** Holding `up` from frame 26,500 for 900 frames (`runs/warehouse-forward.txt`) walks him forward to the gate by frame 28,000.
3. **The no-input run is deterministic again on the new pad.** Two runs to 20,000 frames give a byte-identical frame and the same report: 11,324,730,497 cycles, 104,879 interrupts, 733,204 polygons drawn, 46,161 sectors read. The counts differ a little from the fifth run's, because the demo's timing shifts when the pad answers differently.

## Next

- **The MDEC**, so the movies have pictures (the movie library writes its registers 18 times a run, to nothing).
- **XA and the SPU's voices and mixer**, so the game has sound; voices are keyed on and off throughout these runs.
- **The overlay loader**, still to be followed to confirm the "probable" and "assumed" addresses ([handoff](handoff.md)).
- Then the pinned scripted runs, and a window.

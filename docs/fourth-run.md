# The fourth run, 16 December 2026

The next day, by Muse Code, picking up from the [third run](third-run.md). psyq-recomp gained host fibers, and this repository gained the native process scheduler the third run's plan called for. The game gets past Midway's scheduler and stops at the first GTE command, which is the next piece of work in psyq-recomp. Before any of that, the second and third runs were rebuilt and run on Windows: every counter matched Linux exactly, so this run's differences are the scheduler's, not the host's.

To repeat it:

```sh
python -B tools/build_headless.py --exe ../psx-work/extracted/SLUS_008.24 --disc "../psx-work/Mortal Kombat - Special Forces (USA).bin" --run --trace build/trace.txt
```

The run is deterministic: two runs give the same stop after the same 7,946,049,892 cycles, 943 cycles past the third run's stop, in the same frame (the 14,033rd) and with the same 76,193 interrupts, the same 35,064 sectors read and the same GPU and controller counters.

## What changed

- **Host fibers in psyq-recomp** (`runtime/fiber.c`): one host stack per guest thread, ucontext on Linux and macOS, Windows fibers on Windows. A stop raised on a fiber does not `longjmp` across stacks: it records the stop, switches to the main fiber, and leaves the run from there.
- **The native scheduler here** (`src/process_kernel.c`, named under `overrides` in [config/slus_00824.json](../config/slus_00824.json)): the dispatcher's loop stays the guest's — list order, the flags mask at `0x800B4C08`, negative state to start, positive state sleeping, zero to resume, the continuation word at `0x800B4C18`, the time stamps — but each process runs on its own fiber instead of being jumped into. Sleep (`0x80016894`) and everything around it stays guest code. Resuming puts the stack pointer back where the process yielded, so sleep returns to its caller through its own epilogue.
- **How processes are created and killed** (open after the third run, now read): create is `0x80016CBC` — it takes an id, an entry, a stack size in words and arguments (into the `s0`–`s3` slots), sets the state to −1 and `s7` to `0x800173F0`, the process exit function, which is where a process's return goes. The per-frame tick is `0x80017464`: every process the mask passes has its state counted down toward zero, a start included. Killing is `0x80016B5C` (unlink, then back to the pool for the three fixed sizes or freed); the two exits (`0x80017394`, `0x800173F0`) dispose of the current process and go through the carry-on entry, and `0x8001699C` kills by id, current process excepted. A structure handed out again shows −1, which is how the native side knows to give it a fresh fiber; a process no longer in the list after a switch was killed, and its fiber is destroyed.
- One compiled-code wrinkle: a process function returning is a C `return`, not a jump to its `ra`, so the saved `s7` exit (`0x800173F0`) would never run. A process's fiber therefore calls that exit itself when the entry returns, and the process is disposed of by guest code as on hardware.

## What ran

As far as the third run went, and then:

1. **The game loop's scheduler runs a process.** Of the processes waiting, the first to become runnable is the one at `0x8014F1AC` (id 96, entry `0x8005B1B4`). In the trace: it starts, does its table search, calls `0x8002203C` and sleeps for 4 (at `0x8005B224`). Its state ticks down in later passes.
2. **The frame's own graphics setup reaches geometry.** With the scheduler returning to the frame function (`0x800145B4`) instead of stopping inside it, the frame goes on to clear its ordering tables and call `0x8001A8CC`, which sets up a matrix through the function at `0x8008782C`. That function loads the GTE's control registers and issues the run's first GTE command:

   `stop: not written yet at 800878e8: GTE command MVMVA (041e012) in function 8008782c: GTE commands are not written yet`

No process has resumed from sleep yet when the run stops — the first sleep is still counting down — so the resume half of the scheduler first gets exercised once GTE commands exist. The taking-turns and stop-inside-a-fiber behaviour is covered by psyq-recomp's runtime tests in the meantime.

## Next

- **GTE commands** in psyq-recomp, from psx-spx's GTE chapter, `MVMVA` first because the game asks for it first. The game's own code has 1,764 GTE instructions, and libgte's functions are behind this one.
- Then, as the game asks: the GPU's drawing (the `loading...` picture is the first frame to check), the MDEC and sound, and the overlay loader followed to confirm the "probable" and "assumed" addresses ([handoff](handoff.md)).

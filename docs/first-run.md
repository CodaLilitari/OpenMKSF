# The first run, 15 December 2026

`SLUS_008.24` recompiled to C by psyq-recomp and run headless, with no device models and no interrupts, from its entry point until it waited on a device. The goal Andrei set for the evening: get that far, with every BIOS call and register access logged. The figures here are those of that run; the [second run](second-run.md), later the same night, found more code and got further.

To repeat it with your own disc:

```sh
python -B tools/build_headless.py --exe ../psx-work/extracted/SLUS_008.24 --run --trace build/trace.txt
```

`build/report.txt` gets the stop, the registers, the BIOS calls and every I/O register touched; `build/trace.txt` gets every BIOS call and register access in order, with repeating blocks counted rather than written out.

## The recompile

- 2,060 functions and 128,066 instructions; 43 switch tables, all bounded by their `sltiu`; 57 BIOS call stubs; no load delay hazards (nowhere does the instruction after a load read the loaded register).
- Four indirect jumps have no table. Two are Midway's process kernel at `0x800164C0`, which restores a process's registers and stack and jumps to where it last slept, in the middle of a function. Two are `jr t1` through function pointers kept in variables (`0x8008E50C`, `0x8008E520`). Calls through pointers resolve at run time.
- Eight call targets lie outside the executable, in the two overlay regions ([disc-notes.md](disc-notes.md#the-executable)).
- About 11 MB of C in 19 files, built in under 20 seconds at `-O1` on two cores.

## What ran

Under a tenth of a second, 180,882 backward branches:

1. **PSY-Q start-up** (`0x8007D590`): clears the BSS (`0x800B4B78` to `0x80122600`), sets the stack, `InitHeap(0x80122604, 0xD5A00)`, then calls `0x80014144` (main, by position). Its first call, the game's `0x80019AF0`, `malloc`s 4 bytes.
2. **CdInit** (`0x80082C4C`, through the game's `0x80014AD4`). libcd's `CD_init` (`0x80084674`) prints `CD_init:` and `addr=800addf8`, then the interrupt set-up runs: `I_MASK` cleared, `I_STAT` acknowledged, `DPCR` set to `0x33333333`, `SaveState` and `SetCustomExitFromException` (the exit for the interrupt handler), timer 1 set to count hblanks (`T1_MODE` `0x100`), `ChangeClearPad(0)`, `ChangeClearRCnt(3, 0)`, `DICR` cleared, `CdRemove`, `ExitCriticalSection`. `I_MASK` ends at `0x0D`: the vblank, CD-ROM and DMA interrupts are enabled.
3. **The CD controller reset**: index 1 and a read of the interrupt flags, index 0 and the request register cleared, `COM_DELAY` set to `0x1325`, two `VSync` calls, then command `0x01` (`CdlNop`, which reads the drive's status) written to `CD_1`.
4. **The wait.** libcd's `CD_cw` (`0x80083FD0`) waits for the drive's answer. The answer arrives by interrupt (INT3); `CD_cw` polls a flag at `0x800ADDF4` that, by the code's structure, the CD interrupt handler sets. Its timeout is `VSync(-1)` + 960 vblanks, or 0x3C0000 passes of its loop; the vblank count also comes from an interrupt. With no CD controller and no interrupts, nothing ever arrives. The runner stopped after 200,000 identical reads of `GPUSTAT` and timer 1's counter, which is what `VSync(-1)` (`0x80081F8C`) reads on each pass.

The call chain at the stop, innermost first: `80081F8C < 80083FD0 < 80084674 < 80082CDC < 80082C4C < 80014AD4 < 80014144 < 8007D590`.

**So the first device the game waits on is the CD controller**, with the vblank interrupt (timer 1, `GPUSTAT`, the interrupt controller) close behind.

## Past the first wait

With `--waits 1000` the run goes on. libcd's own timeouts fire: `CD timeout:` and `CD_cw:(CdlNop) Sync=NoIntr, Ready=NoIntr`, then the same for `CdlReset` (`0x0A`), five times over, then `CdInit: Init failed`. The game carries on to its graphics set-up (`0x80014AF4`), libgpu's `ResetGraph` (`0x8008A28C`) prints `ResetGraph:jtb=800b3e48,env=800b3e90`, and the BIOS's `GPU_cw` waits for `GPUSTAT` bit 26, the GPU ready for a command. That run takes about 47 seconds, almost all of it in the timeout loops.

The libraries' own messages name the commands correctly and count their retries as libcd should, which is a first sign that the recompiled code behaves.

## BIOS calls up to the first wait

`InitHeap`, `malloc`, `std_out_puts`, `printf`, `SaveState`, `SetCustomExitFromException`, `ChangeClearPad`, `ChangeClearRCnt`, `CdRemove`, and `SYSCALL` `ExitCriticalSection`. Past it, `GPU_cw`. All are answered natively by psyq-recomp's `runtime/bios.c`.

## What this asks for next

In psyq-recomp, in this order:

1. **Interrupts**: the interrupt controller, the BIOS exception dispatch through the chains `SysEnqIntRP` builds, and the exit `SetCustomExitFromException` names.
2. **The CD controller** (commands, responses, INT3 and INT2, reads from the user's image) **and the vblank** (timer 1 counting hblanks, `GPUSTAT`, the vblank interrupt), so that `CdInit` succeeds.
3. **The GPU**, for `ResetGraph` and everything after it.

Before the game's own code gets far, its **process kernel** at `0x800164C0` needs host fibers (psyq-recomp's architecture, section 1), and its first GTE command needs psyq-recomp's GTE commands.

Interrupts, the CD controller and the vblank came the same night: [second-run.md](second-run.md).

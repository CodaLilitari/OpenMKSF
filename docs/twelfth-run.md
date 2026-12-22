# The twelfth run, 16 December 2026

Picking up from the [eleventh run](eleventh-run.md). No new ground in the Warehouse this time: libcd's three completion waits are native, joining the position conversions and CdMix that landed in small commits since the eleventh run. The game reaches the same places — same sectors read, same XA, same macroblocks, same samples and voices in all three pinned cases — and the pinned references are re-recorded for a measured timing shift, as they were for VSync in the [tenth run](tenth-run.md). What proves the shift is only timing is written down below, because the proof mattered more than the code.

**Later:** the waits described here followed the library's code, down to its cycle counts. They are gone: since 17 December the game's libcd calls land in `runtime/libcd_direct.c`, and the leftover code was taken out on 21 December ([handoff](handoff.md#pick-up-here-21-december-2026)). The method of the comparison below still stands.

## What changed

- **psyq-recomp `4e277d2`, `c86c1a9`, `4847995`** (pinned here): `runtime/libcd.c` grows `psx_libcd_sync`, `psx_libcd_ready` and `psx_libcd_datasync` over a game-supplied layout, with a synthetic test. The waits work on the state the game's own CD interrupt handler maintains: result-code bytes, three 8-byte response blocks, and a deadline block (960 vblanks, an iteration counter, the caller's name). While interrupts are not delivering, they poll the controller through the game's own poll (`0x8008352C`) and call the registered callbacks themselves through `psx_call`; a timeout runs the game's interrupt clear (`0x80084464`) and answers -1. The timeout's printed message is not modelled, as with VSync.
- **Here**: `src/libcd_glue.c` names this game's layout from the addresses the guest bodies use (codes at `0x800ADDF4`, responses at `0x80119B40`, deadline at `0x80119B58`, callback words at `0x800ADB18`/`0x800ADB1C`), and the config overrides `0x80083A88`, `0x80083D08` and `0x80084854`. The three helpers the native waits call into (`0x800822F0`, `0x8008352C`, `0x80084464`) are added as `roots` so they stay emitted, and named in `known`.

The waits charge what the guest bodies charged on the path taken — the emitted block sums for entry, each pass, dispatch, the result copy and the epilogue, read off a baseline regeneration — and they run due events where the guest's backward branches do, so a waiting pass here is the guest's pass. What cannot be made identical is where inside a pass the block boundaries fall: the guest's checks sit at its own branch points, and the reported cycle count at a frame budget includes where the budget stop notices. The totals therefore agree to within a pass, not to the cycle.

## The re-pin, and its evidence

`tools/check_runs.py --update` moved exactly five values: the three cycle counts (-16, +7 and +24 in hundreds of millions), the title frame hash, and the warehouse sound hash. Before accepting that, the two builds were compared directly (binaries, frames, sound and RAM dumps kept on Andrei's PC):

- The baseline with the overrides off passes the old references exactly, so the comparison is against the real baseline, not a memory of it.
- Every report counter is unchanged in all three cases. The movie frame at 1,200 and the Warehouse frame at 16,000 are byte-identical; Jax ends in exactly the same state.
- Bisecting the frame budget puts the first cycle difference at frame 526. RAM dumps there differ in two live counters, each off by one tick, plus stack and saved-context residue (the baseline's copy of CD_sync spills registers; the native one does not).
- The Warehouse sound is sample-identical for the first 4,986,717 of its 11,796,576 frames. After that the mixes differ without a constant shift — gameplay sounds landing a tick apart — while the totals (samples mixed, voices keyed) stay equal.
- The title frame at 6,000 is the same screen with its animated region at a different phase (mean channel difference 0.58 of 255); the RAM diff there is animation-state bytes at a different phase, nothing structural.

One honest edge: during the frame-scan for this comparison, several headless runs did not exit after writing their outputs and had to be stopped by hand. That is pre-existing harness behaviour, not something the waits introduced, and it is recorded here rather than chased now.

## Next

- **libcd's send path**: CD_cw (`0x80083FD0`) and the three CdControl forms (`0x80082F48`, `0x80083084`, `0x800831B8`), whose state words the previous commit recorded.
- **The Warehouse exit**, then on toward a proven in-game save ([eleventh run](eleventh-run.md)).

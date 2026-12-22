# The eleventh run, 16 December 2026

Picking up from the [tenth run](tenth-run.md). Jax fights for the first time and wins: south out of the lift pen, west along the wall, two thugs ambush him in the corner, and a scripted rotation of the four attack buttons puts both down (exp 186 of 253). The whole first area is now mapped in the game's own coordinates, because psyq-recomp's headless runner learned to dump RAM and to log words per frame. The way on from the area is *not* found yet; what was tried and ruled out is listed, so nobody repeats it. Pictures and RAM dumps stay on Andrei's PC.

**Later:** the way out is an alley north of the ambush corner, beside the side room. The [thirteenth run](thirteenth-run.md#the-way-out-of-the-warehouse) follows it to the first checkpoint.

To repeat it:

```sh
python -B tools/build_headless.py --exe ../psx-work/extracted/SLUS_008.24 --disc "../psx-work/Mortal Kombat - Special Forces (USA).bin" --run --frames 26800 --input runs/warehouse-fight.txt --watch watch.log:0x8013e644,0x8013e64c
```

## What changed

- **Two headless tools in psyq-recomp** (`405cc33`, `1400c94`, pinned here): `--ram FILE` writes the 2 MB of guest RAM when a run ends, and `--watch FILE:ADDR[,ADDR...]` logs RAM words every frame. Diffing dumps found Jax's position (words at `0x8013E644` and `0x8013E64C`, 20.12 fixed point; a height word sits between them at `0x8013E648`) and the experience word at `0x800B543C` (its neighbour `0x800B5430` holds the 253 cap). Movement is camera-relative and cameras change per area, which is why "up" in the south corridor slides Jax east into a crate; with the watch log, navigation is by coordinates instead of by feel.
- **The controls, read from the game itself**: its options menu names them — cross low punch, square high punch, triangle high kick, circle low kick, L1 look, L2 pull weapon, R1 block, R2 turbo. Select opens a menu with items/weapons, kombos/experience and messages. Level 1, kombo level 0, next level at 253 exp, and "no known kombos": kombos are learned by levelling.
- **The level's own words** (from `level1.ovr`'s text table, read locally): the mission line, then FIRE ALARM, SECURITY ACCESS DENIED/GRANTED, OPEN BOSS DOOR, FIRE ESCAPE CLOSED, HIT POWER SWITCH, USE KEY, DOOR LOCKED, OPEN DOOR, NO ELEV POWER, NEED KEY CARD. The Warehouse is five sub-maps (`wse1a` to `wse4`); this run covers the first.

## The map, in game units

P grows north, Q grows west. Spawn (-8508, -1642). The lift pen's fence stops Jax at P -8140; its south gap is at Q about -1642. The south wall is P -9773, from Q -2746 (east corner) to Q 957 (the ambush corner). North of the ambush corner is a side room (P -9781 to -7872, Q 594 to 957) with a dark panel in its north wall at Q 594 and a pillar it cannot be passed east of. A big crate blocks the yard's east at P -9183, Q -2488 to -2746. In the fight's RAM, one more entity sits at (-7047, -1627) — north of the fence, on spawn's line.

## What ran

1. **The fight.** Down out of the pen, west along the wall; two thugs jump Jax at the corner. Rotating the four attacks every 40 frames wins by about frame 21,000; exp 93 per thug. Jax keeps most of his health.
2. **Every apparent exit, pushed on**: the fence gate (before and after the fight), the side room's north panel, the big crate, the yard structure. Buttons at each (all four attacks, select, L1 look, L2 weapon, R2 turbo push, walk-into), sustained attacks on both crates. Nothing opens, breaks, or climbs so far.
3. The three pinned cases still pass (`tools/check_runs.py`), and 79 + 5 tests pass in psyq-recomp and here.

Honest edges: the exit from the first area is unfound — the level's words say a key card, a power switch and an elevator are involved somewhere in the Warehouse, and none has been located; a third thug (67 exp would make the level-up at 253) is likewise unfound, and the attract demo cuts away before showing a way out. A few minutes in the window build with real eyes may find what scripted probes have not.

## Next

- **The Warehouse exit**, then on toward a save point (an actual in-game save is still unproven).
- psyq-recomp's Phase 4 continues: libcd is next in its order.

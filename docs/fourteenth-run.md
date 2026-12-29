# The fourteenth run, 28 and 29 December 2026: what a fight leaves behind

A player asked for bodies and blood that stay. The retail game removes both within seconds. This is how it does that, how the two options change it, and why the prototype has neither option.

<p align="center">
  <img src="screenshots/us-first-fight.png" width="724" alt="Jax in the first corner of the Warehouse, two dead thugs on the floor in their blood">
</p>

The picture is frame 17,900 of [first-fight.txt](https://github.com/CodaLilitari/OpenMKSF/blob/v0.2.0/runs/first-fight.txt), which is one of the recorded runs now (and [has been played again](thirteenth-run.md#the-way-out-of-the-warehouse) since the picture was made), with `--option bodies=stay --option blood=stay` at 4×. In the [launcher](launcher.md#settings) both are under **Settings**, **Game**. They are off unless chosen, and without them the game runs as before, to the cycle: all 22 other recorded retail runs are unchanged.

## The dead

A death ends the character's own processes and starts one more (`0x8004D1E0`, process `0x8004D30C`). That looks every eight ticks whether the body is still in view, fifteen times at most. Then it returns the character to its pool, starts the process that counts the points (`0x8006E784`) and frees the object that is drawn. So a body goes after two to four seconds, or at once when Jax turns around.

`bodies=stay` changes the last step only ([mksf_remains.c](../src/mksf_remains.c)). The character is gone for everything that looks for one. Its object stays on the list of what is drawn (`0x801069A0`) and is taken off the list of what moves (`0x80107028`). Drawing it still asks its character two questions, whether to draw it and whether it is alive, so all bodies share one empty character for that.

Memory sets the limit. When the heap is full, or has 800 blocks out, the game restarts the console (`0x8001C408`), and while 64 objects are out it makes no new ones (`0x8001AEA4`). So at most twelve bodies stay, and the oldest one goes when there are more, when more than 44 objects are out, or when no 24 KB are free in one piece. Sewers has that little to begin with. There the dead go as they always did.

## The blood

Every wound starts a process (`0x8004FFA0`) that shows seven small pictures of blood in turn, for half a second or less, at the limb that was hit. Nothing reaches the floor.

With `blood=stay`, some of it does: one or two of the game's own pictures of blood fall below that limb, flat, at a random angle and size, and darken the floor as the burst darkens what is behind it. The last 96 stay. They are drawn into the game's own display list just before its objects, so shadows and characters cover them. On stairs and slopes they lie level, at the height of the wounded one's shadow.

Both are gone with the level, as everything in it is.

## The prototype

The build of May 1999 needs neither. Its process for the dead (`0x80048B04`) waits until the player has been in eight areas since and is in a ninth, so its bodies stay for good as far as a player can tell. An effect of blood was not found in it.

## How it was tried

- **The first fight** of the Warehouse, played by [find_way.py](../tools/find_way.py) from [first-fight.way](../runs/first-fight.way) with both options on. The run is recorded, picture and cycle count.
- **All 18 levels**, 12,900 frames each on random buttons, with a throwaway build in which everyone Jax comes near dies at once. Up to three bodies and all 96 stains were out at a time, and the least memory left was 15 KB, in Sewers. One level stopped, Outworld, and it stops there without the options as well: on the *game over* screen that build goes on hurting someone, until 800 blocks of blood are out.

Nobody has played for long with them yet.

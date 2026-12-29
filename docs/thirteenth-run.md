# The thirteenth run, 21 and 22 December 2026

Picking up from the [eleventh run](eleventh-run.md), which mapped the first Warehouse area and could not find the way out. It is found now, up to the first checkpoint. Trying the later levels one by one then showed that four of retail's eighteen stopped the port as they loaded. They are fixed, every level of both editions can be started and walked, and that is checked from now on.

## The way out of the Warehouse

[warehouse-checkpoint.txt](../runs/warehouse-checkpoint.txt) plays the first section of the level from the title screen, 30,697 frames, about eight and a half minutes of game time. Coordinates are Jax's position in game units (the words at `0x8013E644`, `0x8013E648` and `0x8013E64C`, divided by 4,096), as in the eleventh run.

| Frame | Where | What happens |
| ---: | --- | --- |
| 14,564 | (-9244, -1642) | Out of the lift pen, and west |
| to 17,411 | (-9240, -1063) | Two thugs, 93 experience each |
| 17,515 | (-9196, -155) | North into the alley beside the side room. This is the way the eleventh run missed |
| to 20,352 | (-8956, 226) | A third thug. He completes the level-up at 253: Cross, Cross, Triangle is now a kombo |
| 21,342 | (-5422, -2415) | Through two doors, and up a flight of stairs |
| 21,526–23,181 | (-3352, -2415) | Three more in the container yard |
| 23,661 | (-352, -42) | Down a stairwell to the boilers |
| to 24,609 | (-907, -1727) | One more there |
| 25,081 | (-703, -2758) | A key behind the pipes |
| 26,914 | (-2404, -4947) | Back up, and through the roll-up door it opens |
| to 27,606 | (-2546, -5181) | One in the corridor, then past the lockers |
| 27,942–29,605 | (-1589, -6702) | Three dock workers in the storage hall |
| 30,142 | (302, -7967) | A door marked DANGER, HIGH VOLTAGE |
| 30,397 | (1083, -7368) | Cross at *hit power switch*, and the first checkpoint |

A controller script like this is timed to the frame, and the game draws random numbers from its timing. The first script, of 21 December, was worth nothing a day later: psyq-recomp's movie functions had changed, the game's timing moved by a few cycles, the fights went another way, and the script ended with Jax nearly dead and 186 experience instead of 1,057. So what is kept now is where to go, in [warehouse-checkpoint.way](../runs/warehouse-checkpoint.way): places, doors, and how much experience the fights bring. [find_way.py](../tools/find_way.py) plays that and writes the script. It wins a fight by trying a few attacks from a snapshot, reading both sides' health in memory and going on from the best one. On two slow cores that takes about a quarter of an hour.

It has had to since: with the game [in C](port.md), which takes none of the console's time, the way was played again on 29 December. It goes through the same places. The fights went another way, so the run takes 32,650 frames now, and the frames in the table are those of 22 December.

## Four levels that stopped the port

A new game always starts in the Warehouse, so nobody had seen the later levels in the port. Started directly, `sewer-2`, `towers`, `office-1` and `office-2` stopped as they loaded with *call to an address with no function*, and `sewer-2` a second time in a fight. The functions were on the disc, but the recompiler had not found them: their addresses were kept only in level files, or put together across a jump. psyq-recomp now recompiles whatever holds together as a function, whether or not something refers to it ([how](https://github.com/CodaLilitari/psyq-recomp/blob/main/docs/handoff.md#functions-the-recompiler-missed)). Retail has 2,316 functions now, 175 more than before, and the seven older reference runs did not change by a cycle.

Previews 1 and 2 were built with the earlier analysis, so they should have had the same four gaps. That was not tried. Preview 3 has the repaired one.

## Every level, both editions

[levels.md](levels.md) lists retail's 18 levels and the prototype's 15, and `--option level=NAME` starts a new game at any of them. All 33 load, draw and survive a minute of random walking and fighting, and `tools/check_runs.py --set levels` repeats exactly that against recorded references.

Two of the prototype's levels, the resort and the dock, stopped at the first trigger Jax walked into. That was not a fault here: the triggers of six levels have no action behind them, and the PlayStation would have jumped to address 0 as well. The port leaves those triggers out.

Walking about at random says that a level holds together, not that it can be finished. No level has been played to its end in the port yet.

## Tools

- `tools/wander.py` starts levels and wanders on other seeds. When a run stops, it keeps the controller script that repeats it.
- `tools/find_way.py` plays a stretch of the game from a list of places, and writes the script of it.
- psyq-recomp's headless runner can be driven one step at a time from Python, with a look at memory and a way back to an earlier moment ([how](https://github.com/CodaLilitari/psyq-recomp/blob/main/docs/agent.md#from-python)). Both the route and the finder came out of that.
- The recompiler takes *hooks*: native code called when a game function is entered, while the game's own code still runs. The level option is the first.

## Next

- The rest of the Warehouse, to its boss and a save made in the game.
- The same for the later levels: what it takes to finish one.

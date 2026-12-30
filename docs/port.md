# The port: the game's own code in C

OpenMKSF began as a recompiled game. Since 29 December 2026 the retail game is a port: **all of its own functions are written in C**, in [`port/`](../port/), and so are the functions of Sony's libraries that only compute. Nothing of it is recompiled, and nobody needs a disc to build it. The disc has the data: models, levels, sounds, movies, and the texts and tables in the game's program file, which are read while it runs.

Each function was compared with the original before it counted, and so were whole runs of the game. How the tools do that is in [psyq-recomp's docs/port.md](https://github.com/CodaLilitari/psyq-recomp/blob/main/docs/port.md). Here is what there is, [what was compared and what was not](#how-it-was-compared), and how to work on it. What the original gets wrong is on [a page of its own](mistakes.md).

The prototype of May 1999 is still recompiled.

## What there is

| Part | Where the original has it | Functions |
| --- | --- | --- |
| The game | `80010000` to `8007D590` | 1,599 |
| Midway's sound driver | from `80090E4C` on, with some of Sony's libspu in between | 215 |
| The levels | `level1.ovr` to `level13.ovr` | 102 |

These 1,916 functions have 125,000 instructions.

- **1,855 are in C,** each under a name of its own and with its address in front. That makes 30,000 lines in 87 files, and 9,000 lines of headers with 190 structures and 1,400 pieces of data by name.
- **59 have nothing left to do.** Nothing calls most of them. The others handle registers for the compiler's sake, or draw a kind of object that the finished game does not have. The headers name each with the reason: `GONE(800166cc, "gives the address at which a process goes on after its sleep")`.
- **Two** switch from one of the game's processes to the next. These are in [process_kernel.c](../src/process_kernel.c), since each process has a thread of the host for itself.
- **53 functions of the libraries** are in C as well ([library.c](../port/library.c)), and what runs before the game begins ([start.c](../port/start.c)). The others the game calls reach the console's hardware, and have been native since 21 December.

`python3 -B tools/mksf_port.py coverage` counts them. The prototype has 1,384 functions of its own. Many are the same but for the addresses in them.

| | |
| --- | --- |
| `port/*.h` | What is known of the game: its functions with their addresses, its data, its structures. The tools read these files too, so their form matters (below). |
| `port/*.c` | The game's functions in C |
| `port/library.h` | The libraries the game calls, under the names they are known by |
| `port/library.c` | Those of their functions that need no device: sines, matrices, packets for the GPU, the unpacking of a movie's frames. What they do is in the toolkit's [psyq.h](https://github.com/CodaLilitari/psyq-recomp/blob/main/runtime/psyq.h) |
| `port/allowed.c` | Where the C may leave something else in memory than the original does, with the reason |
| `port/extras.h` | Where the game's C asks for what OpenMKSF adds: the level a new game begins with, bodies and blood that stay, how wide the picture is. [`src/`](../src/) answers. Without an answer the game is as it was. |
| `port/start.c` | How the program begins, before `main` |
| `tools/mksf_port.py` | The tools, told about this game |

One `.c` file and one `.h` file belong to one subject: a thing of the game, not a stretch of addresses. Files of 300 to 1,500 lines are good to read. [game.h](../port/game.h) has the structures that everything uses, and is the place to begin.

## How it was compared

**Whole runs.** All 59 recorded runs were played twice, with the C alone and with the original, and are the same: 359,831 frames, a hundred minutes of play. They go through all eighteen levels, fights with each boss, the menus, saving and loading, and the ending, with the buttons and in one of them with the sticks. That means every call of a native function, in the same order and with the same things given to it, the same random numbers, the controller's motors, and all of video memory at every new picture.

**Function by function.** All functions were compared on calls from these runs, and on many more that were made from them: 12,648 calls that were captured, and in three passes with other changes each 2.9 million comparisons. So this went through 96 % of the original's instructions, and together with the whole runs through 97.6 %. For the rest, `read --missing` marks the parts. Most are answers to a fault, divisions by 0 that no number leads to, or belong to functions that nothing calls. They were read again, but nothing has compared them.

**What that does not show:**

- Nobody has played the C from the first level to the last. The recorded runs start in each level, and many of them put Jax somewhere.
- Sound was compared as what the driver asks the chip to do, not by ear.
- **What stands beside the game's code was not compared at all**: the window, the mouse, the wide picture, the dead and the blood that stay. These were tried one by one. The mouse had stopped working, since it went by a register of the console, and C sets none. Nobody has tried a real gamepad.

**What is different, on purpose:**

- **There are no slowdowns.** Where a console could not keep up, the game waited for it. The C takes no console time. For the comparison the original was made to take none either.
- **What the original only has by chance.** Some functions read a variable that they never set. C has something sensible there, and says so: `UNSET`, or a comment. [Where the port knows better](mistakes.md#where-the-port-knows-better).

## Getting ready

```
python3 -B tools/mksf_port.py setup ../port-work --us SLUS_008.24 "Mortal Kombat - Special Forces (USA).bin"
python3 -B tools/mksf_port.py capture                 # once: plays all recorded runs (about 45 minutes on two processors)
```

`../port-work` is where everything made from the game goes. It must stay outside the checkout, and `MKSF_PORT` can name another folder. The tools need Linux with GCC or Clang; WSL is fine.

## Working on a function

```
python3 -B tools/mksf_port.py list 80019ae0-8001a4e0          # what is there: size, callers, what each calls, "C" if done
python3 -B tools/mksf_port.py read heap_allocate 8001a1c4      # as pseudo-code
python3 -B tools/mksf_port.py uses 800b4d24 g_blocks           # who reads or writes it
python3 -B tools/mksf_port.py fields 8001ad34:a0 g_running     # which offsets from a pointer are used, how wide, by whom
python3 -B tools/mksf_port.py check heap.c process_sleep       # compare: files or functions; everything without any
python3 -B tools/mksf_port.py read --missing heap_allocate     # mark what no comparison has gone through
```

The pseudo-code uses the names from `port/*.h`: the more is named, the easier the rest is to read. **It is made from the game's code: read it, never commit it, not even a line of it.**

Write what the function does, in C of our own: read it until it is clear what it is for, then write that. Names, structure, order and comments are ours. A loop that the compiler turned inside out becomes a plain loop again, three copies of a thing become one function that is called three times, and a number that means something gets a name. Two functions of the game may share a `static` helper. What must stay is what others can see: what is in memory when the function returns, and whenever it calls something native.

### The form of the headers

```c
/* 80019e2c */ void *heap_allocate(int32_t bytes);              // bytes: 0 to 200000
/* level1:80122708 */ void crane_swing(struct object *crane);
DATA(800b4c0c, REF(struct process) g_running)           /* the one that has the CPU */
GONE(800166cc, "gives the address at which a process goes on after its sleep")
HOST(8008d5dc, sprintf)
/* 8008d59c A0:2F */ int32_t bios_rand(void);

struct free_block {
    union {
        SIZE(8)
        FIELD(0x00, uint32_t bytes)
        FIELD(0x04, REF(struct free_block) next)
    };
};
```

- **A prototype** takes one line, however long. The address in front ties it to the game's function. Parameters are pointers or whole numbers of up to 32 bits, and so is the result. The comment behind it may say what a number can be (`bytes: 0 to 200000`): then the check tries nothing else. Say that only if the callers show it.
- A function is in C as soon as a `.c` file defines it. Take one away, and the build says that something is missing. The tools can go on without it: they recompile what is not there.
- `ref` is an address in the game's memory: a number of 32 bits, as the game keeps it. `REF(struct process)` is the same and says what is there. A pointer that lies in the game's data is always a `ref`, and so is the address of one of the game's functions.
- Pointers in prototypes are real C pointers. `const` where the function only reads. A pointer to something of which the function keeps the address has to be a `ref`, since a variable of the C has none.
- **`DATA`** names something the program has at a fixed address: a type, a name with `g_` in front, `[...]` for arrays. If it is not known how long an array is, say so in the comment and give it the length that is certain. A comment that begins with limits (`// 0 to 4`) keeps the check within them, as for parameters.
- **`struct`** with `SIZE` and `FIELD` for what is not all known yet: fields can be added in any order, one in a line, and the build checks that each is where it says. No `SIZE` if that is not known. A structure of which every part is known is written the usual way.
- **`GONE`** for the few functions that only handle registers for the compiler's sake.
- Every structure that is pointed to in a prototype has to be defined somewhere in the headers.

### In the C

`port.h` of the toolkit has all there is, in one place. The most of it:

| | |
| --- | --- |
| `AT(struct object, r)` | The pointer a `ref` stands for, `NULL` for 0 |
| `ADDRESS(p)` | The `ref` of a pointer into the game's memory, 0 for `NULL` |
| `g_running` | Data named with `DATA`, used like a variable; `&g_objects` and arrays work too |
| `FUNCTION(draw_nothing)` | The address of one of the game's functions, to be put in its data |
| `CALL(object->draw, ADDRESS(object))` | Calls what an address leads to. Arguments and result are numbers of 32 bits. |
| `gte_set(GTE_VXY0, x)`, `gte_do(GTE_RTPS)`, `gte_get(GTE_SXY2)` | The GTE, the console's unit for points and vectors |

- **Whole numbers are the console's.** `int32_t` and its like, never `long`. Sums wrap (the build says `-fwrapv`), `>>` of a negative number keeps its sign, and a shift takes a count of 0 to 31. Division by 0 has a result on the console and none in C. The compiler that made the game turns `x / 10` into a multiplication, and the pseudo-code turns it back: the check shows whether the sign was understood.
- **There are no floats in this game.** Fractions are whole numbers with 12 bits behind the point (4096 is 1), and a turn has 4096 parts.
- **Nothing goes by the console's registers.** The C sets only the one for the stack. That holds for `src/` as well, which works beside it.
- **Nothing may be kept in a `static` variable.** The state of the game is in the game's memory and nowhere else: that is what is saved, compared and sent to another player.
- **A process may sleep** (`process_sleep`). Everything else runs meanwhile, so what was read from the game's memory before may have changed. Local variables stay.
- **Order counts where somebody can look**: before a call of a native function, a sleep, or a call through a pointer, memory must be as the original has it there. In between, it does not matter.
- The scratchpad is 1 KB of fast memory at `1F800000`. If the original only uses it for its own calculations, C uses variables, and `port/allowed.c` says that those words may differ. If another function reads what was left there, it is data like any other.
- `stack_big` and `stack_small` around a call do nothing for the C. They are still there because the check has to find the same as in the original.

### What the check says

First it runs every captured call again, by the original and by ours. **Those have to be the same.** Then it changes things: an argument, a word that the function reads, what a native function returned. That way it gets into parts that no recorded run has been through, and it shows what was changed:

```
heap_give  8001a31c: DIFFERENT; 110 comparisons, 8 of them captured calls; 12 of 12 blocks
    call 9, frame 6739, with 80150bc8 8015ebb0 80115468 00000008:
      by native call 1: 801569b8: 8015f1b8 in the original, 3 in ours
      changed for this trial: g_free_blocks + 4h (800b4d24) is 3
      the original went 1a31c 1a330 1a33c 1a344 1a360 1a370 1a3a0
```

"By native call 1" is the moment: when the first native function is called, or at the end if there is none. "The original went" lists the parts it ran, by the end of their addresses.

A difference that only a changed trial shows is still a mistake in most cases, often one that no run would ever have found. But sometimes the change made something that cannot happen in the game, like a list that leads into itself. Then, in this order: say in the header what the argument can be; write the C so that it does the same there too, if that is no worse to read; or leave the function as it is and tell what you found in the report or the commit. Never bend the C out of shape for a state that cannot exist, and never call one impossible without having looked at who writes that word.

`NOT COMPARED` means that no call was captured and no made-up one made sense to the original. That is no pass. Tell what you know about how it is called.

### The recorded runs

What the check knows of real calls comes from runs that the headless runner plays by a script. There are two kinds:

| | |
| --- | --- |
| `data/runs-us.json`, `data/levels-us.json` | the 23 pinned runs of `tools/check_runs.py`, with the values expected of them |
| `data/play-us.json`, `runs/play/*.txt` | 36 for the port alone, 89,881 frames together. They have no expected values: they are there to call many functions and go through many parts of them. The notes say what each is for. |

```
python3 -B tools/mksf_port.py seen                             # what all runs together reach. Plays those that are new or were changed.
python3 -B tools/mksf_port.py seen --missing 80031eb0-80035000 # the functions there that no run calls, and who would call them
python3 -B tools/mksf_port.py seen --try -- --input a.txt --option level=gateway --frames 3000   # what another run would add
```

The 23 call 993 of the 1,914 functions of the game's own that are watched, and go through 7,560 of their 15,743 parts, all together 1,360 and 11,438. `seen` also counts the 53 of the libraries that the port has its own C for.

The new scripts were found by a search: from one moment of the game several short pieces of play were tried, and the one that came to the most new parts was kept. Their pokes put Jax somewhere, refill his health or his ammunition, or point the sight. They write to objects where these are in memory at that moment, so **a change of the game's timing or of its heap can lead a script astray**. Then `seen` shows fewer parts, and the run has to be made anew. A run with a memory card gets a new one each time it is played, since it writes to it.

What no run reaches, as far as is known:

- **The second controller.** `controllers_read` asks `PadGetState(1)`, which is a place in a multitap. The second port is `10h`. So the ten functions for its buttons never start.
- **Moves that nobody makes.** No row of `g_move_rules` leads to the three throws (animations 69 to 71), the hold with the legs (79) or the catch with the other hand (44), and only functions that nobody calls start the special moves 6, 7, 22 and 23.
- **Hanging from an edge.** He can catch one as he falls, if Cross and R2 with Square are pressed in the same tick. But he only holds on while Cross is pressed anew, so in the next tick he lets go.
- **What the levels do not have**: the jaxhammer (item 12), the thug who comes again (`who` 4), posts with action 1.
- That makes 554 functions, with the 50 that C has no use for. 250 of the others nobody calls, and 49 are only called by some of these. Of 179 the game keeps the address somewhere, but no run has come to it.

A function that no run ever calls is only compared with made-up calls. They use memory from the recorded runs and arguments that other functions were given there: the better the types in the headers, the better they fit.

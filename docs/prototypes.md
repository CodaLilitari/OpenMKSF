# May 11, 1999 Prototype (`--target p1999`) and Other Prototypes

OpenMKSF supports **two active build targets on the same engine**: the June 2000 US retail release (`--target us`, [disc-notes.md](disc-notes.md), `SLUS-00824`) and **Midway's May 11, 1999 prototype (`--target p1999`, `PSX.EXE`, featuring playable Jax & Sonya and cut menus/levels)**. Both targets run natively with all eight PS1 hardware device models switched off (`--disable-device sio0,cdrom,gpu,mdec,spu,dma,irq,timers`), hardware-accelerated 4x HD Vulkan/Direct3D 12 rendering, true expanded-FOV 16:9 widescreen, HD texture packs, and direct mouse aiming.

[disc-p1999.json](../data/disc-p1999.json) records the disc, boot and archive hashes. See [the overlay table](../data/overlays-p1999.tsv) and [four scripted runs](../data/runs-p1999.json). Players supply their own copy. The [Windows prototype launcher](windows-launcher.md) verifies it before compiling the local player.

## The May 1999 build: one engine, two games

Andrei chose a shared engine on 16 December 2026, describing the prototype as “practically a whole different game”. Each edition now has its own target. Retail remains the primary reference for native code.

The [disc's volume creation field](#read-on-16-december-2026-the-disc-itself) reads 11 May 1999, 01:06:36, marked as nine hours ahead of GMT. Hidden Palace says 10 May, 12:06:36, which is the same moment in US Eastern time. The project uses the date on the disc. The mark is probably only a constant of the program that made the discs: `JUNK.PAD`, the same file on all three discs we have, is dated 16 April 1999, 19:16:18 on both prototypes and 21:16:18 on retail, always with the nine hours. Local times of two computers two hours apart would look like that (a guess).

- **It exists and is listed.** Hidden Palace's page on the [May 10, 2000 prototype](https://hiddenpalace.org/Mortal_Kombat:_Special_Forces_(May_10,_2000_prototype)) lists another, "Mortal Kombat: Special Forces (May 10, 1999 prototype)".
- **Sonya is playable**, as Andrei said on 16 December 2026.
- **The design it comes from.** Ed Kirk's account on [Unseen64](https://www.unseen64.net/?p=395): "the game was reduced from seven levels down to five", "Sonya was originally playable, but then removed", and "The final release was only half the game that was originally planned". He ties the cuts to John Tobias leaving Midway. The May 1999 build holds sixteen maps, in four places: Hong Kong, Smuggler's Island, Kashgar and a Shokan base. [levels.md](levels.md#may-1999-prototype) lists them; which of them make up his seven is not known here.
- **What was shown that month.** The Real Mortal Kombat's [E3 1999 preview](https://www.trmk.org/features/e3/1999/games/midway/mkspecialforces/preview) says the show build let you "choose from either Jax or Sonya", with a story that could change with your choice and with events in a level, and that it was playable on two Nintendo 64s and two PlayStations. The disc date falls shortly before the show. Whether it was the build shown there remains unverified.

### Initial planning before disc inspection

The following were working hypotheses. The [disc findings](#read-on-16-december-2026-the-disc-itself) below supersede them.

- **The executable.** Its own file name, serial, entry point and size, built from code a year older than the release's. Function addresses will differ throughout, so nothing in `config/slus_00824.json` (roots, overrides, names) carries over by address. Names should carry over by matching functions, as OpenMK4 carries mk4decomp's names into its CD build by evidence (a guess).
- **The archive.** It may have `SF.CDF` in the same format with different members, or a different layout, or no single archive at all. `tools/mksf_cdf.py` should be tried against it before it is assumed to fit.
- **The overlays.** A different set at least, with more levels and Sonya's code, possibly at different load addresses. The overlay loader has to be followed again, as it was for the retail disc ([disc-notes.md](disc-notes.md#overlays)).
- **Midway's process kernel.** The native scheduler in `src/process_kernel.c` overrides the retail addresses (`0x800164C0`, `0x80016538`); the 1999 kernel's addresses and structure layout need reading before the same code can serve it.
- **The PSY-Q libraries.** The retail executable links libraries with RCS dates from 1997 and early 1998 ([disc-notes.md](disc-notes.md#the-executable)), so the prototype may well link the same versions (a guess). psyq-recomp's replacements are generic, but each piece of glue here that names an address needs the prototype's own.
- **The movies and the disc layout.** Any of the thirteen STR movies may be missing, unfinished or different.
- **A prototype disc.** Prototypes are often burnt on CD-R (Hidden Palace notes that the 2000 one was) and may keep debug output that the release drops, which would help the analysis (a guess).

### Read on 16 December 2026: the disc itself

The build's short name is `p1999`. The disc is one MODE2/2352 track of 138,045 sectors, and its volume creation field says 11 May 1999, 01:06:36, matching its name. Hashes for the image, the executable and the archive are in [disc-p1999.json](../data/disc-p1999.json).

- **The executable is `PSX.EXE` and there is no `SYSTEM.CNF`**: the BIOS boots `PSX.EXE` because no `SYSTEM.CNF` names anything else. It is 550,912 bytes (retail: 677,888), loads at `0x80010000` with its stack word at the same `0x801FFFF0`, and enters at `0x8005F3F0`.
- **The same archive.** `SF.CDF` is there, in the retail format: `tools/mksf_cdf.py` reads it as it stands: 198 members, none nested, against retail's 344 records and 1,405 members in all. Only two members are overlays: `mot_base.ovr` (data on retail) and `movilib.ovr`. There are no `level*.ovr` files; the level data is `.LSD`/`.LCD` members, and Sonya's are there beside Jax's (`SFJAXS..`/`SFSYAS..`/`SFSNYA..`).
- **The movies changed entirely.** Eight STR files: `MIDWAY`, `TITLE` and six named `SONYA` to `SONYA6`. None of retail's `LEGAL`, `INTRO`, `TRANS*`, `BOSSROOM`, `ENDING`, `CREDITS` or `JAXSPCH*` files is on this disc.
- **The same PSY-Q libraries.** The four RCS/`Library Programs` strings in the executable match retail's, word for word. The guess above holds.
- **It recompiles with no help, and it boots.** psyq-recomp with no roots and no overrides found 1,668 functions and 100,671 instructions that day, with no load-delay hazards (since 21 December, 1,807 and 105,629; retail has 2,316 and 138,410). `tools/build_headless.py` now takes `--target` (`us` stays the default and means retail everywhere it did before; `p1999` names this build's disc record, config, generated code and binary beside them). The initial run used an empty config before the [current overrides](../config/p1999.json) were added. On the unchanged baseline models, it passes its `ResetGraph` and `CD_init`, reads its archive, sets its pad and sound up, and by frame 600 it is streaming a movie (a `ReadS`, XA playing, the MDEC decoding). `movilib.ovr` loads at `0x801071A0`, proven byte for byte from a RAM dump at the run that stopped on its threshold ([overlays-p1999.tsv](../data/overlays-p1999.tsv)).
- **Reaching the title.** At frame 1,438 the original run stopped on a misaligned read through a bad `gp` at `0x8001557C`. The register saves at `0x800151B0` and `0x80015228` correspond to retail's `0x800164C0` and `0x80016538`. The list head moved to `0x800EF400`, the mask to `0x80095DC8`, the current process to `0x80095DCC`, stamps and next to `0x80095DD4`, `0x80095DD8` and `0x80095F04`, and the saved stack to `0x80095DE8`. With the per-build layout in [process_kernel.c](../src/process_kernel.c) and the two entry overrides, the title screen runs to the 6,000-frame budget.
- **Reproducing gameplay.** [runs-p1999.json](../data/runs-p1999.json) covers the movie at 1,200 frames, the title at 6,000, [Jax](../runs/p1999-start.txt) at 16,000 and [Sonya](../runs/p1999-sonya.txt) at 16,000. Both gameplay cases include sound hashes. The prototype calls BIOS `strstr` (A(24h)) after the mission brief. Its own debug messages, including `malloc block ... should be dirty`, can appear as the level loads.
- **Choosing an agent.** The process at `0x80052254` checks the pad word at `0x80095E0C` for Start or Cross (mask `0x0840` in the game's byte-swapped order) and calls the selection screen at `0x80051C4C`. Press Start at the title to open SELECT YOUR SPECIAL FORCES AGENT. Jax is highlighted by default. Press Right and then Cross for Sonya. The executable also names SELECT PLAYER (`0x80011A0C`), SELECT LEVEL, SELECT FMV, CONTROLLER SETUP and SOUND SETUP. The code that draws the level and movie menus is there (`0x80052B6C`, `0x80052D5C`), but nothing calls it and nothing writes their choices (`0x80095C6E`, `0x80095C6C`). [They can be shown](#the-unused-menus).
- **The other levels** (21 December). The first level is always the first entry of the menu's table at `0x8007A904`, so a normal game sees only the Warehouse. `--option level=NAME` makes the choice the menu would have made. Fifteen levels start that way and can be walked with Jax or Sonya. [levels.md](levels.md#may-1999-prototype) says what state they are in, and why the sixteenth, a temple in Kashgar, cannot be started.
- **The per-build glue came by function matching.** The two binaries carry the same library build, so a function's size, its hardware-touch counts and its order in the block identify it across builds; joining the two scanner tables matches nearly every named libcd function uniquely (the streaming handler is the same 2,332 bytes at `0x8006833C`). The matched names are in [p1999.json](../config/p1999.json). Since 21 December the same calls in [probes/](../probes/) run against this build's own libraries, which confirms the matches by what the functions do.
- **Since 17 December 2026: the shared library boundary and Phase 4 features.** `p1999` shares its native library replacements with retail (`libpad`, `libcd`, `libgpu`, `movilib.ovr`'s `libpress`, `libspu`, and since 21 December `libetc` and `libapi`'s root counters). All four pinned runs in `data/runs-p1999.json` pass with all eight device models off. It builds natively for the SDL3 GPU hardware renderer via `tools/build_play.py --target p1999`, and supports true expanded-FOV 16:9 widescreen (`src/mksf_widescreen.c`, widening `0x80017CD8` & `0x80017DBC`), VRAM-hashed texture dumping/HD packs (163 unique textures dumped on `sonya-16000`, sharing hashes with retail where assets match), and direct zero-inertia 1st-person/sniper mouse aiming + scroll-wheel zoom (`src/mksf_aim.c`, `gp = 0x800959B8`).

| Prototype Title Screen (`4x` HD) | Cut Agent Select Screen — Jax & Sonya (`4x` HD) |
| :---: | :---: |
| ![May 1999 Prototype Title Screen](screenshots/p1999-title-4x.png) | ![May 1999 Prototype Select Your Special Forces Agent](screenshots/p1999-select-agent-4x.png) |

| Playable Jax — Hong Kong (`16:9-wide`) | Playable Sonya — Prison (`16:9-wide`) |
| :---: | :---: |
| ![May 1999 Prototype Jax 16:9-wide](screenshots/p1999-jax-4x-wide.png) | ![May 1999 Prototype Sonya 16:9-wide](screenshots/p1999-sonya-4x-wide.png) |

| Sonya with 4x HD Texture Pack (`--texture-pack`) | Sonya First-Person Mouse Aim (`--mouse`) |
| :---: | :---: |
| ![May 1999 Prototype Sonya 4x HD Texture Pack](screenshots/p1999-sonya-4x-wide-hdpack.png) | ![May 1999 Prototype Sonya First-Person Mouse Aim](screenshots/p1999-sonya-fp-mouse-wide.png) |

### Read on 23 December 2026: the original in an emulator

For [Hidden Palace's page](https://hiddenpalace.org/Mortal_Kombat:_Special_Forces_(May_10,_1999_prototype)), which has more pictures, Red ran the disc in Mednafen 1.29 with OpenBIOS. Addresses in this section are the prototype's. The codes are GameShark codes, which write 16 bits.

#### The unused menus

![The six unused menus, from the original program in Mednafen, 23 December 2026](screenshots/p1999-unused-menus.png)

**Three developer menus.** Start at the title calls the agent selection (`0x80051C4C`, from `0x80052330`), which starts a process for its drawing function, `0x80051A0C`, named by the pair of instructions at `0x80051C78`. A code on the second one names another function, and Start then shows that menu. They are only drawn: nothing in the program moves their cursor or writes what was chosen.

| Code | Shows |
| --- | --- |
| `80051C7C 2B6C` | SELECT LEVEL: fourteen levels, and FMVS |
| `80051C7C 2D5C` | SELECT FMV: WAREHSE FMV 1 to 6 |
| `80051C7C 2EA0` | SELECT PLAYER: JAX, SONYA |

**Another front end.** Its drawing process (`0x80052660`) even runs in a normal game. It is started with the title (`0x80052FB4`), but the number of its screen, `0x800963AA`, stays 0, and it draws nothing. The functions that open its screens are complete, and nothing calls them. A code that changes the call at `0x80052330` makes Start do it:

| Code | Function | Shows |
| --- | --- | --- |
| `80052330 48DD` | `0x80052374` | SOUND SETUP, which works: Up and Down choose a line, Left and Right change the volume, Cross on EXIT leaves |
| `80052330 48D2` | `0x80052348` | CONTROLLER SETUP, a controller sketched in lines, for a few seconds |
| `80052330 4977` | `0x800525DC` | LOADING FROM MEMORY CARD...., for a moment |
| `80052330 4982` | `0x80052608` | ATTRACT MODE DEMO, words only, for a moment |

All four end in screen 1, the ATTRACT MODE menu with Load Game, New Game, Controller, Sound and Exit. No function for its buttons turned up, so it stays there. Screen 3, NOW LOADING......, has no function that opens it.

Both kinds were laid out for a screen 512 pixels wide. `80035AC0 4E03` gives them one, by calling `0x8001380C` instead of `0x800138A4`. The port does not offer any of this yet.

#### The cutscenes

Six scenes with voices, drawn by the game itself, stream from `SONYA.STR` to `SONYA6.STR`: 70, 141, 95, 17, 77 and 49 seconds. The lists at `0x80083560` hold for each agent the scene after the level, then `-2`, and the scenes before it, then `-1`. Counted from 1, Jax sees 1, 2 and 4, and 6 at the end. Sonya sees 1, 2 and 3, and 5 at the end.

| Scene | What happens |
| --- | --- |
| 1 | Sonya's team is ambushed in the warehouse. Jax listens in the van outside, which is then blown up |
| 2 | Kano questions Sonya in her cell. He argues with Quin and Kabal, who wants to give the stolen warhead back |
| 3 | Sonya lures a guard into her cell and gets out |
| 4 | Jax surprises two men at the wrecked van |
| 5 | Kano holds Sanchez, one of the team, hostage, and Jax tells Sonya to lower her gun |
| 6 | A shorter version of 5 |

Kabal is called by name and appears without his mask, with a mohawk and sunglasses. His model is `kabal.skn`, which the retail archive still has. The code `80083564 000N` puts scene N+1 first in Jax's list.

The level's own script waits for its boss and then for the player to reach a place (`0x8005DA94`). Then the last scene plays and the game goes back to the title.

#### Items

The item list has names and descriptions that retail's lacks: M16A2 assault rifle, tear gas, armor-piercing 9mm bullets, silencer, bulletproof vest, infrared goggles, crowbar, wrench, radar detector, homing device, logbook and an *Eye of Tetsuri*. Retail has a *Dragon Eye*, an *Eye of the Red Dragon* and an *Eye of the Purple Dragon* instead. Experience and the final's *kombos* have no text in this program.

### How it fits the repository

- Retail uses `--target us` by default and [slus_00824.json](../config/slus_00824.json). Unqualified addresses in project notes refer to retail.
- The prototype uses `--target p1999` with [p1999.json](../config/p1999.json). The shared [build script](../tools/build_headless.py) selects the target's own boot hash, overlays and generated code directory.
- Native code keeps addresses in per-build layouts where the games share behavior. See [process_kernel.c](../src/process_kernel.c). The library glue only names each build's entry points. Generic work belongs in psyq-recomp. The matching library strings make the prototype a limited test of cross-game signatures.

### Restoring Sonya and the cut levels

- **In the 1999 target**, Sonya comes with the build itself, and so do its fifteen startable levels ([levels.md](levels.md#may-1999-prototype)): nothing to restore, only to run.
- **In the retail game**, loading prototype characters or levels from the player's own second disc remains a proposal. The retail disc itself kept too little of the cut levels to bring them back alone. The released launchers keep the two editions separate.
- **Co-op with Stryker** ([phase 5](roadmap.md#phase-5-co-op-with-stryker-parked)) may learn from it. The 1999 build's choice of Jax or Sonya is the only place in either build where the engine handles more than one player character, so reading it should help plan a second player (a guess).

### No game data

The prototype is game data like the retail disc. No images of it, no files from it, nothing converted from it and no recompiled code go into the repositories ([AGENTS.md](../AGENTS.md#never-commit-game-files)). Players supply their own copy, kept outside the checkout as the retail disc is.

## The May 10, 2000 build

Hidden Palace's [page](https://hiddenpalace.org/Mortal_Kombat:_Special_Forces_(May_10,_2000_prototype)) lists it as built on 10 May 2000, from a CD-R, 33 days before the US final build of 12 June 2000. Andrei has a copy, from the same archive as theirs (SHA-1 `80a28e6d391039fdfdabac64b3c4cf16f670c349`; the disc image's MD5 is `495e8809bedd4e01684898cf05bd871d`). The archive's `.cue` names a `.bin` that is not there, so that name has to be corrected. Red compared the build with retail on 23 December, file by file and in Mednafen. No target is planned for it.

It is the retail game with a few last changes still to come:

- **The files.** The same seventeen names and the same product code, `SLUS-00824`. `SF.CDF` has retail's members except one, `loadscrn.rgb`, the *loading...* picture that retail shows between the PlayStation logo and the legal notice. This build shows nothing there. About 2,293 of the program's 2,335 or so functions are the same.
- **The movies.** Nine have stereo sound, where retail has mono at the same rate, 18.9 kHz. `LEGAL.STR` is the same file on both discs, and `MIDWAY.STR` is stereo in both.
- **The menus.** The controller configuration has the shoulder buttons in small framed letters, retail in capitals. Messages say *memory card* in lower case, retail in capitals.
- **The levels.** All eighteen start ([with a code](levels.md#start-at-a-level)). In four of them many polygons are lit differently: 2,011 in Sewer 2, 2,900 in Outworld 2, 3,505 in Tunnels and 1,845 in Gateway, and about two in three of those are brighter in retail. At the start of Gateway a stone disc with the dragon lies on the paving; in retail it stands on a pillar. Outworld 2 has 32 polygons fewer than in retail, Gateway 24 more.
- **A name.** The first Outworld level is *Atalla* in the list at its `0x800AB324`. Retail's list says *Outworld*.
- **The date.** Its files are dated May 10, 17:33:00, with the year stored as 1900. Retail's disc dates `LEGAL.STR` May 10, 2000, and the movie itself says 2000, so the year is not in doubt.

## Other finds

- **A 2018 find.** Unseen64 reports that Rhythm Lunatic found a playable prototype "from the beta / unreleased version of the game" in mid-2018 ([the same page](https://www.unseen64.net/?p=395)). Whether it is one of the two above is not known here.
- **Nintendo 64.** Unseen64 says a Nintendo 64 version was planned, and The Real Mortal Kombat's preview says it was playable at E3 1999. No Nintendo 64 build has surfaced in what we have read.

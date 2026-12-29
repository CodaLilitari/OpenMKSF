# Roadmap

The generic work happens in [psyq-recomp](https://github.com/CodaLilitari/psyq-recomp/blob/main/docs/roadmap.md); this page orders what *Special Forces* needs from it.

OpenMKSF supports **both the June 2000 US retail disc (`--target us`, `SLUS-00824`) and Midway's May 11, 1999 prototype (`--target p1999`, playable Jax & Sonya)** on the same engine. Phases 0 to 4 cover the shared port work (proven across both targets), Phase 5 parks Kurtis Stryker co-op, Phase 6 tracks prototype-specific work, and Phase 7 is the end state Andrei set on 18 December 2026: a true port, not merely a recompilation.

## Phase 0: know the disc (done, 15 December 2026)

Disc hashes, file list, the `SF.CDF` format and its tool, the overlay map, the first library survey and boundary. [disc-notes.md](disc-notes.md).

## Phase 1: the code, all of it (done, 16 December 2026)

- Done, 15 December: the executable and its libraries recompiled to C by psyq-recomp (2,131 functions), compiling cleanly with gcc and clang and running headless ([first-run.md](first-run.md), [second-run.md](second-run.md)).
- Done, 15 December: the overlays with code recompiled with it, each called while it is the one in memory ([third-run.md](third-run.md)).
- Done, 16 December: the overlay loader followed and every load address confirmed from it ([disc-notes.md](disc-notes.md#overlays)); 19 overlays recompile now (`level21.ovr` is never loaded, `mot_base.ovr` is data).
- Done, 16 December: Midway's process kernel on host fibers, with the scheduler and its carry-on entry native in `src/` ([fourth-run.md](fourth-run.md)).
- Done, 21 December: the functions that only a level file names. Four levels stopped on them as they loaded. The executable has 2,316 functions now ([thirteenth-run.md](thirteenth-run.md#four-levels-that-stopped-the-port)).

## Phase 2: the baseline (done, 16 December 2026)

- Started, 15 December: on psyq-recomp's first device models the game passes `CdInit` and `ResetGraph`, finds and reads its archive, puts its `loading...` picture into video memory and loads its sounds ([second-run.md](second-run.md)); with the controller port, no memory cards and the overlays, it streams its three opening movies and enters its game loop ([third-run.md](third-run.md)); with its processes running on fibers, it reaches its first GTE command ([fourth-run.md](fourth-run.md)); with the GTE commands and a drawing GPU, it reaches its title screen, plays its demo, and starts into the Warehouse on scripted buttons ([fifth-run.md](fifth-run.md)); with an analog pad speaking the configuration protocol, it stands there and walks forward on scripted input ([sixth-run.md](sixth-run.md)); with the MDEC decoding and byte-wide DICR writes honoured, the movies play and the title is up by frame 6,000 ([seventh-run.md](seventh-run.md)); with the SPU's voices and reverb and XA into it, the run has sound throughout ([eighth-run.md](eighth-run.md)).
- Headless first: `SLUS_008.24` from its entry point through the Midway and legal movies to the title screen, then into the Warehouse, on psyq-recomp's device models, with sound. Done, 16 December.
- Done, 16 December: scripted runs pinned as references — three cases (`data/runs-us.json`: a movie frame, the title, the Warehouse with sound) checked by `tools/check_runs.py` against recorded frame and sound hashes and report counters, passing identically on Windows (clang) and Linux (gcc, in WSL).
- Done, 16 December: in a window, with katana-recomp's front end brought across to psyq-recomp (`tools/build_play.py`, SDL3): controller input and sound; a run through it is frame-identical to headless (checked against the pinned references, on Windows and in WSL).
- Done, 16 December: saves — memory cards in psyq-recomp, a 128 KB image per slot behind the BIOS card calls and the `bu00:`/`bu10:` file functions (`--card`); the game's boot checks find the card and look for `BASLUS-00824` ([ninth-run.md](ninth-run.md)).
- Done, 16 December: the libraries named by behaviour ([libraries-us.tsv](../data/libraries-us.tsv)), and the first one native: libetc's VSync ([tenth-run.md](tenth-run.md)); rewritten on 21 December (phase 3).
- Done, 16 December: the first fight won and the first Warehouse area mapped in the game's own coordinates (position and experience words found by diffing `--ram` dumps, paths proven with `--watch`) ([eleventh-run.md](eleventh-run.md)). On 21 December the way out, up to the first checkpoint ([thirteenth-run.md](thirteenth-run.md#the-way-out-of-the-warehouse)).
- Done, 22 December: every level of both editions started and walked, 33 pinned runs beside the first seven (`tools/check_runs.py --set levels`, [levels.md](levels.md)). No level has been played to its end yet.
- Done, 16 December: 20 of libcd's 21 game-called functions named by behaviour in the config. Its native version is phase 3's.

## Phase 3: replacements (done, 21 December 2026)

Clean-room boundary replacements enforced by psyq-recomp's `--disable-device` shutoff gate on both `us` and `p1999`:

- **Done, 17 December:** `libpad` (`src/libpad_glue.c` over `runtime/libpad.c`) — **SIO0 switched off (`sio0`)**.
- **Done, 17 December:** `libcd` & STR streaming (`src/libcd_direct_glue.c` over `runtime/libcd_direct.c`, plus `--instant-cd`) — **CD-ROM & DMA3 switched off (`cdrom`)**.
- **Done, 17 December:** `libmcrd` (`src/libmcrd_glue.c` over `runtime/libmcrd.c` + `card.c`) — direct saves without BIOS card polling.
- **Done, 17 December:** `libgpu` (`src/libgpu_direct_glue.c` over `runtime/libgpu_direct.c`) — **GPU MMIO, DMA2, and DMA6 OTC switched off (`gpu`)**.
- **Done, 17 December:** `movilib.ovr` `libpress` (`src/libpress_glue.c` over `runtime/libpress.c` via `"overlay_overrides"`) — **MDEC, DMA0, and DMA1 switched off (`mdec`)**.
- **Done, 17 December:** `libspu` (`src/libspu_glue.c` over `runtime/libspu.c`) — **SPU MMIO and DMA4 switched off (`spu`)**.
- **Done, 21 December:** `libetc` (`src/libetc_glue.c` over `runtime/libetc.c`: VSync, callbacks, interrupt masks) — **interrupt controller and DMA controller switched off (`irq`, `dma`)**.
- **Done, 21 December:** `libapi`'s root counters (`src/libapi_glue.c` over `runtime/libapi.c`) — **timers switched off (`timers`)**. All eight device models are off in both builds.
- **Done, 21 December:** each of these compared with the original call by call, in both builds, with the scripts in [probes/](../probes/). The library functions that touch no hardware run recompiled from the player's disc. The versions written on 16 and 17 December that followed the library's code are out ([handoff](handoff.md#the-libraries-21-december)).
- **Done, 17 December:** hardware-accelerated SDL3 GPU renderer (`psyq-recomp` `runtime/gpu_hw.c`, Vulkan SPIR-V + Direct3D 12 DXIL) wired in `tools/build_play.py` with native HD scaling (`--res-scale 1..8`), 24-bit true color, aspect ratio control, optional bilinear filtering, and live `F1`–`F4` hotkeys.

## Phase 4. Andrei's goals

The core display and input features landed on 17 December 2026.

The OpenDemolition set, implemented cleanly across both US retail (`us`) and the May 1999 prototype (`p1999`):

- **Done, 17 December:** higher internal resolution (`--res-scale 1..8`, default `4x`, `F1`), shorter loads (`--instant-cd`), optional texture filtering (`F2`), and 24-bit true color / 15-bit dithering toggle (`F4`) on Linux Vulkan and Windows Direct3D 12 / Vulkan.
- **Done, 17 December:** true expanded-FOV 16:9 widescreen (`--widescreen` / `F3`) with GTE `3/4` horizontal projection, game-specific sphere-frustum & portal widening (`src/mksf_widescreen.c`) preventing edge pop-in, and automatic 4:3 pillarboxing on 24-bit MDEC FMVs and 2D screens.
- **Done, 17 December:** HD texture packs (`--dump-textures DIR`, `--texture-pack DIR`, `F6` live toggle) via position-independent 64-bit VRAM content hashing and zero-dependency C11 PNG I/O, available on Direct3D 12 (DXIL) and Vulkan (SPIR-V).
- **Done, 17 December:** keyboard (WASD) + mouse aiming (`--mouse`, `--mouse-sens`, `--mouse-invert-y`, `F5` capture toggle) with direct zero-inertia 1st-person/sniper aim, scroll-wheel sniper zoom, and 3rd-person standing turn (`src/mksf_aim.c`).
- **Done, 19 December:** a Windows launcher for each edition. It checks the player's disc, builds the game offline and keeps a memory card for the edition.
- **Done, 29 December:** [one launcher](launcher.md) for both editions on Windows and Linux, with everything above as settings.
- **Done, 29 December:** the dead and the blood of the retail game stay, if the player wants that ([fourteenth-run.md](fourteenth-run.md)).
- **Done, 22 December:** start a new game at any level, from the launcher or with `--option level=NAME` ([levels.md](levels.md)).
- Save states and custom key bindings remain open. Memory cards already support in-game saves.

## Phase 5: co-op with Stryker (parked)

The game is single-player. Co-op means a second player in the game's own code (spawning, control, camera, damage, the level scripts) and Kurtis Stryker as that player: a new model, textures and motions, since the disc has none of him. Parked until the player code is understood well enough to plan it. The May 1999 build, which lets you play as Jax or Sonya, may show how the engine handles more than one player character ([prototypes.md](prototypes.md#restoring-sonya-and-the-cut-levels), a guess).

## Phase 6. The May 1999 build, a second target

Playable since 17 December 2026.

Recompiles and runs headless (`tools/build_headless.py --target p1999`) and in the SDL3 window (`tools/build_play.py --target p1999`) with all four pinned regression runs (`movie-1200`, `title-6000`, `game-16000` with Jax, `sonya-16000` with Sonya) passing with all eight device models off. Facts are in [prototypes.md](prototypes.md#read-on-16-december-2026-the-disc-itself) and [disc-p1999.json](../data/disc-p1999.json).

Andrei described the prototype as “practically a whole different game” on 16 December. Retail remains the primary reference. Both builds now share the runtime and native replacements. The prototype uses its own [configuration](../config/p1999.json), [overlay table](../data/overlays-p1999.tsv) and per-build addresses in [the native glue](../src/).

- The disc volume dates this build to 11 May 1999. See [the disc evidence](prototypes.md#read-on-16-december-2026-the-disc-itself) for the earlier catalogue date and the differences between builds.
- **Its levels.** A normal game shows only the first. Fifteen start with `--option level=NAME`, most of them cut from the finished game, in states from finished to bare ([levels.md](levels.md#may-1999-prototype)). A sixteenth, a temple in Kashgar, has its geometry on the disc but not its textures.
- Sonya is playable in the prototype. Bringing characters or levels into retail remains [separate work](prototypes.md#restoring-sonya-and-the-cut-levels).
- **No game data.** The prototype is game data like the retail disc; players supply their own copy ([AGENTS.md](../AGENTS.md#never-commit-game-files)).

## Phase 7. End state, a true port

Set by Andrei on 18 December 2026. A recompilation with native libraries is the road, not the destination. The destination is a true port: Midway's game logic as readable native source that a person can maintain, extend and fix, with no generated recompiled code and no PlayStation device models in the shipping build. The disc still supplies the game's data; the code that runs is ours. This is the same end state as [OpenDemolition's](https://github.com/CodaLilitari/OpenDemolition/blob/main/docs/roadmap.md#end-state-a-true-port).

**The retail game's code is there since 29 December 2026** ([the port](port.md)):

- [x] **Name and map the game code.** Every function of its own has a name and a place in a file by subject: player, enemies, fights, levels, camera, menus, sound. 190 of its structures and 1,400 pieces of data have names.
- [x] **Replace the game's functions natively.** 1,855 are in C, 59 more have nothing left to do, two are the process kernel in `src/`. Each was compared with the original on captured calls and on made-up ones, and 58 whole runs come out the same.
- [x] **Replace the library functions that only compute.** The 54 that the game calls of libgte, libgpu and others are in C ([library.c](../port/library.c)), written from behaviour and compared with the originals ([how](https://github.com/CodaLilitari/psyq-recomp/blob/main/docs/port.md#the-libraries)).
- [x] **Track coverage honestly.** `tools/mksf_port.py coverage` counts what is in C, `check` says how much of each function a comparison went through, and [the port](port.md#how-it-was-compared) says what nothing compared.
- [ ] **Retire the scaffolding.** The recompiler is out of the retail build: it needs neither that nor a disc. Two things are still in the runtime. The models of the PlayStation's devices are switched off but compiled in, since the prototype and the comparison use the same runtime. And a run still goes by the console's clock, which only waits and native calls move on. A true port waits on the host's.
- [ ] **Play it.** From the first level to the last, by a person, with a gamepad and with a mouse.

**The prototype is next**, if Andrei wants it. It has 1,384 functions of its own. Many are the same as in retail but for the addresses in them, and `port/twins-p1999.tsv` is where the tools look for pairs. The same C can serve both there. Its menus, its fifteen levels and Sonya are its own.

Matching decompilation, C that compiles back to the original bytes, was an idea for where it helps. It was not needed: the comparison shows more directly whether a function does the same.

What comes easier now: co-op with Stryker (phase 5), since the player's code can be read and changed; options that mend [what the original gets wrong](mistakes.md); and speeds above the console's 30 frames a second, which need the game's own steps between two pictures.

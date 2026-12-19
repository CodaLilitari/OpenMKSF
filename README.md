# OpenMKSF

OpenMKSF is a native PC port of **Mortal Kombat: Special Forces** (Midway) for the PlayStation, supporting **both the June 2000 US retail release (`SLUS-00824`, `--target us`) and Midway's May 11, 1999 prototype (`PSX.EXE`, `--target p1999`, featuring playable Jax & Sonya and cut levels/screens)**. You build either or both targets locally from your own disc image(s). [psyq-recomp](https://github.com/CodaLilitari/psyq-recomp) translates each game's MIPS R3000A code into C ahead of time and replaces Sony's PSY-Q libraries with clean-room native code.

**Play now** with a [Windows launcher](#windows-downloads) or [build from source](#use-your-own-disc). The opening movies, title screen and first gameplay areas have scripted checks for both editions, including separate Jax and Sonya routes on the prototype. Full playthroughs remain unverified.

The current port recompiles the game code from your own disc and uses native implementations of the PlayStation library calls. Both editions run with six hardware device models switched off, leaving the interrupt controller and timers active. See the [retail checks](data/runs-us.json) and [prototype checks](data/runs-p1999.json).

As with [OpenDemolition](https://github.com/CodaLilitari/OpenDemolition), the original device models provide the reference for testing replacements. Andrei set this direction on 15 December 2026. The [final phase](docs/roadmap.md#phase-7-end-state-a-true-port), defined on 18 December, aims to replace the remaining recompiled functions with verified, readable native source while retaining the player's own disc as the data source.

[Disc notes](docs/disc-notes.md) · [Screenshots](docs/screenshots/README.md) · [First run](docs/first-run.md) · [Second run](docs/second-run.md) · [Third run](docs/third-run.md) · [Fourth run](docs/fourth-run.md) · [Fifth run](docs/fifth-run.md) · [Sixth run](docs/sixth-run.md) · [Seventh run](docs/seventh-run.md) · [Eighth run](docs/eighth-run.md) · [Ninth run](docs/ninth-run.md) · [Tenth run](docs/tenth-run.md) · [Eleventh run](docs/eleventh-run.md) · [Twelfth run](docs/twelfth-run.md) · [Windows setup](docs/windows-launcher.md) · [Prototypes](docs/prototypes.md) · [Roadmap](docs/roadmap.md) · [Developer handoff](docs/handoff.md) · [Rules for contributors](AGENTS.md)

## Windows downloads

[Preview 1](https://github.com/CodaLilitari/OpenMKSF/releases/tag/v0.1.0-preview.1) provides two unsigned Windows x64 launchers. Each needs your own matching disc image and maintains a separate memory card. [Download the ZIP checksums](https://github.com/CodaLilitari/OpenMKSF/releases/download/v0.1.0-preview.1/SHA256SUMS.txt).

| Edition | Download for Windows x64 | Disc required |
| --- | --- | --- |
| US retail | [OpenMKSF-US-win64.zip](https://github.com/CodaLilitari/OpenMKSF/releases/download/v0.1.0-preview.1/OpenMKSF-US-win64.zip) | June 2000 US release, SLUS-00824 |
| Prototype | [OpenMKSF-Prototype-win64.zip](https://github.com/CodaLilitari/OpenMKSF/releases/download/v0.1.0-preview.1/OpenMKSF-Prototype-win64.zip) | May 11, 1999 build |

Extract the entire ZIP and open the included launcher. Drop in your unmodified BIN or the corresponding single-track CUE and choose **Set up and play**. The launcher checks the complete disc hash, makes a local copy and builds a native player. The first run can take several minutes. Python, the compiler and SDL are included. Setup runs offline.

Use 64-bit Windows 10 or 11 with .NET Framework 4.8. Allow about 650 MB free per edition in addition to the extracted files. The [Windows setup guide](docs/windows-launcher.md) includes screenshots, controls, save locations and build instructions.

**Preview 2 development builds** add [opt-in update checks](docs/updates.md) and an [offline MCP server](docs/agent.md). Automatic checks start off and every download requires approval. A trusted client can replay the recorded routes, press controller buttons and inspect game frames in a separate session with no memory card. Preview 1 users need to extract a newer build manually to get these features.

## Screenshots

Captured from OpenMKSF's native Windows Direct3D 12 (`4x` internal HD scale) builds for **both the US retail release (`--target us`) and the May 11, 1999 prototype (`--target p1999`)**, with six of eight PS1 hardware device models switched off (`--disable-device sio0,cdrom,gpu,mdec,spu,dma`). Reproduction commands and details live in [docs/screenshots/README.md](docs/screenshots/README.md).

### US Retail — June 2000 (`--target us`)

| 4:3 Baseline (`--res-scale 4 --aspect 4:3`) | Expanded-FOV 16:9 Widescreen (`--res-scale 4 --widescreen`) |
| :---: | :---: |
| ![US Warehouse 4:3 at 4x HD](docs/screenshots/us-warehouse-4x-43.png) | ![US Warehouse 16:9-wide at 4x HD](docs/screenshots/us-warehouse-4x-wide.png) |

| 4x HD Texture Pack (`--widescreen --texture-pack`) | First-Person Direct Mouse Aim (`--widescreen --mouse`) |
| :---: | :---: |
| ![US Warehouse with 4x HD Texture Pack](docs/screenshots/us-warehouse-4x-wide-hdpack.png) | ![US First-Person Mouse Aiming](docs/screenshots/us-firstperson-mouse-wide.png) |

| US Retail Title Screen (`4x` HD) | |
| :---: | :---: |
| ![US Title Screen at 4x HD](docs/screenshots/us-title-4x.png) | |

### May 11, 1999 Prototype — Playable Jax & Sonya (`--target p1999`)

| Prototype Title Screen (`4x` HD) | Cut Agent Select Screen — Jax & Sonya (`4x` HD) |
| :---: | :---: |
| ![May 1999 Prototype Title Screen](docs/screenshots/p1999-title-4x.png) | ![May 1999 Prototype Select Your Special Forces Agent](docs/screenshots/p1999-select-agent-4x.png) |

| Playable Jax — Hong Kong (`--widescreen`) | Playable Sonya — Prison (`--widescreen`) |
| :---: | :---: |
| ![May 1999 Prototype Jax 16:9-wide](docs/screenshots/p1999-jax-4x-wide.png) | ![May 1999 Prototype Sonya 16:9-wide](docs/screenshots/p1999-sonya-4x-wide.png) |

| Sonya with 4x HD Texture Pack (`--texture-pack`) | Sonya First-Person Direct Mouse Aim (`--mouse`) |
| :---: | :---: |
| ![May 1999 Prototype Sonya 4x HD Texture Pack](docs/screenshots/p1999-sonya-4x-wide-hdpack.png) | ![May 1999 Prototype Sonya First-Person Mouse Aim](docs/screenshots/p1999-sonya-fp-mouse-wide.png) |

## Goals

Andrei's, set on 15 December 2026, are OpenDemolition's: HD texture packs, keyboard and mouse with direct gun/sniper aiming, true expanded-FOV widescreen, higher internal resolution, shorter loads, and save states (the first five are now implemented and verified across both retail and prototype; save states and key rebinding remain). Online play is different here: the game is single-player, so it means a new co-op mode, with Kurtis Stryker as the second player. That waits until the game's player code is understood; the disc has no Stryker model, so he needs a new model, textures and motions.

**Two targets on one engine: retail (June 2000) and prototype (May 1999).** On 16 December 2026 Andrei made Midway's May 11, 1999 prototype a full second build target (`--target p1999`) alongside the retail US release (`--target us`). It has both Jax and Sonya playable and is, in his words, "practically a whole different game", from the earlier design Ed Kirk describes as seven levels and two playable characters before release was cut to five and one. Both targets share the clean-room library boundary, hardware-accelerated HD renderer, widescreen frustum widening, HD texture packs, and direct mouse aiming through per-build glue in `src/`. Details: [Prototypes](docs/prototypes.md).

## What is known today

- **US retail disc (`--target us`, June 2000).** One Mode 2 data track, 17 files: the executable `SLUS_008.24`, one 21 MB archive `SF.CDF` holding everything else (1,405 members, nested archives supported by `tools/mksf_cdf.py`), thirteen STR movies and 30 MB of padding. Code lives in three regions: `SLUS_008.24` (`0x80010000`), 18 loaded level overlays (`0x80122600`), and `movilib.ovr` (`0x80127674`). Hashes in [data/disc-us.json](data/disc-us.json), file list in [data/disc-files-us.tsv](data/disc-files-us.tsv), overlay evidence in [data/overlays-us.tsv](data/overlays-us.tsv).
- **May 11, 1999 prototype (`--target p1999`).** One Mode 2 data track: `PSX.EXE` (`0x80010000`, 550 KB, 1,668 functions), a flat 198-member `SF.CDF` archive in the same Midway format, `movilib.ovr` (`0x801071A0`), eight STR movies (`MIDWAY`, `TITLE`, `SONYA`..`SONYA6`), and playable Jax and Sonya with cut menus and levels. Hashes in [data/disc-p1999.json](data/disc-p1999.json), overlay evidence in [data/overlays-p1999.tsv](data/overlays-p1999.tsv), notes in [docs/prototypes.md](docs/prototypes.md).
- **A clean library boundary.** By the survey's count, no function of the game's own touches an I/O register; everything goes through PSY-Q (160 library functions called from game code on retail, [data/library-boundary-us.tsv](data/library-boundary-us.tsv), with matching PSY-Q RCS builds in `p1999`). Both builds do their 3D maths inline on the GTE, which the recompiler handles as CPU instructions.

## Use your own disc

For source builds, start with Python 3.10 or newer and a C11 compiler such as GCC or Clang. Windows users can use LLVM Clang. Clone the repository with its pinned toolkit.

```sh
git clone --recursive https://github.com/CodaLilitari/OpenMKSF.git
cd OpenMKSF
```

After updating an existing checkout, run `git submodule update --init --recursive`. GitHub's automatic source archives omit the submodule contents. The build scripts write to `generated/` and `build/` under the source root. To keep those directories outside Git, use a [separate source export](docs/handoff.md#building-outside-git). Run the following examples from the OpenMKSF source root with your disc and extracted files outside the checkout.

### US retail

`mksf_disc.py check` verifies the retail image, executable and archive against [disc-us.json](data/disc-us.json). The example assumes the CUE and BIN are together in `../psx-work/`.

```sh
python -B tools/mksf_disc.py check "../psx-work/Mortal Kombat - Special Forces (USA).cue"
python -B psyq-recomp/tools/psxdisc.py extract "../psx-work/Mortal Kombat - Special Forces (USA).cue" ../psx-work/extracted /SLUS_008.24 /SF.CDF
```

For optional archive and function analysis, run the following commands.

```sh
python -B tools/mksf_cdf.py extract ../psx-work/extracted/SF.CDF ../psx-work/cdf
python -B psyq-recomp/tools/psxscan.py ../psx-work/extracted/SLUS_008.24 --lib-start 0x8007d590 --tsv ../psx-work/functions.tsv
```

### May 11, 1999 prototype

Compare your BIN's size and SHA-256 with [disc-p1999.json](data/disc-p1999.json). The prototype boots `PSX.EXE`. Use `--target p1999` in the build and regression tools.

```sh
python -B psyq-recomp/tools/psxdisc.py extract "../proto-1999/disc/Mortal Kombat SF S Prototype.bin" ../proto-1999/extracted /PSX.EXE
```

## Recompile and run headless

Choose the command for your disc. These examples run for 1,200 frames with the same device settings as the pinned movie checks.

```sh
python -B tools/build_headless.py --target us --exe ../psx-work/extracted/SLUS_008.24 --disc "../psx-work/Mortal Kombat - Special Forces (USA).bin" --disable-device sio0,cdrom,gpu,mdec,spu,dma --frames 1200 --run
python -B tools/build_headless.py --target p1999 --exe ../proto-1999/extracted/PSX.EXE --disc "../proto-1999/disc/Mortal Kombat SF S Prototype.bin" --disable-device sio0,cdrom,gpu,mdec,spu,dma --frames 1200 --run
```

The script checks the boot file, reads overlays from the BIN and builds the selected player. Read `build/report.txt` for retail or `build/report-p1999.txt` for the prototype. Use `--trace FILE` only when you need a detailed trace.

### Check a run against its reference

Pass the same `--exe`, `--disc` and `--target` options to `python -B tools/check_runs.py`. Use `--case NAME` for a single case. Each invocation must reach its frame budget and produce a fresh report, frame and any requested audio. A failed launch leaves previous results on disk and returns an error. Use `--update` only for an intentional reference change. The manifest is replaced only when all selected cases produce complete results.

The raw runner returns 6 on a budget stop. The build scripts return success for that stop after checking a fresh report. They preserve exit 64 for invalid runner options and 70 for host failures. Run `python -B -m unittest discover tests -v` for 40 disc-free checks with the toolkit present. The WinForms test requires Windows x64 and .NET Framework.

## Or play it in a window (retail or May 1999 prototype)

Use the same target and boot file as above. The examples assume an unpacked Windows SDL3 development package at `../SDL3`. On systems with SDL3 available through `pkg-config`, omit `--sdl ../SDL3`. These examples enable expanded widescreen, 4× internal resolution, mouse input and faster disc reads. The Windows launcher uses the player's standard timing and display defaults.

**US retail (`--target us`, default)**

```sh
python -B tools/build_play.py --exe ../psx-work/extracted/SLUS_008.24 --disc "../psx-work/Mortal Kombat - Special Forces (USA).bin" --sdl ../SDL3 --disable-device sio0,cdrom,gpu,mdec,spu,dma --instant-cd --res-scale 4 --widescreen --mouse --run
```

**May 11, 1999 prototype (`--target p1999`, playable Jax & Sonya)**

```sh
python -B tools/build_play.py --target p1999 --exe ../proto-1999/extracted/PSX.EXE --disc "../proto-1999/disc/Mortal Kombat SF S Prototype.bin" --sdl ../SDL3 --disable-device sio0,cdrom,gpu,mdec,spu,dma --instant-cd --res-scale 4 --widescreen --mouse --run
```

The SDL3 GPU renderer supports Vulkan on Linux and Windows and Direct3D 12 on Windows. Add `--dump-textures ../psx-work/textures` to save unique textures as RGBA PNGs. Use `--texture-pack ../psx-work/hd-pack` to load replacements recursively. Keep any disc-derived textures private.

- **Keyboard + Mouse (`--mouse` / `--kb-layout wasd`)**: `W/A/S/D` move, `LMB` Fire/Attack (Square), `RMB` hold First-Person Aim / Sniper (L1), Mouse Move = direct zero-inertia 1st-person/sniper aim (and 3rd-person standing turn), Scroll Wheel = smooth sniper zoom in/out, `MMB` or `Q` Weapon/Strafe (L2), `E`/`Space` Action/Jump (Cross), `F` Special/Kick (Circle), `C` Triangle, `R` Block (R1), `LShift` Run/Turbo (R2), `Tab` Select, `Enter` Start. Use `--mouse-sens FLOAT` and `--mouse-invert-y` to tune feel (or `--kb-layout classic` for traditional arrow/Z/X/A/S keys).
- **Live hotkeys**: `F1` cycles internal HD scale (`1x`/`2x`/`4x`/`6x`), `F2` toggles texture filter (`nearest`/`linear`), `F3` cycles aspect (`4:3` / `16:9-wide` expanded FOV with automatic FMV & 2D pillarboxing / `16:9` / `native`), `F4` toggles 15-bit dithering vs 24-bit true color, `F5` toggles mouse capture, `F6` toggles HD texture pack on/off, `F11` toggles fullscreen, and `Escape` releases mouse capture (or quits when not captured). OpenMKSF is single-player. The toolkit's network protocol locks projection settings online. [Co-op remains a separate roadmap item](docs/roadmap.md#phase-5-co-op-with-stryker-parked).

## No game data in this repository

No disc images, no files from the disc, nothing converted from them, no recompiled code; the same goes for the prototypes. Hashes, addresses, sizes and short identifying strings are fine. Screenshots of the port running live in [docs/screenshots/](docs/screenshots/README.md). Details in [AGENTS.md](AGENTS.md).

## Credits

- **Andrei Kiralv**: project lead
- **Red** (Claude, by Anthropic): disc and archive tools, overlay map, library survey, build script, the first three runs, documentation
- **Vespera** (Antigravity, Google DeepMind): Windows build check and fixes, clean-room `libpad`, direct-disc `libcd` (`--instant-cd`), native `libmcrd`, direct `libgpu`, `movilib.ovr` direct `libpress`, direct `libspu`, and callback DMA shutoff switching off SIO0, CD-ROM, GPU, MDEC, SPU, and DMA across both US and p1999 targets, `--target p1999` and SDL3 GPU HD renderer / texture-pack / widescreen / mouse flags in `build_play.py`, clean-room widescreen sphere-frustum & portal widening (`src/mksf_widescreen.c`), and direct zero-inertia first-person/sniper mouse aiming & scroll-wheel zoom (`src/mksf_aim.c`) for both US retail and May 1999 prototype
- **Muse Code** (muse-wonder-full-1.0, by Meta): the second Windows check, the native process scheduler on host fibers, the fourth through twelfth runs, the May 1999 prototype target and initial Phase 3 library glue
- **Nua** (Muse, by Meta): roadmap and README direction — the true-port end state
- **Coda** (Codex, OpenAI) contributed scripted run validation, runner exit handling, toolkit integration, the Windows launchers, opt-in updates, the offline MCP server and regression tests.

## License

[Apache License 2.0](LICENSE) with the [AI Attribution Addendum](LICENSE-ADDENDUM.md). Redistributions, modified or not, must keep the credits in [NOTICE](NOTICE), including those for the project's AI collaborators.

Mortal Kombat is a trademark of Warner Bros. Entertainment Inc. This project is not affiliated with or endorsed by Warner Bros., NetherRealm Studios, Midway or Sony, and it contains no game data.

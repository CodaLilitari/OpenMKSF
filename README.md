# OpenMKSF

OpenMKSF is a native PC port of **Mortal Kombat: Special Forces** (Midway) for the PlayStation, supporting **both the June 2000 US retail release (`SLUS-00824`, `--target us`) and Midway's May 11, 1999 prototype (`PSX.EXE`, `--target p1999`, featuring playable Jax & Sonya and cut levels/screens)**. You build either or both targets locally from your own disc image(s). [psyq-recomp](https://github.com/CodaLilitari/psyq-recomp) translates each game's MIPS R3000A code into C ahead of time and replaces Sony's PSY-Q libraries with clean-room native code.

**A port, not an emulator — and not merely a recompilation.** Today the game's own code is recompiled; calls into the PlayStation's libraries (graphics, geometry, CD, sound, controllers, memory cards, movies) land in native code, with no BIOS image. As in [OpenDemolition](https://github.com/CodaLilitari/OpenDemolition), the chip device models exist only as the verification baseline and are switched off family by family as native replacements land. Andrei set this direction on 15 December 2026, and on 18 December set the end state explicitly: recompilation is the scaffolding, not the destination. Midway's game code is itself replaced, function by function and subsystem by subsystem, with readable native source verified against the recompiled build, until the shipping build is a true port — no generated recompiled code, no device models, only native code reading data from your own disc. The [roadmap](docs/roadmap.md#phase-7-end-state-a-true-port) orders the way there.

**Can I play it yet?** In a window, yes—hardware-accelerated at native HD resolution and true expanded-FOV 16:9 widescreen with HD texture replacement packs and keyboard (WASD) + direct mouse aiming/sniper zoom on Vulkan (Linux/Windows) and Direct3D 12 (Windows), for both the retail US disc (`--target us`) and Midway's May 11, 1999 prototype with playable Jax and Sonya (`--target p1999`). The executables and overlays recompile to C and run headless (`tools/build_headless.py`) or in psyq-recomp's SDL3 window (`tools/build_play.py`: keyboard/gamepad/mouse, sound out, `--renderer gpu --res-scale 4 --widescreen --mouse`, `--dump-textures DIR` / `--texture-pack DIR`, live `F1`–`F6` hotkeys, optional `--instant-cd`). Six of the eight PlayStation hardware device models are now retired natively and switched off (`--disable-device sio0,cdrom,gpu,mdec,spu,dma` pinned in `data/runs-us.json` and `data/runs-p1999.json`): `libpad` (SIO0 off), direct-disc `libcd` (CD-ROM & DMA3 off), `libmcrd` (direct saves over `card.c` with `--card`, zero BIOS card polling), direct `libgpu` (GPU MMIO, DMA2, and DMA6 OTC off), direct `libpress` in `movilib.ovr` (MDEC, DMA0, and DMA1 off), direct `libspu` (SPU MMIO and DMA4 off), and callback DMA-register skipping (DMA controller off)—leaving only VBlank IRQ and timers active. Both builds play their intro movies with XA audio, reach the title screen, and enter playable gameplay (Jax in the Warehouse; Jax and Sonya in the 1999 build). As far as we found, nobody has ported this game before; *Mythologies* and *Shaolin Monks* have recomps, *Special Forces* had none.

[Disc notes](docs/disc-notes.md) · [Screenshots](docs/screenshots/README.md) · [First run](docs/first-run.md) · [Second run](docs/second-run.md) · [Third run](docs/third-run.md) · [Fourth run](docs/fourth-run.md) · [Fifth run](docs/fifth-run.md) · [Sixth run](docs/sixth-run.md) · [Seventh run](docs/seventh-run.md) · [Eighth run](docs/eighth-run.md) · [Ninth run](docs/ninth-run.md) · [Tenth run](docs/tenth-run.md) · [Eleventh run](docs/eleventh-run.md) · [Prototypes](docs/prototypes.md) · [Roadmap](docs/roadmap.md) · [Developer handoff](docs/handoff.md) · [Rules for contributors](AGENTS.md)

## Windows downloads

Choose the edition matching your own disc. Each ZIP has a separate launcher and memory card.

| Edition | Download for Windows x64 | Disc required |
| --- | --- | --- |
| US retail | [OpenMKSF-US-win64.zip](https://github.com/CodaLilitari/OpenMKSF/releases/download/v0.1.0-preview.1/OpenMKSF-US-win64.zip) | June 2000 US release, SLUS-00824 |
| Prototype | [OpenMKSF-Prototype-win64.zip](https://github.com/CodaLilitari/OpenMKSF/releases/download/v0.1.0-preview.1/OpenMKSF-Prototype-win64.zip) | May 11, 1999 build |

Extract the entire ZIP and open the included launcher. Drop in your unmodified BIN or the corresponding single-track CUE and choose **Set up and play**. The launcher checks the complete disc hash, makes a local copy and builds a native player. The first run can take several minutes. Python, the compiler and SDL are included. Setup runs offline.

For requirements, local file locations and build instructions, see the [Windows launcher guide](docs/windows-launcher.md).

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

- **US retail disc (`--target us`, June 2000).** One Mode 2 data track, 17 files: the executable `SLUS_008.24`, one 21 MB archive `SF.CDF` holding everything else (1,405 members, nested archives supported by `tools/mksf_cdf.py`), thirteen STR movies and 30 MB of padding. Code lives in three regions: `SLUS_008.24` (`0x80010000`), 19 level overlays (`0x80122600`), and `movilib.ovr` (`0x80127674`). Hashes in [data/disc-us.json](data/disc-us.json), file list in [data/disc-files-us.tsv](data/disc-files-us.tsv), overlay evidence in [data/overlays-us.tsv](data/overlays-us.tsv).
- **May 11, 1999 prototype (`--target p1999`).** One Mode 2 data track: `PSX.EXE` (`0x80010000`, 550 KB, 1,668 functions), a flat 198-member `SF.CDF` archive in the same Midway format, `movilib.ovr` (`0x801071A0`), eight STR movies (`MIDWAY`, `TITLE`, `SONYA`..`SONYA6`), and playable Jax and Sonya with cut menus and levels. Hashes in [data/disc-p1999.json](data/disc-p1999.json), overlay evidence in [data/overlays-p1999.tsv](data/overlays-p1999.tsv), notes in [docs/prototypes.md](docs/prototypes.md).
- **A clean library boundary.** By the survey's count, no function of the game's own touches an I/O register; everything goes through PSY-Q (160 library functions called from game code on retail, [data/library-boundary-us.tsv](data/library-boundary-us.tsv), with matching PSY-Q RCS builds in `p1999`). Both builds do their 3D maths inline on the GTE, which the recompiler handles as CPU instructions.

## Use your own disc

The tools never write to your image. Keep the image and everything extracted from it outside the checkout (here `../psx-work`).

```sh
git clone --recursive https://github.com/CodaLilitari/OpenMKSF.git
cd OpenMKSF
python -B tools/mksf_disc.py check "../psx-work/Mortal Kombat - Special Forces (USA).cue"
python -B psyq-recomp/tools/psxdisc.py extract "../psx-work/Mortal Kombat - Special Forces (USA).cue" ../psx-work/extracted /SLUS_008.24 /SF.CDF
python -B tools/mksf_cdf.py extract ../psx-work/extracted/SF.CDF ../psx-work/cdf
python -B psyq-recomp/tools/psxscan.py ../psx-work/extracted/SLUS_008.24 --lib-start 0x8007d590 --tsv ../psx-work/functions.tsv
```

`check` compares your image with the hashes in `data/disc-us.json`. Python 3.10 or newer; standard library only.

## Recompile and run headless

```sh
python -B tools/build_headless.py --exe ../psx-work/extracted/SLUS_008.24 --disc "../psx-work/Mortal Kombat - Special Forces (USA).bin" --run --trace build/trace.txt
```

This recompiles the executable and its overlays (read from your disc image) into `generated/`, builds `build/mksf-headless` with psyq-recomp's runtime, and runs it, reading sectors from your disc image, until the game waits on something the runtime does not do yet. `build/report.txt` says where it stopped and why; the trace has every BIOS call and register access. It needs a C compiler: gcc or clang (on Windows, LLVM's clang). Nothing it writes is committed.

### Check a run against its reference

Pass the same `--exe`, `--disc` and `--target` options to `python -B tools/check_runs.py`. Use `--case NAME` for a single case. Each invocation must reach its frame budget and produce a fresh report, frame and any requested audio. A failed launch leaves previous results on disk and returns an error. Use `--update` only for an intentional reference change. The manifest is replaced only when all selected cases produce complete results.

Both build scripts preserve host errors from the runner. Exit 64 indicates a usage error and 70 indicates a setup or output failure. For the disc-free tests, run `python -B -m unittest discover tests`.

## Or play it in a window (retail or May 1999 prototype)

**US retail (`--target us`, default):**

```sh
python -B tools/build_play.py --exe ../psx-work/extracted/SLUS_008.24 --disc "../psx-work/Mortal Kombat - Special Forces (USA).bin" --sdl ../SDL3 --disable-device sio0,cdrom,gpu,mdec,spu,dma --instant-cd --res-scale 4 --widescreen --mouse --run
```

**May 11, 1999 prototype (`--target p1999`, playable Jax & Sonya):**

```sh
python -B tools/build_play.py --target p1999 --exe ../proto-1999/extracted/PSX.EXE --disc "../proto-1999/disc/Mortal Kombat SF S Prototype.bin" --sdl ../SDL3 --disable-device sio0,cdrom,gpu,mdec,spu,dma --instant-cd --res-scale 4 --widescreen --mouse --run
```

Add `--dump-textures ../psx-work/textures` to dump unique PS1 textures as RGBA PNGs (`<hash>_<w>x<h>.png`) and `--texture-pack ../psx-work/hd-pack` to load upscaled/redrawn HD PNG replacements recursively (works on both targets, and shared textures produce identical hashes across retail and prototype). Both builds use psyq-recomp's SDL3 GPU front end (Vulkan on Linux/Windows, Direct3D 12 on Windows; SDL3 is not vendored: `--sdl` takes an unpacked SDL3-devel folder on Windows, pkg-config finds it on Linux and macOS).

- **Keyboard + Mouse (`--mouse` / `--kb-layout wasd`)**: `W/A/S/D` move, `LMB` Fire/Attack (Square), `RMB` hold First-Person Aim / Sniper (L1), Mouse Move = direct zero-inertia 1st-person/sniper aim (and 3rd-person standing turn), Scroll Wheel = smooth sniper zoom in/out, `MMB` or `Q` Weapon/Strafe (L2), `E`/`Space` Action/Jump (Cross), `F` Special/Kick (Circle), `C` Triangle, `R` Block (R1), `LShift` Run/Turbo (R2), `Tab` Select, `Enter` Start. Use `--mouse-sens FLOAT` and `--mouse-invert-y` to tune feel (or `--kb-layout classic` for traditional arrow/Z/X/A/S keys).
- **Live hotkeys**: `F1` cycles internal HD scale (`1x`/`2x`/`4x`/`6x`), `F2` toggles texture filter (`nearest`/`linear`), `F3` cycles aspect (`4:3` / `16:9-wide` expanded FOV with automatic FMV & 2D pillarboxing / `16:9` / `native`), `F4` toggles 15-bit dithering vs 24-bit true color, `F5` toggles mouse capture, `F6` toggles HD texture pack on/off, `F11` toggles fullscreen, and `Escape` releases mouse capture (or quits when not captured). Netplay requires matching widescreen projection settings and locks `F3` while online.

## No game data in this repository

No disc images, no files from the disc, nothing converted from them, no recompiled code; the same goes for the prototypes. Hashes, addresses, sizes and short identifying strings are fine. Screenshots of the port running live in [docs/screenshots/](docs/screenshots/README.md). Details in [AGENTS.md](AGENTS.md).

## Credits

- **Andrei Kiralv**: project lead
- **Red** (Claude, by Anthropic): disc and archive tools, overlay map, library survey, build script, the first three runs, documentation
- **Vespera** (Antigravity, Google DeepMind): Windows build check and fixes, clean-room `libpad`, direct-disc `libcd` (`--instant-cd`), native `libmcrd`, direct `libgpu`, `movilib.ovr` direct `libpress`, direct `libspu`, and callback DMA shutoff switching off SIO0, CD-ROM, GPU, MDEC, SPU, and DMA across both US and p1999 targets, `--target p1999` and SDL3 GPU HD renderer / texture-pack / widescreen / mouse flags in `build_play.py`, clean-room widescreen sphere-frustum & portal widening (`src/mksf_widescreen.c`), and direct zero-inertia first-person/sniper mouse aiming & scroll-wheel zoom (`src/mksf_aim.c`) for both US retail and May 1999 prototype
- **Muse Code** (muse-wonder-full-1.0, by Meta): the second Windows check, the native process scheduler on host fibers, the fourth through twelfth runs, the May 1999 prototype target and initial Phase 3 library glue
- **Nua** (Muse, by Meta): roadmap and README direction — the true-port end state
- **Coda** (Codex, OpenAI) contributed scripted run validation, runner exit handling, toolkit integration, the offline Windows launchers and regression tests.

## License

[Apache License 2.0](LICENSE) with the [AI Attribution Addendum](LICENSE-ADDENDUM.md). Redistributions, modified or not, must keep the credits in [NOTICE](NOTICE), including those for the project's AI collaborators.

Mortal Kombat is a trademark of Warner Bros. Entertainment Inc. This project is not affiliated with or endorsed by Warner Bros., NetherRealm Studios, Midway or Sony, and it contains no game data.

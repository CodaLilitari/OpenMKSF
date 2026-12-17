# OpenMKSF

OpenMKSF is a native PC port in the making of **Mortal Kombat: Special Forces** (Midway, 2000) for the PlayStation. You will build it locally from your own US disc (SLUS-00824). [psyq-recomp](https://github.com/CodaLilitari/psyq-recomp) will translate the game's MIPS code into C ahead of time and replace Sony's PSY-Q libraries with native code.

**A port, not an emulator.** The game's own code is recompiled; calls into the PlayStation's libraries (graphics, geometry, CD, sound, controllers, memory cards, movies) land in native code, with no BIOS image. As in [OpenDemolition](https://github.com/CodaLilitari/OpenDemolition), the first build will run the libraries recompiled over models of the console's chips: that build is the baseline the native code is checked against, not the product. Andrei set this direction on 15 December 2026.

**Can I play it yet?** In a window, yes—hardware-accelerated at native HD resolution and true expanded-FOV 16:9 widescreen with HD texture replacement packs and keyboard (WASD) + direct mouse aiming/sniper zoom on Vulkan (Linux/Windows) and Direct3D 12 (Windows), for both the retail US disc (`--target us`) and Midway's May 11, 1999 prototype with playable Jax and Sonya (`--target p1999`). The executables and overlays recompile to C and run headless (`tools/build_headless.py`) or in psyq-recomp's SDL3 window (`tools/build_play.py`: keyboard/gamepad/mouse, sound out, `--renderer gpu --res-scale 4 --widescreen --mouse`, `--dump-textures DIR` / `--texture-pack DIR`, live `F1`–`F6` hotkeys, optional `--instant-cd`). Six of the eight PlayStation hardware device models are now retired natively and switched off (`--disable-device sio0,cdrom,gpu,mdec,spu,dma` pinned in `data/runs-us.json` and `data/runs-p1999.json`): `libpad` (SIO0 off), direct-disc `libcd` (CD-ROM & DMA3 off), `libmcrd` (direct saves over `card.c` with `--card`, zero BIOS card polling), direct `libgpu` (GPU MMIO, DMA2, and DMA6 OTC off), direct `libpress` in `movilib.ovr` (MDEC, DMA0, and DMA1 off), direct `libspu` (SPU MMIO and DMA4 off), and callback DMA-register skipping (DMA controller off)—leaving only VBlank IRQ and timers active. Both builds play their intro movies with XA audio, reach the title screen, and enter playable gameplay (Jax in the Warehouse; Jax and Sonya in the 1999 build). As far as we found, nobody has ported this game before; *Mythologies* and *Shaolin Monks* have recomps, *Special Forces* had none.

[Disc notes](docs/disc-notes.md) · [Screenshots](docs/screenshots/README.md) · [First run](docs/first-run.md) · [Second run](docs/second-run.md) · [Third run](docs/third-run.md) · [Fourth run](docs/fourth-run.md) · [Fifth run](docs/fifth-run.md) · [Sixth run](docs/sixth-run.md) · [Seventh run](docs/seventh-run.md) · [Eighth run](docs/eighth-run.md) · [Ninth run](docs/ninth-run.md) · [Tenth run](docs/tenth-run.md) · [Eleventh run](docs/eleventh-run.md) · [Prototypes](docs/prototypes.md) · [Roadmap](docs/roadmap.md) · [Developer handoff](docs/handoff.md) · [Rules for contributors](AGENTS.md)

## Screenshots

Captured from OpenMKSF's native Windows Direct3D 12 (`4x` internal HD scale) builds with six of eight PS1 hardware device models switched off (`--disable-device sio0,cdrom,gpu,mdec,spu,dma`). Reproduction commands and details live in [docs/screenshots/README.md](docs/screenshots/README.md).

| 4:3 Baseline (`--res-scale 4 --aspect 4:3`) | Expanded-FOV 16:9 Widescreen (`--res-scale 4 --widescreen`) |
| :---: | :---: |
| ![US Warehouse 4:3 at 4x HD](docs/screenshots/us-warehouse-4x-43.png) | ![US Warehouse 16:9-wide at 4x HD](docs/screenshots/us-warehouse-4x-wide.png) |

| 4x HD Texture Pack (`--widescreen --texture-pack`) | First-Person Direct Mouse Aim (`--widescreen --mouse`) |
| :---: | :---: |
| ![US Warehouse with 4x HD Texture Pack](docs/screenshots/us-warehouse-4x-wide-hdpack.png) | ![US First-Person Mouse Aiming](docs/screenshots/us-firstperson-mouse-wide.png) |

| US Retail Title Screen (`4x` HD) | May 11, 1999 Prototype — Playable Sonya (`--target p1999 --widescreen`) |
| :---: | :---: |
| ![US Title Screen at 4x HD](docs/screenshots/us-title-4x.png) | ![May 1999 Prototype Sonya 16:9-wide](docs/screenshots/p1999-sonya-4x-wide.png) |

## Goals

Andrei's, set on 15 December 2026, are OpenDemolition's: HD texture packs, keyboard and mouse, and general quality of life (widescreen, higher resolution, save states, shorter loads). Mouse aiming will need glue of its own for the guns and the sniper zoom, as mouse steering did in OpenDemolition. Online play is different here: the game is single-player, so it means a new co-op mode, with Kurtis Stryker as the second player. That waits until the game's player code is understood; the disc has no Stryker model, so he needs a new model, textures and motions.

**A second game, later.** On 16 December 2026 Andrei agreed to Midway's May 10, 1999 prototype as a second target on the same engine. It has Sonya playable and is, in his words, "practically a whole different game", from the design Ed Kirk describes as seven levels and two playable characters before the release was cut to five and one. The 2000 release stays the target and the reference; the 1999 build follows once the retail game runs, with its own copy supplied by you, like the disc. What is known and what will differ: [Prototypes](docs/prototypes.md).

## What is known today

- **The disc.** One Mode 2 data track, 17 files: the executable `SLUS_008.24`, one 21 MB archive `SF.CDF` holding everything else, thirteen STR movies and 30 MB of padding. Hashes in [data/disc-us.json](data/disc-us.json), the file list in [data/disc-files-us.tsv](data/disc-files-us.tsv).
- **The archive.** `SF.CDF` is Midway's own format: a table of 20-byte records, with archives inside archives, 1,405 members in all ([disc notes](docs/disc-notes.md#sfcdf), [data/cdf-us.tsv](data/cdf-us.tsv)). `tools/mksf_cdf.py` lists and extracts it.
- **Code in three places.** The executable (loaded at `0x80010000`), the level overlays, which load at `0x80122600`, and a movie overlay at `0x80127674`. Both addresses were worked out from the code; [data/overlays-us.tsv](data/overlays-us.tsv) has the evidence for each file.
- **A clean library boundary.** By the survey's count, no function of the game's own touches an I/O register; everything goes through PSY-Q. 160 library functions are called from game code ([data/library-boundary-us.tsv](data/library-boundary-us.tsv)). The game does its 3D maths inline on the GTE (1,764 instructions in 66 functions), which the recompiler handles as CPU instructions.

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

## Or play it in a window

```sh
python -B tools/build_play.py --exe ../psx-work/extracted/SLUS_008.24 --disc "../psx-work/Mortal Kombat - Special Forces (USA).bin" --sdl ../SDL3 --disable-device sio0,cdrom,gpu,mdec,spu,dma --instant-cd --res-scale 4 --widescreen --mouse --run
```

Add `--target p1999` (with `--exe ../proto-1999/extracted/PSX.EXE --disc "...Prototype.bin"`) to build and play the May 1999 prototype. Add `--dump-textures ../psx-work/textures` to dump unique PS1 textures as RGBA PNGs (`<hash>_<w>x<h>.png`) and `--texture-pack ../psx-work/hd-pack` to load upscaled/redrawn HD PNG replacements recursively. The same build uses psyq-recomp's SDL3 GPU front end (Vulkan on Linux/Windows, Direct3D 12 on Windows; SDL3 is not vendored: `--sdl` takes an unpacked SDL3-devel folder on Windows, pkg-config finds it on Linux and macOS).

- **Keyboard + Mouse (`--mouse` / `--kb-layout wasd`)**: `W/A/S/D` move, `LMB` Fire/Attack (Square), `RMB` hold First-Person Aim / Sniper (L1), Mouse Move = direct zero-inertia 1st-person/sniper aim (and 3rd-person standing turn), Scroll Wheel = smooth sniper zoom in/out, `MMB` or `Q` Weapon/Strafe (L2), `E`/`Space` Action/Jump (Cross), `F` Special/Kick (Circle), `C` Triangle, `R` Block (R1), `LShift` Run/Turbo (R2), `Tab` Select, `Enter` Start. Use `--mouse-sens FLOAT` and `--mouse-invert-y` to tune feel (or `--kb-layout classic` for traditional arrow/Z/X/A/S keys).
- **Live hotkeys**: `F1` cycles internal HD scale (`1x`/`2x`/`4x`/`6x`), `F2` toggles texture filter (`nearest`/`linear`), `F3` cycles aspect (`4:3` / `16:9-wide` expanded FOV with automatic FMV & 2D pillarboxing / `16:9` / `native`), `F4` toggles 15-bit dithering vs 24-bit true color, `F5` toggles mouse capture, `F6` toggles HD texture pack on/off, `F11` toggles fullscreen, and `Escape` releases mouse capture (or quits when not captured).

## No game data in this repository

No disc images, no files from the disc, nothing converted from them, no recompiled code; the same goes for the prototypes. Hashes, addresses, sizes and short identifying strings are fine. Screenshots of the port running live in [docs/screenshots/](docs/screenshots/README.md). Details in [AGENTS.md](AGENTS.md).

## Credits

- **Andrei Kiralv**: project lead
- **Red** (Claude, by Anthropic): disc and archive tools, overlay map, library survey, build script, the first three runs, documentation
- **Vespera** (Antigravity, Google DeepMind): Windows build check and fixes, clean-room `libpad`, direct-disc `libcd` (`--instant-cd`), native `libmcrd`, direct `libgpu`, `movilib.ovr` direct `libpress`, direct `libspu`, and callback DMA shutoff switching off SIO0, CD-ROM, GPU, MDEC, SPU, and DMA across both US and p1999 targets, `--target p1999` and SDL3 GPU HD renderer / texture-pack / widescreen / mouse flags in `build_play.py`, clean-room widescreen sphere-frustum & portal widening (`src/mksf_widescreen.c`), and direct zero-inertia first-person/sniper mouse aiming & scroll-wheel zoom (`src/mksf_aim.c`) for both US retail and May 1999 prototype
- **Muse Code** (muse-wonder-full-1.0, by Meta): the second Windows check, the native process scheduler on host fibers, the fourth through twelfth runs, the May 1999 prototype target and initial Phase 3 library glue

## License

[Apache License 2.0](LICENSE) with the [AI Attribution Addendum](LICENSE-ADDENDUM.md). Redistributions, modified or not, must keep the credits in [NOTICE](NOTICE), including those for the project's AI collaborators.

Mortal Kombat is a trademark of Warner Bros. Entertainment Inc. This project is not affiliated with or endorsed by Warner Bros., NetherRealm Studios, Midway or Sony, and it contains no game data.

# OpenMKSF

A native PC port of *Mortal Kombat: Special Forces* for PlayStation. **Bring your own disc image.** The launcher checks it and builds the game from it on your computer.

## Windows downloads

**Windows x64** · [Preview 3 release notes](https://github.com/CodaLilitari/OpenMKSF/releases/tag/v0.1.0-preview.3)

**[Download US retail (ZIP)](https://github.com/CodaLilitari/OpenMKSF/releases/download/v0.1.0-preview.3/OpenMKSF-US-win64.zip)**<br>
June 2000 · SLUS-00824<br>
Open `OpenMKSF-US.exe`

**[Download prototype (ZIP)](https://github.com/CodaLilitari/OpenMKSF/releases/download/v0.1.0-preview.3/OpenMKSF-Prototype-win64.zip)**<br>
May 11, 1999 · Play as Jax or Sonya<br>
Open `OpenMKSF-Prototype.exe`

[ZIP checksums](https://github.com/CodaLilitari/OpenMKSF/releases/download/v0.1.0-preview.3/SHA256SUMS.txt) · [Build from source](#use-your-own-disc)

### One-time setup

1. **Extract the entire ZIP** into its own folder. Double-click the EXE beside the `app` folder.
2. **Choose your disc.** Click **Browse** or drop your raw BIN onto the launcher. A single-track MODE2/2352 CUE also works with its BIN alongside it.
3. **Click Set up and play.** Allow a few minutes for the local build. The game starts automatically.

**Next time, double-click the same EXE.** Each edition keeps its own disc copy and memory card.

[Setup guide](https://github.com/CodaLilitari/OpenMKSF/blob/v0.1.0-preview.3/docs/windows-launcher.md) · [Screenshots](#screenshots)

<p align="center">
  <img src="https://raw.githubusercontent.com/CodaLilitari/OpenMKSF/v0.1.0-preview.3/docs/launcher-us.png" width="360" alt="Preview 3's US retail launcher with green Set up and play button">
  <img src="https://raw.githubusercontent.com/CodaLilitari/OpenMKSF/v0.1.0-preview.3/docs/launcher-p1999.png" width="360" alt="Preview 3's May 1999 prototype launcher with amber Set up and play button">
</p>

Use 64-bit Windows 10 or 11 with .NET Framework 4.8. Allow about 650 MB of working space per edition in addition to the extracted files. Both unsigned ZIPs include Python, the compiler and SDL. Setup works offline without a terminal.

**Pick a level.** Once the game is set up, open **Level select** in the `app` folder. [All 18 levels of the finished game and all 15 of the prototype](docs/levels.md) are there, most of the prototype's never released.

**Coming from an earlier preview?** [Back up your save](https://github.com/CodaLilitari/OpenMKSF/blob/v0.1.0-preview.3/docs/windows-launcher.md#saves-and-recovery), extract Preview 3 into a fresh folder and open its EXE. It rebuilds the game from your existing local disc copy. From Preview 2, **Check Now** in its setup window does the same.

[Automatic checks](https://github.com/CodaLilitari/OpenMKSF/blob/v0.1.0-preview.3/docs/updates.md) start off and each download needs approval. Use **Check Now** for a single check. Developers can also [drive an offline MCP session](https://github.com/CodaLilitari/OpenMKSF/blob/v0.1.0-preview.3/docs/agent.md) after setup.

## Next: v0.2.0

**One launcher for both editions, on Windows and Linux.** It has settings for the picture, the controls and the game, the levels of both editions, and two new options: the dead stay where they fell, and blood stays on the floor. It is finished here and not released yet. [The launcher](docs/launcher.md) · [What a fight leaves behind](docs/fourteenth-run.md)

<p align="center">
  <img src="docs/screenshots/launcher-ready.png" width="360" alt="The new launcher, with a tab for each edition">
  <img src="docs/screenshots/launcher-picture.png" width="360" alt="The new launcher's picture settings">
</p>

## Screenshots

[See the setup steps and gameplay gallery](docs/screenshots/README.md). The gameplay examples below were captured in December with Direct3D 12 at 4× internal resolution. They show optional widescreen and texture packs. The launcher starts at 4:3.

### US Retail — June 2000 (`--target us`)

**Original 4:3 view** · Title screen and Warehouse (`--res-scale 4 --aspect 4:3`)

<p align="center">
  <img src="docs/screenshots/us-title-4x.png" width="360" alt="US retail title screen">
  <img src="docs/screenshots/us-warehouse-4x-43.png" width="360" alt="Jax in the Warehouse at 4:3">
</p>

**Expanded 16:9 view** · The same Warehouse frame with `--widescreen`

<p align="center">
  <img src="docs/screenshots/us-warehouse-4x-wide.png" width="724" alt="Expanded field of view showing more of the Warehouse on both sides">
</p>

**Optional features** · 4× HD textures (`--texture-pack`) and first-person aiming (`--mouse`)

<p align="center">
  <img src="docs/screenshots/us-warehouse-4x-wide-hdpack.png" width="360" alt="Warehouse with the 4× HD texture pack">
  <img src="docs/screenshots/us-firstperson-mouse-wide.png" width="360" alt="Jax aiming in first person with the mouse">
</p>

**Eighteen levels** · Every one of them can be [started directly](docs/levels.md#us-retail) from the level list

<p align="center">
  <img src="docs/screenshots/us-levels.jpg" width="724" alt="Jax in the eighteen levels of the retail game, from the Warehouse to the last fight in Outworld">
</p>

### May 11, 1999 Prototype — Playable Jax & Sonya (`--target p1999`)

**Prototype menus** · Title screen and the agent selection screen cut from retail

<p align="center">
  <img src="docs/screenshots/p1999-title-4x.png" width="360" alt="May 1999 prototype title screen">
  <img src="docs/screenshots/p1999-select-agent-4x.png" width="360" alt="Agent selection with Jax and Sonya">
</p>

**Opening levels** · Jax in Hong Kong and Sonya in prison (`--widescreen`)

<p align="center">
  <img src="docs/screenshots/p1999-jax-4x-wide.png" width="360" alt="Jax in Hong Kong in widescreen">
  <img src="docs/screenshots/p1999-sonya-4x-wide.png" width="360" alt="Sonya in prison in widescreen">
</p>

**Fifteen levels** · Most never made it into the finished game. These can be [started directly](docs/levels.md#may-1999-prototype) too

<p align="center">
  <img src="docs/screenshots/p1999-levels.jpg" width="724" alt="Jax in fifteen levels of the prototype, among them a resort, a dock, a techno club and a Shokan garage">
</p>

**Playing as Sonya** · 4× HD textures (`--texture-pack`) and first-person aiming (`--mouse`)

<p align="center">
  <img src="docs/screenshots/p1999-sonya-4x-wide-hdpack.png" width="360" alt="Sonya in prison with the 4× HD texture pack">
  <img src="docs/screenshots/p1999-sonya-fp-mouse-wide.png" width="360" alt="Sonya aiming in first person with the mouse">
</p>

## Goals

Andrei's, set on 15 December 2026, are OpenDemolition's: HD texture packs, keyboard and mouse with direct gun/sniper aiming, true expanded-FOV widescreen, higher internal resolution, shorter loads, and save states (the first five are now implemented and verified across both retail and prototype; save states and key rebinding remain). Online play is different here: the game is single-player, so it means a new co-op mode, with Kurtis Stryker as the second player. That waits until the game's player code is understood; the disc has no Stryker model, so he needs a new model, textures and motions.

**Two targets on one engine: retail (June 2000) and prototype (May 1999).** On 16 December 2026 Andrei made Midway's May 11, 1999 prototype a full second build target (`--target p1999`) alongside the retail US release (`--target us`). It has both Jax and Sonya playable and is, in his words, "practically a whole different game", from the earlier design Ed Kirk describes as seven levels and two playable characters before release was cut to five and one. Both targets share the clean-room library boundary, hardware-accelerated HD renderer, widescreen frustum widening, HD texture packs, and direct mouse aiming through per-build glue in `src/`. Details: [Prototypes](docs/prototypes.md).

## What is known today

- **US retail disc (`--target us`, June 2000).** One Mode 2 data track, 17 files: the executable `SLUS_008.24`, one 21 MB archive `SF.CDF` holding everything else (1,405 members, nested archives supported by `tools/mksf_cdf.py`), thirteen STR movies and 30 MB of padding. Code lives in three regions: `SLUS_008.24` (`0x80010000`), 18 loaded level overlays (`0x80122600`), and `movilib.ovr` (`0x80127674`). Hashes in [data/disc-us.json](data/disc-us.json), file list in [data/disc-files-us.tsv](data/disc-files-us.tsv), overlay evidence in [data/overlays-us.tsv](data/overlays-us.tsv).
- **May 11, 1999 prototype (`--target p1999`).** One Mode 2 data track: `PSX.EXE` (`0x80010000`, 550 KB, 1,807 functions), a flat 198-member `SF.CDF` archive in the same Midway format, `movilib.ovr` (`0x801071A0`), eight STR movies (`MIDWAY`, `TITLE`, `SONYA`..`SONYA6`), and playable Jax and Sonya with cut menus and [fifteen levels](docs/levels.md#may-1999-prototype). Hashes in [data/disc-p1999.json](data/disc-p1999.json), overlay evidence in [data/overlays-p1999.tsv](data/overlays-p1999.tsv), notes in [docs/prototypes.md](docs/prototypes.md).
- **A clean library boundary.** By the survey's count, no function of the game's own touches an I/O register; everything goes through PSY-Q (160 library functions called from game code on retail, [data/library-boundary-us.tsv](data/library-boundary-us.tsv), with matching PSY-Q RCS builds in `p1999`). Both builds do their 3D maths inline on the GTE, which the recompiler handles as CPU instructions.

## Project notes

[psyq-recomp](https://github.com/CodaLilitari/psyq-recomp) translates the game’s MIPS R3000A code into C ahead of time. The movies, title screens and first gameplay areas have scripted checks, including both prototype characters. Full playthroughs remain unverified.

The current source recompiles the game's code from your own disc. The library calls that would reach the PlayStation's hardware land in native code instead, and each of those replacements is [compared with the original](#compare-the-libraries-with-the-originals). Library functions that only compute are recompiled like the game. Since 21 December both editions run with all eight models of PlayStation devices switched off. Preview 3 is the first download built that way. See the [retail checks](data/runs-us.json) and [prototype checks](data/runs-p1999.json).

As with [OpenDemolition](https://github.com/CodaLilitari/OpenDemolition), the original device models provide the reference for testing replacements. Andrei set this direction on 15 December 2026. The [final phase](docs/roadmap.md#phase-7-end-state-a-true-port), defined on 18 December, aims to replace the remaining recompiled functions with verified, readable native source while retaining the player's own disc as the data source.

[Disc notes](docs/disc-notes.md) · [Levels](docs/levels.md) · [Screenshots](docs/screenshots/README.md) · [First development run](docs/first-run.md) · [Second run](docs/second-run.md) · [Third run](docs/third-run.md) · [Fourth run](docs/fourth-run.md) · [Fifth run](docs/fifth-run.md) · [Sixth run](docs/sixth-run.md) · [Seventh run](docs/seventh-run.md) · [Eighth run](docs/eighth-run.md) · [Ninth run](docs/ninth-run.md) · [Tenth run](docs/tenth-run.md) · [Eleventh run](docs/eleventh-run.md) · [Twelfth run](docs/twelfth-run.md) · [Thirteenth run](docs/thirteenth-run.md) · [Fourteenth run](docs/fourteenth-run.md) · [The launcher](docs/launcher.md) · [Making a release](docs/releasing.md) · [Prototypes](docs/prototypes.md) · [Roadmap](docs/roadmap.md) · [Developer handoff](docs/handoff.md) · [Rules for contributors](AGENTS.md)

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
python -B tools/build_headless.py --target us --exe ../psx-work/extracted/SLUS_008.24 --disc "../psx-work/Mortal Kombat - Special Forces (USA).bin" --disable-device sio0,cdrom,gpu,mdec,spu,dma,irq,timers --frames 1200 --run
python -B tools/build_headless.py --target p1999 --exe ../proto-1999/extracted/PSX.EXE --disc "../proto-1999/disc/Mortal Kombat SF S Prototype.bin" --disable-device sio0,cdrom,gpu,mdec,spu,dma,irq,timers --frames 1200 --run
```

The script checks the boot file, reads overlays from the BIN and builds the selected player. Read `build/report.txt` for retail or `build/report-p1999.txt` for the prototype. Use `--trace FILE` only when you need a detailed trace.

### Check a run against its reference

Pass the same `--exe`, `--disc` and `--target` options to `python -B tools/check_runs.py`. Use `--case NAME` for a single case. Each invocation must reach its frame budget and produce a fresh report, frame and any requested audio. A failed launch leaves previous results on disk and returns an error. Use `--update` only for an intentional reference change. The manifest is replaced only when all selected cases produce complete results. `--set levels --jobs 2` runs the longer set instead, which goes through [every level](docs/levels.md) of the edition, two at a time.

The raw runner returns 6 on a budget stop. The build scripts return success for that stop after checking a fresh report. They preserve exit 64 for invalid runner options and 70 for host failures. Run `python -B -m unittest discover tests -v` for 53 disc-free checks with the toolkit present.

### Start at any level

The launcher has a list of them. Both build tools take `--option level=NAME` with `--run`, and the next new game starts at that level. Retail has 18, from the Warehouse to the last fight in Outworld. The prototype has 15, most of them cut from the finished game. [Levels](docs/levels.md) has the names, the state of each one, and the button codes hidden in the retail game.

### Keep the dead and the blood

The retail game takes a body away within seconds, and none of its blood reaches the floor. `--option bodies=stay` and `--option blood=stay` change that, one or both, with either build tool. [How it works](docs/fourteenth-run.md). The prototype keeps its dead by itself.

### Compare the libraries with the originals

[`probes/`](probes/) lists library calls to make twice, once to the game's own recompiled code and once to the native replacement. The toolkit's [`compare_calls.py`](https://github.com/CodaLilitari/psyq-recomp#check-a-replacement-against-the-original) runs them and reports every difference in what they answer, write, play or draw. Give it the build's names first, then a library's calls.

```sh
python -B psyq-recomp/tools/compare_calls.py --exe ../psx-work/extracted/SLUS_008.24 --config config/slus_00824.json --src src --script probes/us.txt --script probes/libgpu.txt
```

Use `config/p1999.json` and `probes/p1999.txt` for the prototype. `libcd.txt` also needs `--disc` with your BIN. `libpress.txt` needs the movie overlay, which a normal build extracts, as `--overlay movilib.ovr=build/overlays/movilib.ovr@0x80127674`, or `build/overlays-p1999/movilib.ovr@0x801071A0` for the prototype. Keep the output private, as it is built from your disc.

[`compare_streams.py`](https://github.com/CodaLilitari/psyq-recomp#check-a-replacement-against-the-original) plays made-up movies to both sides and needs no disc:

```sh
python -B psyq-recomp/tools/compare_streams.py --exe ../psx-work/extracted/SLUS_008.24 --config config/slus_00824.json --src src --script probes/us.txt --count 1000
```

## Or play it in a window (retail or May 1999 prototype)

Use the same target and boot file as above. The examples assume an unpacked Windows SDL3 development package at `../SDL3`. On systems with SDL3 available through `pkg-config`, omit `--sdl ../SDL3`. These examples enable expanded widescreen, 4× internal resolution, mouse input and faster disc reads. The launcher starts the same player with [its settings](docs/launcher.md#settings).

**US retail (`--target us`, default)**

```sh
python -B tools/build_play.py --exe ../psx-work/extracted/SLUS_008.24 --disc "../psx-work/Mortal Kombat - Special Forces (USA).bin" --sdl ../SDL3 --disable-device sio0,cdrom,gpu,mdec,spu,dma,irq,timers --instant-cd --res-scale 4 --widescreen --mouse --run
```

**May 11, 1999 prototype (`--target p1999`, playable Jax & Sonya)**

```sh
python -B tools/build_play.py --target p1999 --exe ../proto-1999/extracted/PSX.EXE --disc "../proto-1999/disc/Mortal Kombat SF S Prototype.bin" --sdl ../SDL3 --disable-device sio0,cdrom,gpu,mdec,spu,dma,irq,timers --instant-cd --res-scale 4 --widescreen --mouse --run
```

The SDL3 GPU renderer supports Vulkan on Linux and Windows and Direct3D 12 on Windows. Add `--dump-textures ../psx-work/textures` to save unique textures as RGBA PNGs. Use `--texture-pack ../psx-work/hd-pack` to load replacements recursively. Keep any disc-derived textures private.

- **Keyboard + Mouse (`--mouse` / `--kb-layout wasd`)**: `W/A/S/D` move, `LMB` Fire/Attack (Square), `RMB` hold First-Person Aim / Sniper (L1), Mouse Move = direct zero-inertia 1st-person/sniper aim (and 3rd-person standing turn), Scroll Wheel = smooth sniper zoom in/out, `MMB` or `Q` Weapon/Strafe (L2), `E`/`Space` Action/Jump (Cross), `F` Special/Kick (Circle), `C` Triangle, `R` Block (R1), `LShift` Run/Turbo (R2), `Tab` Select, `Enter` Start. Use `--mouse-sens FLOAT` and `--mouse-invert-y` to tune feel (or `--kb-layout classic` for traditional arrow/Z/X/A/S keys).
- **Live hotkeys**: `F1` cycles internal HD scale (`1x`/`2x`/`4x`/`6x`), `F2` toggles texture filter (`nearest`/`linear`), `F3` cycles aspect (`4:3` / `16:9-wide` expanded FOV with automatic FMV & 2D pillarboxing / `16:9` / `native`), `F4` toggles 15-bit dithering vs 24-bit true color, `F5` toggles mouse capture, `F6` toggles HD texture pack on/off, `F11` toggles fullscreen, and `Escape` releases mouse capture (or quits when not captured). OpenMKSF is single-player. The toolkit's network protocol locks projection settings online. [Co-op remains a separate roadmap item](docs/roadmap.md#phase-5-co-op-with-stryker-parked).

## No game data in this repository

No disc images, no files from the disc, nothing converted from them, no recompiled code; the same goes for the prototypes. Hashes, addresses, sizes and short identifying strings are fine. Screenshots of the port running live in [docs/screenshots/](docs/screenshots/README.md). Details in [AGENTS.md](AGENTS.md).

## Credits

- **Andrei Kiralv**: project lead
- **Red** (Claude, by Anthropic): disc and archive tools, overlay map, library survey, build script, the first three runs, `libetc` and root counter glue that switches off the last two device models, the comparison of every library replacement with its original (`probes/`), starting at any level (`src/mksf_level.c`), the runs through every level, the way finder (`tools/find_way.py`), the dead and the blood that stay (`src/mksf_remains.c`), the launcher for both editions on Windows and Linux (`launcher/launcher.c`) and its packages, the thirteenth and fourteenth runs, documentation
- **Vespera** (Antigravity, Google DeepMind): Windows build check and fixes, clean-room `libpad`, direct-disc `libcd` (`--instant-cd`), native `libmcrd`, direct `libgpu`, `movilib.ovr` direct `libpress`, direct `libspu`, and callback DMA shutoff switching off SIO0, CD-ROM, GPU, MDEC, SPU, and DMA across both US and p1999 targets, `--target p1999` and SDL3 GPU HD renderer / texture-pack / widescreen / mouse flags in `build_play.py`, clean-room widescreen sphere-frustum & portal widening (`src/mksf_widescreen.c`), and direct zero-inertia first-person/sniper mouse aiming & scroll-wheel zoom (`src/mksf_aim.c`) for both US retail and May 1999 prototype
- **Muse Code** (muse-wonder-full-1.0, by Meta): the second Windows check, the native process scheduler on host fibers, the fourth through twelfth runs, the May 1999 prototype target and initial Phase 3 library glue
- **Nua** (Muse, by Meta): roadmap and README direction — the true-port end state
- **Coda** (Codex, OpenAI) contributed scripted run validation, runner exit handling, toolkit integration, the first Windows launchers, whose look and artwork the present one keeps, opt-in updates, the offline MCP server and regression tests.

## License

[Apache License 2.0](LICENSE) with the [AI Attribution Addendum](LICENSE-ADDENDUM.md). Redistributions, modified or not, must keep the credits in [NOTICE](NOTICE), including those for the project's AI collaborators.

Mortal Kombat is a trademark of Warner Bros. Entertainment Inc. This project is not affiliated with or endorsed by Warner Bros., NetherRealm Studios, Midway or Sony, and it contains no game data.

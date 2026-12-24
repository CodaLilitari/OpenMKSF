# OpenMKSF Screenshots

## Preview 3 · One-time setup

[Download the Windows launchers](https://github.com/CodaLilitari/OpenMKSF/releases/tag/v0.1.0-preview.3) · [Illustrated setup guide](../windows-launcher.md) · [Updates](../updates.md) · [Offline MCP controls](../agent.md)

Extract the complete ZIP and open the EXE beside `app`. Browse for your own matching disc or drop it onto the window. Choose **Set up and play**. Next time, open the same EXE to play.

### 1. Open the launcher for your disc

**US retail** · Green launcher<br>
`OpenMKSF-US.exe`

**May 1999 prototype** · Amber launcher<br>
`OpenMKSF-Prototype.exe`

<p align="center">
  <img src="../launcher-us.png" width="360" alt="Green US retail launcher on first run">
  <img src="../launcher-p1999.png" width="360" alt="Amber prototype launcher on first run">
</p>

### 2. Choose your image

Both launchers accept the matching raw BIN or a supported CUE with its BIN alongside it.

<p align="center">
  <img src="setup-us-selected.png" width="360" alt="Retail launcher with a CUE selected">
  <img src="setup-p1999-selected.png" width="360" alt="Prototype launcher with a raw BIN selected">
</p>

### 3. Wait for the local build

<p align="center">
  <img src="setup-us-progress.png" width="360" alt="Building the retail player locally">
  <img src="setup-p1999-progress.png" width="360" alt="Building the prototype player locally">
</p>

### 4. Open Level select in the `app` folder to pick a level or change settings

<p align="center">
  <img src="setup-us-installed.png" width="360" alt="Retail settings after installation">
  <img src="setup-p1999-installed.png" width="360" alt="Prototype settings after installation">
</p>
<p align="center">
  <img src="setup-us-level.png" width="360" alt="Retail launcher with Sewer 2 picked from the level list">
  <img src="setup-p1999-level.png" width="360" alt="Prototype launcher with the Hong Kong Techno Club picked from the level list">
</p>

The first two images show [launcher controls](../../launcher/Launcher.cs) rendered offscreen at simulated 300% DPI and reduced to 1472 × 1136. The remaining images are rendered offscreen at 736 × 568. The selected and progress views are the packaged Preview 2 forms, with example filenames and progress messages replayed from each actual build. The forms look the same in Preview 3. The four installed views are Preview 3's, from its test installations. The settings window only appears again when requested or when setup needs attention.

## Gameplay captures · 17 December 2026

These examples predate the previews. The Windows launcher starts at 4:3. The widescreen and local texture pack comparisons show optional renderer features. The commands describe the historical source builds. To write a frame, include `--frame frame.ppm` with the specified `--frames` budget and use an output path outside Git. The packaged launchers derive their stack values from the disc manifests.

The following gameplay images show OpenMKSF running natively on Windows with LLVM clang 20.1.8 and `psyq-recomp`'s SDL3 GPU hardware renderer (`direct3d12` DXIL backend, `4x` internal resolution scale, 24-bit true color) with six of eight PlayStation hardware device models switched off (`--disable-device sio0,cdrom,gpu,mdec,spu,dma`), covering **both** the June 2000 US retail release (`--target us`) and Midway's May 11, 1999 prototype (`--target p1999`).

Raw `--frame` offscreen captures (`2048x960` for `512x240` at `4x` scale) were resized to the exact window presentation aspect ratio (`1280x960` for `4:3`, `1600x900` for `16:9-wide`) using Lanczos resampling to match live SDL3 GPU swapchain presentation.

## US Retail — June 2000 (`SLUS_008.24`, `--target us`)

### Retail title screen

[us-title-4x.png](us-title-4x.png) · `4:3` (`1280x960`)

`build\mksf-play.exe SLUS_008.24 --stack 0x801ffff0 --disc <US.bin> --disable-device sio0,cdrom,gpu,mdec,spu,dma --renderer gpu --gpu-driver direct3d12 --res-scale 4 --aspect 4:3 --frames 6000`

### Warehouse in 4:3

[us-warehouse-4x-43.png](us-warehouse-4x-43.png) · `4:3` (`1280x960`)

Same flags as above with `--input runs/title-to-warehouse.txt --frames 15000` (Jax standing in the Warehouse at 4:3 baseline).

### Warehouse in widescreen

[us-warehouse-4x-wide.png](us-warehouse-4x-wide.png) · `16:9-wide` (`1600x900`)

Exact same frame as `us-warehouse-4x-43.png` with `--widescreen` instead of `--aspect 4:3`: `3/4` GTE X-projection + widened sphere/portal frustum cullers (`src/mksf_widescreen.c`) reveal the outer concrete walls and bottom-right crate with unstretched 1:1 proportions and zero pop-in.

### Warehouse with HD textures

[us-warehouse-4x-wide-hdpack.png](us-warehouse-4x-wide-hdpack.png) · `16:9-wide` (`1600x900`)

Exact same frame as `us-warehouse-4x-wide.png` with `--texture-pack <temp-4x-pack>` (131 unique textures dumped locally via `--dump-textures`, upscaled 4x locally with nearest alpha cutouts, then deleted — never committed; `7,063,409` HD triangle hits on Direct3D 12 DXIL).

### Jax aiming in first person

[us-firstperson-mouse-wide.png](us-firstperson-mouse-wide.png) · `16:9-wide` (`1600x900`)

`--widescreen --mouse` holding `L1` from frame `15000` (`15000 l1 180`) with `--mouse-script` (`15040 8.0 -2.5 0.0 24`) to frame `15140`, demonstrating direct zero-inertia 1st-person mouse look (`src/mksf_aim.c`).

## May 11, 1999 Prototype (`PSX.EXE`, `--target p1999` — Playable Jax & Sonya)

### Prototype title screen

[p1999-title-4x.png](p1999-title-4x.png) · `4:3` (`1280x960`)

`build\mksf-play-p1999.exe PSX.EXE --stack 0x801ffff0 --disc <p1999.bin> --disable-device sio0,cdrom,gpu,mdec,spu,dma --renderer gpu --gpu-driver direct3d12 --res-scale 4 --aspect 4:3 --frames 6000`

### Agent selection

[p1999-select-agent-4x.png](p1999-select-agent-4x.png) · `4:3` (`1280x960`)

Same flags as above with `--input runs/p1999-sonya.txt --frames 7100` (cut **Select Your Special Forces Agent** screen showing Maj. Jackson Briggs and Lt. Sonya Blade).

### Jax in Hong Kong

[p1999-jax-4x-wide.png](p1999-jax-4x-wide.png) · `16:9-wide` (`1600x900`)

`--widescreen --input runs/p1999-start.txt --frames 16000` (playable Jax in the prototype's Hong Kong opening area, 4x HD expanded-FOV widescreen).

### Sonya in prison

[p1999-sonya-4x-wide.png](p1999-sonya-4x-wide.png) · `16:9-wide` (`1600x900`)

`--widescreen --input runs/p1999-sonya.txt --frames 16000` (playable Sonya in the prototype's prison opening area, 4x HD expanded-FOV widescreen with zero outer-edge pop-in).

### Sonya with HD textures

[p1999-sonya-4x-wide-hdpack.png](p1999-sonya-4x-wide-hdpack.png) · `16:9-wide` (`1600x900`)

Exact same frame as `p1999-sonya-4x-wide.png` with `--texture-pack <temp-4x-pack>` (163 unique textures dumped locally via `--dump-textures`, upscaled 4x locally, then deleted — never committed; `6,844,505` HD triangle hits on Direct3D 12 DXIL).

### Sonya aiming in first person

[p1999-sonya-fp-mouse-wide.png](p1999-sonya-fp-mouse-wide.png) · `16:9-wide` (`1600x900`)

`--widescreen --mouse` on `runs/p1999-sonya.txt` + `16020 l1 180` and `--mouse-script` (`16060 -8.0 -1.0 0.0 24`) to frame `16160` (Sonya 1st-person direct mouse look).

The gameplay captures above are of 17 December 2026, at `OpenMKSF` `34575a0` / `psyq-recomp` `50a1abf`.

## Every level · 22 December 2026

[us-levels.jpg](us-levels.jpg) · the retail game's eighteen<br>
[p1999-levels.jpg](p1999-levels.jpg) · the prototype's fifteen

One picture of each level that the [level list](../levels.md) can start, with Jax, soon after a new game has begun there. The player that a Windows launcher built made them on Windows 11 with Direct3D 12 at 4×, without a window (`SDL_VIDEO_DRIVER=dummy`): `--renderer gpu --res-scale 4 --option level=NAME`, the controller input that starts a new game (the first lines of [wander-us.txt](../../runs/wander-us.txt) and [wander-p1999.txt](../../runs/wander-p1999.txt)), and `--frames 9000` for the prototype, 7000 for retail or 7100 for its bosses. Each is scaled to 480 × 360. The white marks at the top of most prototype levels are the prototype's own. They look the same with the original libraries.

## The prototype's unused menus · 23 December 2026

[p1999-unused-menus.png](p1999-unused-menus.png)

The six screens in [the prototype notes](../prototypes.md#the-unused-menus), from the original program and not from the port. It ran in Mednafen 1.29 with OpenBIOS and the GameShark codes given there. The bottom three were taken with the front end's drawing function in the agent selection's place (`80051C7C 2660`) and the screen's number set by hand (`800963AA 0001`, `0004` and `0006`; `800963A8 0001` lights New Game). Each picture is 512 × 240, scaled to 340 × 255.

# OpenMKSF Screenshots

## Preview 2 · One-time setup

[Download the Windows launchers](https://github.com/CodaLilitari/OpenMKSF/releases/tag/v0.1.0-preview.2) · [Illustrated setup guide](../windows-launcher.md) · [Updates](../updates.md) · [Offline MCP controls](../agent.md)

Extract the complete ZIP and open the EXE beside `app`. Browse for your own matching disc or drop it onto the window. Choose **Set up and play**. Next time, open the same EXE to play.

| US retail · `OpenMKSF-US.exe` | May 1999 prototype · `OpenMKSF-Prototype.exe` |
| --- | --- |
| ![Retail setup](../launcher-us.png) | ![Prototype setup](../launcher-p1999.png) |
| **1. Select a CUE with its BIN** | **1. Select the raw BIN** |
| ![US retail selected](setup-us-selected.png) | ![May 1999 prototype selected](setup-p1999-selected.png) |
| **2. Wait for the local build** | **2. Wait for the local build** |
| ![US retail progress](setup-us-progress.png) | ![May 1999 prototype progress](setup-p1999-progress.png) |
| **3. Reopen with `--setup` to change settings** | **3. Reopen with `--setup` to change settings** |
| ![US retail installed](setup-us-installed.png) | ![May 1999 prototype installed](setup-p1999-installed.png) |

The first row shows [launcher controls](../../launcher/Launcher.cs) rendered offscreen at simulated 300% DPI and reduced to 1472 × 1136. The walkthrough uses the packaged Preview 2 forms rendered offscreen at 736 × 568. It uses example filenames, progress messages replayed from each actual build and separate test installations for the installed views. The settings window only appears again when requested or when setup needs attention.

## Gameplay captures · 17 December 2026

These examples predate Preview 2. The Windows launcher starts at 4:3. The widescreen and local texture pack comparisons show optional renderer features. The commands describe the historical source builds. To write a frame, include `--frame frame.ppm` with the specified `--frames` budget and use an output path outside Git. The packaged launchers derive their stack values from the disc manifests.

The following gameplay images show OpenMKSF running natively on Windows with LLVM clang 20.1.8 and `psyq-recomp`'s SDL3 GPU hardware renderer (`direct3d12` DXIL backend, `4x` internal resolution scale, 24-bit true color) with six of eight PlayStation hardware device models switched off (`--disable-device sio0,cdrom,gpu,mdec,spu,dma`), covering **both** the June 2000 US retail release (`--target us`) and Midway's May 11, 1999 prototype (`--target p1999`).

Raw `--frame` offscreen captures (`2048x960` for `512x240` at `4x` scale) were resized to the exact window presentation aspect ratio (`1280x960` for `4:3`, `1600x900` for `16:9-wide`) using Lanczos resampling to match live SDL3 GPU swapchain presentation.

## US Retail — June 2000 (`SLUS_008.24`, `--target us`)

| File | Aspect & Size | How it was made |
| --- | --- | --- |
| [us-title-4x.png](us-title-4x.png) | `4:3` (`1280x960`) | `build\mksf-play.exe SLUS_008.24 --stack 0x801ffff0 --disc <US.bin> --disable-device sio0,cdrom,gpu,mdec,spu,dma --renderer gpu --gpu-driver direct3d12 --res-scale 4 --aspect 4:3 --frames 6000` |
| [us-warehouse-4x-43.png](us-warehouse-4x-43.png) | `4:3` (`1280x960`) | Same flags as above with `--input runs/title-to-warehouse.txt --frames 15000` (Jax standing in the Warehouse at 4:3 baseline). |
| [us-warehouse-4x-wide.png](us-warehouse-4x-wide.png) | `16:9-wide` (`1600x900`) | Exact same frame as `us-warehouse-4x-43.png` with `--widescreen` instead of `--aspect 4:3`: `3/4` GTE X-projection + widened sphere/portal frustum cullers (`src/mksf_widescreen.c`) reveal the outer concrete walls and bottom-right crate with unstretched 1:1 proportions and zero pop-in. |
| [us-warehouse-4x-wide-hdpack.png](us-warehouse-4x-wide-hdpack.png) | `16:9-wide` (`1600x900`) | Exact same frame as `us-warehouse-4x-wide.png` with `--texture-pack <temp-4x-pack>` (131 unique textures dumped locally via `--dump-textures`, upscaled 4x locally with nearest alpha cutouts, then deleted — never committed; `7,063,409` HD triangle hits on Direct3D 12 DXIL). |
| [us-firstperson-mouse-wide.png](us-firstperson-mouse-wide.png) | `16:9-wide` (`1600x900`) | `--widescreen --mouse` holding `L1` from frame `15000` (`15000 l1 180`) with `--mouse-script` (`15040 8.0 -2.5 0.0 24`) to frame `15140`, demonstrating direct zero-inertia 1st-person mouse look (`src/mksf_aim.c`). |

## May 11, 1999 Prototype (`PSX.EXE`, `--target p1999` — Playable Jax & Sonya)

| File | Aspect & Size | How it was made |
| --- | --- | --- |
| [p1999-title-4x.png](p1999-title-4x.png) | `4:3` (`1280x960`) | `build\mksf-play-p1999.exe PSX.EXE --stack 0x801ffff0 --disc <p1999.bin> --disable-device sio0,cdrom,gpu,mdec,spu,dma --renderer gpu --gpu-driver direct3d12 --res-scale 4 --aspect 4:3 --frames 6000` |
| [p1999-select-agent-4x.png](p1999-select-agent-4x.png) | `4:3` (`1280x960`) | Same flags as above with `--input runs/p1999-sonya.txt --frames 7100` (cut **Select Your Special Forces Agent** screen showing Maj. Jackson Briggs and Lt. Sonya Blade). |
| [p1999-jax-4x-wide.png](p1999-jax-4x-wide.png) | `16:9-wide` (`1600x900`) | `--widescreen --input runs/p1999-start.txt --frames 16000` (playable Jax in the prototype's Hong Kong opening area, 4x HD expanded-FOV widescreen). |
| [p1999-sonya-4x-wide.png](p1999-sonya-4x-wide.png) | `16:9-wide` (`1600x900`) | `--widescreen --input runs/p1999-sonya.txt --frames 16000` (playable Sonya in the prototype's prison opening area, 4x HD expanded-FOV widescreen with zero outer-edge pop-in). |
| [p1999-sonya-4x-wide-hdpack.png](p1999-sonya-4x-wide-hdpack.png) | `16:9-wide` (`1600x900`) | Exact same frame as `p1999-sonya-4x-wide.png` with `--texture-pack <temp-4x-pack>` (163 unique textures dumped locally via `--dump-textures`, upscaled 4x locally, then deleted — never committed; `6,844,505` HD triangle hits on Direct3D 12 DXIL). |
| [p1999-sonya-fp-mouse-wide.png](p1999-sonya-fp-mouse-wide.png) | `16:9-wide` (`1600x900`) | `--widescreen --mouse` on `runs/p1999-sonya.txt` + `16020 l1 180` and `--mouse-script` (`16060 -8.0 -1.0 0.0 24`) to frame `16160` (Sonya 1st-person direct mouse look). |

Captured on 17 December 2026 at `OpenMKSF` `34575a0` / `psyq-recomp` `50a1abf`.

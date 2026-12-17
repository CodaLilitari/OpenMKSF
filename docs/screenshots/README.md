# OpenMKSF Screenshots

All screenshots in this directory are captures of OpenMKSF running natively on Windows with LLVM clang 20.1.8 and `psyq-recomp`'s SDL3 GPU hardware renderer (`direct3d12` DXIL backend, `4x` internal resolution scale, 24-bit true color) with six of eight PlayStation hardware device models switched off (`--disable-device sio0,cdrom,gpu,mdec,spu,dma`).

Raw `--frame` offscreen captures (`2048x960` for `512x240` at `4x` scale) were resized to the exact window presentation aspect ratio (`1280x960` for `4:3`, `1600x900` for `16:9-wide`) using Lanczos resampling to match live SDL3 GPU swapchain presentation.

| File | Target | Aspect & Size | How it was made |
| --- | --- | --- | --- |
| [us-title-4x.png](us-title-4x.png) | US retail (`SLUS_008.24`) | `4:3` (`1280x960`) | `build\mksf-play.exe SLUS_008.24 --stack 0x801ffff0 --disc <US.bin> --disable-device sio0,cdrom,gpu,mdec,spu,dma --renderer gpu --gpu-driver direct3d12 --res-scale 4 --aspect 4:3 --frames 6000` |
| [us-warehouse-4x-43.png](us-warehouse-4x-43.png) | US retail (`SLUS_008.24`) | `4:3` (`1280x960`) | Same flags as above with `--input runs/title-to-warehouse.txt --frames 15000` (Jax standing in the Warehouse at 4:3 baseline). |
| [us-warehouse-4x-wide.png](us-warehouse-4x-wide.png) | US retail (`SLUS_008.24`) | `16:9-wide` (`1600x900`) | Exact same frame as `us-warehouse-4x-43.png` with `--widescreen` instead of `--aspect 4:3`: `3/4` GTE X-projection + widened sphere/portal frustum cullers (`src/mksf_widescreen.c`) reveal the outer concrete walls and bottom-right crate with unstretched 1:1 proportions and zero pop-in. |
| [us-warehouse-4x-wide-hdpack.png](us-warehouse-4x-wide-hdpack.png) | US retail (`SLUS_008.24`) | `16:9-wide` (`1600x900`) | Exact same frame as `us-warehouse-4x-wide.png` with `--texture-pack <temp-4x-pack>` (131 unique textures dumped locally via `--dump-textures`, upscaled 4x locally with nearest alpha cutouts, then deleted — never committed; `7,063,409` HD triangle hits on Direct3D 12 DXIL). |
| [us-firstperson-mouse-wide.png](us-firstperson-mouse-wide.png) | US retail (`SLUS_008.24`) | `16:9-wide` (`1600x900`) | `--widescreen --mouse` holding `L1` from frame `15000` (`15000 l1 180`) with `--mouse-script` (`15040 8.0 -2.5 0.0 24`) to frame `15140`, demonstrating direct zero-inertia 1st-person mouse look (`src/mksf_aim.c`). |
| [p1999-sonya-4x-wide.png](p1999-sonya-4x-wide.png) | May 11, 1999 prototype (`PSX.EXE`) | `16:9-wide` (`1600x900`) | `build\mksf-play-p1999.exe PSX.EXE --stack 0x801ffff0 --disc <p1999.bin> --disable-device sio0,cdrom,gpu,mdec,spu,dma --renderer gpu --gpu-driver direct3d12 --res-scale 4 --widescreen --input runs/p1999-sonya.txt --frames 16000`. |

Captured on 17 December 2026 at `OpenMKSF` `34575a0` / `psyq-recomp` `50a1abf`.

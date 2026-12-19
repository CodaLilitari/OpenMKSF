# Windows first-run launcher

[Windows Preview 1](https://github.com/CodaLilitari/OpenMKSF/releases/tag/v0.1.0-preview.1) includes two unsigned x64 launchers for Windows 10 or 11 with .NET Framework 4.8. Select the ZIP matching your disc. The launcher works offline. Allow about 650 MB of working space per edition in addition to the extracted package.

The downloads below are Preview 1. The images show the Preview 2 development build with [optional update checks](updates.md). This build also includes an [offline MCP server](agent.md) for driving a separate player from a trusted client. Both features are off by default.

| US retail | May 11, 1999 prototype |
| --- | --- |
| ![US retail setup](launcher-us.png) | ![Prototype setup](launcher-p1999.png) |
| [OpenMKSF-US-win64.zip](https://github.com/CodaLilitari/OpenMKSF/releases/download/v0.1.0-preview.1/OpenMKSF-US-win64.zip) | [OpenMKSF-Prototype-win64.zip](https://github.com/CodaLilitari/OpenMKSF/releases/download/v0.1.0-preview.1/OpenMKSF-Prototype-win64.zip) |
| `OpenMKSF-US.exe` | `OpenMKSF-Prototype.exe` |
| June 2000 US, SLUS-00824 | May 11, 1999 build, PSX.EXE |
| [Disc hash](../data/disc-us.json) · 319,784,976 bytes | [Disc hash](../data/disc-p1999.json) · 324,681,840 bytes |

## Verify the download

Compare the SHA-256 of your downloaded ZIP with the checksum file from the same build. For the downloads above use [Preview 1 SHA256SUMS.txt](https://github.com/CodaLilitari/OpenMKSF/releases/download/v0.1.0-preview.1/SHA256SUMS.txt). Run the matching PowerShell command in the download directory. The disc hashes in the table apply to your original BIN.

```powershell
Get-FileHash -Algorithm SHA256 -LiteralPath .\OpenMKSF-US-win64.zip
Get-FileHash -Algorithm SHA256 -LiteralPath .\OpenMKSF-Prototype-win64.zip
```

## Start playing

1. Extract the entire ZIP to its own directory. Keep the `app` folder beside the launcher. If you use both editions, extract them separately.
2. Run the EXE. Drop your unmodified raw BIN into the window, paste its path or choose **Browse**. You can also select a single-track MODE2/2352 CUE that points to a relative BIN within its folder and starts at sector zero.
3. Select **Set up and play**. Allow a few minutes for the first build. The setup verifies the size and SHA-256 of your image, copies it locally, checks the boot file and overlays, translates the code and builds a private native player. It tests the player before replacing a previous install. No disc image is uploaded or edited.
4. Next time, open the launcher to play. The original disc file can be disconnected. Keeping the extracted launcher folder is required.

The US edition rejects the prototype image, and vice versa. Compressed archives, converted ISOs, patched images and other revisions will fail the checks. If a valid CUE sheet uses an unsupported layout, select the original raw BIN directly.

## Controls

WASD or arrows move. Enter is Start, Space or E is Cross, F is Circle, C is Triangle and V is Square. A gamepad also works. F5 toggles mouse capture. Escape releases the mouse before quitting. F11 toggles fullscreen. With the GPU renderer, F1 changes resolution, F2 changes filtering, F3 changes aspect and F4 switches dithering. See [the play front end](https://github.com/CodaLilitari/psyq-recomp/blob/38da0d58033b35cf4dca8358846277524b59d79c/runtime/play.c) for full mappings.

## Saves and recovery

The two editions use separate folders under `%LOCALAPPDATA%\OpenMKSF`. Look in `us` or `p1999`. The launcher's `setup.log` records the last session. Back up `save.mcd`, the first memory card, before removing local data. The private `game` folder contains material from your own disc. Do not redistribute it.

Use `--setup` to reopen disc selection. Changing the image keeps the memory card. Replacing the launcher with a new version can trigger a rebuild from the private disc copy. If setup fails, open **Details** and check the log. If the archive is incomplete, extract it again into a new directory.

For unattended verification, run a launcher with `--setup-only --disc "path to disc.bin"`. After setup, `--smoke-test` uses dummy SDL drivers to check the first 1,200 movie frames against the recorded cycle count and final image hash. It also accepts `--disc` for a fresh install. Exit 10 means the launcher needs an image. A successful check returns 0.

## Build the two release ZIPs

To reproduce Preview 1, clone the release tag with its [original toolkit pin](https://github.com/CodaLilitari/psyq-recomp/tree/38da0d58033b35cf4dca8358846277524b59d79c). For current development, follow [the checkout instructions](handoff.md#updating-a-checkout).

```powershell
git clone --branch v0.1.0-preview.1 --recursive https://github.com/CodaLilitari/OpenMKSF.git OpenMKSF-preview
cd OpenMKSF-preview
```

Use Windows x64, Python 3.13, the .NET Framework 4.8 compiler and the pinned `psyq-recomp` submodule. Keep dependencies, build products and any test data outside Git. The [packager](../tools/package_windows.py) checks SHA-256 against its pinned values for all three upstream archives.

- [CPython 3.13.15 Windows embeddable package, x64](https://www.python.org/ftp/python/3.13.15/python-3.13.15-embed-amd64.zip)
- [SDL 3.4.2 development package for Visual C++](https://github.com/libsdl-org/SDL/releases/download/release-3.4.2/SDL3-devel-3.4.2-VC.zip)
- [LLVM-MinGW 20261215, UCRT x86-64](https://github.com/mstorsjo/llvm-mingw/releases/download/20261215/llvm-mingw-20261215-ucrt-x86_64.zip)

Run from the OpenMKSF source root. The output directory must be new.

```powershell
python -B tools/package_windows.py --python-zip ..\deps\python-3.13.15-embed-amd64.zip --sdl ..\deps\SDL3-devel-3.4.2-VC.zip --compiler ..\deps\llvm-mingw-20261215-ucrt-x86_64.zip --out ..\release
```

The archive builder takes no game inputs. It compiles only named native project files, includes the [compiler subset](../launcher/llvm-mingw-files.txt) and copies the edition's own metadata, recompiler, embedded Python, SDL and notices. Preview 2 adds the version marker, update helper, MCP server and the edition's recorded controller scripts. Recompiled functions, boot programs, overlays, disc images, saves and game screenshots are excluded. Native code and GUI sources remain in the two projects. The setup previews above are offscreen renders of the launcher controls at 300% DPI, reduced to 1472 × 1136. They contain no disc artwork or player data.

The compiler wrapper notice is from [LLVM-MinGW's launcher source](https://github.com/mstorsjo/llvm-mingw/blob/20261215/wrappers/clang-target-wrapper.c). The distributed LLVM and MinGW notices are under `app\cc`, Python's under `app\python`, and SDL and project notices under `app\notices`.

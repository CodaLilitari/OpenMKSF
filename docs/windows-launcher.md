# One-time setup on Windows

[Download OpenMKSF Preview 2](https://github.com/CodaLilitari/OpenMKSF/releases/tag/v0.1.0-preview.2) for 64-bit Windows 10 or 11 with .NET Framework 4.8. Both unsigned ZIPs include the compiler, Python and SDL. Allow about 650 MB of free space per edition in addition to the extracted files. You can complete the graphical setup offline without a terminal.

**Already using Preview 1?** [Back up your card](#saves-and-recovery), extract the new ZIP in a fresh folder and open the new launcher. It checks your installed copy and can rebuild with the disc you already provided. Keep the old folder until the new one works.

| US retail | May 11, 1999 prototype |
| --- | --- |
| ![US retail setup](launcher-us.png) | ![Prototype setup](launcher-p1999.png) |
| [OpenMKSF-US-win64.zip](https://github.com/CodaLilitari/OpenMKSF/releases/download/v0.1.0-preview.2/OpenMKSF-US-win64.zip) | [OpenMKSF-Prototype-win64.zip](https://github.com/CodaLilitari/OpenMKSF/releases/download/v0.1.0-preview.2/OpenMKSF-Prototype-win64.zip) |
| `OpenMKSF-US.exe` | `OpenMKSF-Prototype.exe` |
| June 2000 US, SLUS-00824 | May 11, 1999 build, PSX.EXE |
| [Disc hash](../data/disc-us.json) · 319,784,976 bytes | [Disc hash](../data/disc-p1999.json) · 324,681,840 bytes |

## Start playing

### 1. Open the launcher

Extract the **whole ZIP**. In the extracted folder, double-click `OpenMKSF-US.exe` for retail or `OpenMKSF-Prototype.exe` for the prototype. Keep `app` next to the EXE. Extract each edition separately. The launcher opens **Select Disc Image** on the first run.

### 2. Select your image

Click **Browse**, paste the path or drop one file onto the launcher. Select your unmodified raw BIN, or select the CUE if it describes a single MODE2/2352 track starting at sector zero. Keep the matching BIN alongside the CUE. The filenames below are examples.

| Retail · CUE selected | Prototype · BIN selected |
| --- | --- |
| ![US retail selected](screenshots/setup-us-selected.png) | ![May 1999 prototype selected](screenshots/setup-p1999-selected.png) |

The US edition rejects the prototype image and vice versa. Archives, ISO conversions, patches and other revisions fail verification. If the CUE layout is unsupported, select the original BIN directly.

### 3. Click Set up and play

Wait while the launcher verifies the full image hash, makes a private copy and compiles the player. **Details** shows progress. The launcher checks that the new player boots before replacing an existing installation. The game opens automatically. Nothing is uploaded or written to your original image.

| Retail · building the player | Prototype · building the player |
| --- | --- |
| ![US retail progress](screenshots/setup-us-progress.png) | ![May 1999 prototype progress](screenshots/setup-p1999-progress.png) |

### 4. Play again or change settings

For normal play, **double-click the same launcher**. You can disconnect the original disc file. To reopen the setup window, use `--setup`. Leave the path blank to play the installed copy or choose another matching image to rebuild. [Automatic update checks](updates.md) are optional. **Check Now** checks once. The [MCP server](agent.md) is a separate opt-in tool for testing after setup.

| Retail · setup reopened | Prototype · setup reopened |
| --- | --- |
| ![US retail installed](screenshots/setup-us-installed.png) | ![May 1999 prototype installed](screenshots/setup-p1999-installed.png) |

To reopen setup from PowerShell, run the matching command in your extracted folder.

```powershell
.\OpenMKSF-US.exe --setup
.\OpenMKSF-Prototype.exe --setup
```

## Verify the download

Compare the SHA-256 of your downloaded ZIP with the checksum file from the same build. For the downloads above use [Preview 2 SHA256SUMS.txt](https://github.com/CodaLilitari/OpenMKSF/releases/download/v0.1.0-preview.2/SHA256SUMS.txt). Run the matching PowerShell command in the download directory. The disc hashes in the table apply to your original BIN.

```powershell
Get-FileHash -Algorithm SHA256 -LiteralPath .\OpenMKSF-US-win64.zip
Get-FileHash -Algorithm SHA256 -LiteralPath .\OpenMKSF-Prototype-win64.zip
```

## Controls

WASD or arrows move. Enter is Start, Space or E is Cross, F is Circle, C is Triangle and V is Square. A gamepad also works. F5 toggles mouse capture. Escape releases the mouse before quitting. F11 toggles fullscreen. With the GPU renderer, F1 changes resolution, F2 changes filtering, F3 changes aspect and F4 switches dithering. See [the play front end](https://github.com/CodaLilitari/psyq-recomp/blob/v0.1.0-preview.3/runtime/play.c) for full mappings.

## Saves and recovery

The two editions use separate folders under `%LOCALAPPDATA%\OpenMKSF`. Look in `us` or `p1999`. The launcher's `setup.log` records the last session. Back up `save.mcd`, the first memory card, before removing local data. The private `game` folder contains material from your own disc. Do not redistribute it.

Use `--setup` to reopen disc selection. Changing the image keeps the memory card. Replacing the launcher with a new version can trigger a rebuild from the private disc copy. If setup fails, open **Details** and check the log. If the archive is incomplete, extract it again into a new directory.

For unattended verification, run a launcher with `--setup-only --disc "path to disc.bin"`. After setup, `--smoke-test` uses dummy SDL drivers to check the first 1,200 movie frames against the recorded cycle count and final image hash. It also accepts `--disc` for a fresh install. Exit 10 means the launcher needs an image. A successful check returns 0.

## Build the two release ZIPs

To reproduce Preview 2, clone the release tag with its [psyq-recomp Preview 3 pin](https://github.com/CodaLilitari/psyq-recomp/tree/v0.1.0-preview.3). For current development, follow [the checkout instructions](handoff.md#updating-a-checkout).

```powershell
git clone --branch v0.1.0-preview.2 --recursive https://github.com/CodaLilitari/OpenMKSF.git OpenMKSF-preview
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

The archive builder takes no game inputs. It compiles only named native project files, includes the [compiler subset](../launcher/llvm-mingw-files.txt) and copies the edition's own metadata, recompiler, embedded Python, SDL and notices. Preview 2 adds the version marker, update helper, MCP server and the edition's recorded controller scripts. Recompiled functions, boot programs, overlays, disc images, saves and game screenshots are excluded. Native code and GUI sources remain in the two projects. The [screenshot notes](screenshots/README.md) describe how the GUI examples were captured.

The compiler wrapper notice is from [LLVM-MinGW's launcher source](https://github.com/mstorsjo/llvm-mingw/blob/20261215/wrappers/clang-target-wrapper.c). The distributed LLVM and MinGW notices are under `app\cc`, Python's under `app\python`, and SDL and project notices under `app\notices`.

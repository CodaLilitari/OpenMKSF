# One-time setup on Windows

[Download OpenMKSF Preview 3](https://github.com/CodaLilitari/OpenMKSF/releases/tag/v0.1.0-preview.3) for 64-bit Windows 10 or 11 with .NET Framework 4.8. Both unsigned ZIPs include the compiler, Python and SDL. Allow about 650 MB of free space per edition in addition to the extracted files. You can complete the graphical setup offline without a terminal.

**Already using an earlier preview?** [Back up your card](#saves-and-recovery), extract the new ZIP in a fresh folder and open the new launcher. It checks your installed copy and can rebuild with the disc you already provided. Keep the old folder until the new one works.

**[Download US retail (ZIP)](https://github.com/CodaLilitari/OpenMKSF/releases/download/v0.1.0-preview.3/OpenMKSF-US-win64.zip)**<br>
June 2000 · SLUS-00824<br>
Open `OpenMKSF-US.exe`<br>
[Disc hash](../data/disc-us.json) · 319,784,976 bytes

**[Download prototype (ZIP)](https://github.com/CodaLilitari/OpenMKSF/releases/download/v0.1.0-preview.3/OpenMKSF-Prototype-win64.zip)**<br>
May 11, 1999 · PSX.EXE<br>
Open `OpenMKSF-Prototype.exe`<br>
[Disc hash](../data/disc-p1999.json) · 324,681,840 bytes

## Start playing

### 1. Open the launcher

Extract the **whole ZIP** into a separate folder for each edition. Double-click the EXE beside the `app` folder. Keep them together. The launcher opens **Select Disc Image** on the first run.

<p align="center">
  <img src="launcher-us.png" width="360" alt="Green US retail launcher on first run">
  <img src="launcher-p1999.png" width="360" alt="Amber May 1999 prototype launcher on first run">
</p>

### 2. Select your image

Click **Browse**, paste the path or drop one file onto the launcher. Select your unmodified raw BIN, or select the CUE if it describes a single MODE2/2352 track starting at sector zero. Keep the matching BIN alongside the CUE. The filenames below are examples.

<p align="center">
  <img src="screenshots/setup-us-selected.png" width="360" alt="Retail launcher with a CUE selected">
  <img src="screenshots/setup-p1999-selected.png" width="360" alt="Prototype launcher with a raw BIN selected">
</p>

The US edition rejects the prototype image and vice versa. Archives, ISO conversions, patches and other revisions fail verification. If the CUE layout is unsupported, select the original BIN directly.

### 3. Click Set up and play

Wait while the launcher verifies the full image hash, makes a private copy and compiles the player. **Details** shows progress. The launcher checks that the new player boots before replacing an existing installation. The game opens automatically. Nothing is uploaded or written to your original image.

<p align="center">
  <img src="screenshots/setup-us-progress.png" width="360" alt="Building the retail player locally">
  <img src="screenshots/setup-p1999-progress.png" width="360" alt="Building the prototype player locally">
</p>

### 4. Play again or change settings

For normal play, **double-click the same launcher**. You can disconnect the original disc file. To reopen the setup window, double-click **Level select** in the `app` folder. Leave the path blank to play the installed copy or choose another matching image to rebuild. [Automatic update checks](updates.md) are optional. **Check Now** checks once. The [MCP server](agent.md) is a separate opt-in tool for testing after setup.

<p align="center">
  <img src="screenshots/setup-us-installed.png" width="360" alt="Retail settings after installation">
  <img src="screenshots/setup-p1999-installed.png" width="360" alt="Prototype settings after installation">
</p>

From PowerShell, the matching command in your extracted folder opens the same window.

```powershell
.\OpenMKSF-US.exe --setup
.\OpenMKSF-Prototype.exe --setup
```

### 5. Start at any level

Once the game is installed, double-click **Level select** in the `app` folder. Pick a level from the list, click **Set up and play**, and start a new game: *start game* on the retail title screen, or an agent in the prototype. The level holds until you close the game. A normal double-click on the launcher plays from the beginning again. [Levels](levels.md) says what to expect of each one.

<p align="center">
  <img src="screenshots/setup-us-level.png" width="360" alt="Retail launcher with Sewer 2 picked from the level list">
  <img src="screenshots/setup-p1999-level.png" width="360" alt="Prototype launcher with the Hong Kong Techno Club picked from the level list">
</p>

For a shortcut to one level, start the launcher with its name from [the list](levels.md):

```powershell
.\OpenMKSF-US.exe --level gateway
.\OpenMKSF-Prototype.exe --level techno-club
```

## Verify the download

Compare the SHA-256 of your downloaded ZIP with the checksum file from the same build. For the downloads above use [Preview 3 SHA256SUMS.txt](https://github.com/CodaLilitari/OpenMKSF/releases/download/v0.1.0-preview.3/SHA256SUMS.txt). Run the matching PowerShell command in the download directory. The disc hashes beside the download links apply to your original BIN.

```powershell
Get-FileHash -Algorithm SHA256 -LiteralPath .\OpenMKSF-US-win64.zip
Get-FileHash -Algorithm SHA256 -LiteralPath .\OpenMKSF-Prototype-win64.zip
```

## Controls

WASD or arrows move. Enter is Start, Space or E is Cross, F is Circle, C is Triangle and V is Square. A gamepad also works. F5 toggles mouse capture. Escape releases the mouse before quitting. F11 toggles fullscreen. The window opens as large as three quarters of your screen allow and can be resized. With the GPU renderer, F1 changes resolution, F2 changes filtering, F3 changes aspect and F4 switches dithering. See [the play front end](https://github.com/CodaLilitari/psyq-recomp/blob/v0.1.0-preview.4/runtime/play.c) for full mappings.

## Saves and recovery

The two editions use separate folders under `%LOCALAPPDATA%\OpenMKSF`. Look in `us` or `p1999`. The launcher's `setup.log` records the last session. Back up `save.mcd`, the first memory card, before removing local data. The private `game` folder contains material from your own disc. Do not redistribute it.

Use **Level select** in the `app` folder, or `--setup`, to reopen disc selection. Changing the image keeps the memory card. Replacing the launcher with a new version can trigger a rebuild from the private disc copy. If setup or the game fails, the launcher shows the reason. Open **Details** or the log for the rest. If the archive is incomplete, extract it again into a new directory.

For unattended verification, run a launcher with `--setup-only --disc "path to disc.bin"`. After setup, `--smoke-test` uses dummy SDL drivers to check the first 1,200 movie frames against the recorded cycle count and final image hash. It also accepts `--disc` for a fresh install. Exit 10 means the launcher needs an image. A successful check returns 0.

## Build the two release ZIPs

To reproduce Preview 3, clone the release tag with its [psyq-recomp Preview 4 pin](https://github.com/CodaLilitari/psyq-recomp/tree/v0.1.0-preview.4). For current development, follow [the checkout instructions](handoff.md#updating-a-checkout).

```powershell
git clone --branch v0.1.0-preview.3 --recursive https://github.com/CodaLilitari/OpenMKSF.git OpenMKSF-preview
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

The archive builder takes no game inputs. It compiles only named native project files, includes the [compiler subset](../launcher/llvm-mingw-files.txt) and copies the edition's own metadata, recompiler, embedded Python, SDL and notices. It also adds the version marker, the list of levels, the update helper, the MCP server and the edition's recorded controller scripts. Recompiled functions, boot programs, overlays, disc images, saves and game screenshots are excluded. Native code and GUI sources remain in the two projects. The [screenshot notes](screenshots/README.md) describe how the GUI examples were captured.

The compiler wrapper notice is from [LLVM-MinGW's launcher source](https://github.com/mstorsjo/llvm-mingw/blob/20261215/wrappers/clang-target-wrapper.c). The distributed LLVM and MinGW notices are under `app\cc`, Python's under `app\python`, and SDL and project notices under `app\notices`.

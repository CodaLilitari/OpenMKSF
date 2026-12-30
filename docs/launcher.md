# The launcher

One launcher plays both editions of the game, on Windows and on Linux. It asks for your own disc image once, sets the game up from it on your computer, and has the settings, the levels and your save from then on.

<p align="center">
  <img src="launcher-us.png" width="400" alt="The launcher with the US retail edition chosen, in green">
  <img src="launcher-p1999.png" width="400" alt="The launcher with the May 1999 prototype chosen, in amber">
</p>

## What you need

| Edition | Your image | Size of the BIN |
| --- | --- | --- |
| **US retail**, June 2000, SLUS-00824 | an unmodified raw BIN, or a CUE with its BIN beside it ([hash](../data/disc-us.json)) | 319,784,976 bytes |
| **Prototype**, May 11, 1999 | the same ([hash](../data/disc-p1999.json)) | 324,681,840 bytes |

- **Windows** 10 or 11, 64-bit, and nothing else.
- **Linux**, 64-bit, with glibc 2.35 or newer: Ubuntu 22.04, Debian 12, Fedora 36 or anything later. Every desktop has the rest.
- **650 MB** free while an edition is set up. No network, at any time.

A graphics card with Vulkan or Direct3D 12 draws the sharp picture. Without one the processor draws the PlayStation's, always in 4:3.

## Set it up

1. **Extract the whole download** into a folder of its own. The `app` folder has to stay next to the launcher. Start `OpenMKSF.exe`, or `OpenMKSF` on Linux.
2. **Give it your image.** Drop it on the window, browse for it, or paste its path. If it is the other edition's, the launcher goes to that one by itself.
3. **Press Set up and play.** The image is checked and copied, and the game starts. For the retail edition that takes seconds, since [its code is in C](port.md). The prototype is translated and compiled from the copy first, once, which takes up to a few minutes.

<p align="center">
  <img src="screenshots/launcher-working.png" width="400" alt="Setup compiling the game, with a progress bar">
  <img src="screenshots/launcher-ready.png" width="400" alt="An edition that is set up, with Play">
</p>

After that it is **Play**. You can put the original image away. Your own file is never changed, and nothing is uploaded.

**From an earlier version**, start the new launcher from its own folder. It finds your disc copies, saves and settings and sets each edition up again when you first play it.

## Settings

They apply to both editions and are kept. Hover over one, or go to it with the keyboard, for a word about it.

<p align="center">
  <img src="screenshots/launcher-picture.png" width="270" alt="Picture settings">
  <img src="screenshots/launcher-controls.png" width="270" alt="Control settings, with the keys">
  <img src="screenshots/launcher-game.png" width="270" alt="Game settings">
</p>

- **Picture:** resolution up to 8×, a 16:9 picture that shows more of the level, smooth textures, the PlayStation's 15-bit colors, full screen. F1 to F4 and F11 change these while you play.
- **Controls:** WASD with the mouse, WASD alone, or the arrow keys, and how the mouse aims. The page lists the keys. A gamepad works with all of them, by its left stick or its D-pad. It vibrates if the game's own options say so.
- **Game:** loading without the time the PlayStation's drive took, and two for the retail edition, [the dead and the blood](fourteenth-run.md), which otherwise vanish after a few seconds.

**Escape** gives the mouse back, and pressed again leaves the game. **F5** takes the mouse or lets it go. A texture pack goes into a folder called `textures` in the edition's [folder](#files-and-saves), and F6 switches it off and on.

## Start at any level

Press **New games start** and choose. It holds until you close the launcher, for the next new game: *start game* on the retail title screen, or an agent in the prototype. [Levels](levels.md) says what to expect of each one.

<p align="center">
  <img src="screenshots/launcher-levels.png" width="400" alt="The 18 levels of the retail edition">
  <img src="screenshots/launcher-levels-p1999.png" width="400" alt="The 15 levels of the prototype">
</p>

## Without a mouse

**Tab** and the arrow keys move through the launcher, **Enter** or **Space** presses a button, and **Escape** goes back. Enter plays right away as long as nothing is selected.

On Windows the launcher also tells other programs what is in its window: the name and state of every button, and the text around them. Screen readers and automation can read it and press the buttons, even while another window is in front. It was tried with automation, not yet with a screen reader. On Linux only the keys are there.

## Files and saves

| | |
| --- | --- |
| Windows | `%LOCALAPPDATA%\OpenMKSF` |
| Linux | `~/.local/share/OpenMKSF`, or under `$XDG_DATA_HOME` |

There is a folder for each edition, `us` and `p1999`:

- `save.mcd` is the memory card. It stays when you set the edition up again or change the version. Copy it before you delete anything here.
- `setup.log` has what the last setup or session said. **Log** shows it.
- `game` is the game built from your disc. Do not pass it on.

If something fails, the launcher says why, and the log has the rest. If the game stops by itself, the log's last lines say where that was. Please [report it](https://github.com/CodaLilitari/OpenMKSF/issues) with them. A damaged game is built again from the copy of your disc by itself. **Set up again** does it from your image. If the download is incomplete, extract it again into a new folder. To remove everything, delete the launcher's folder and this one.

## Updates

**Updates** asks GitHub once. Under **Settings**, **Game** it can look by itself once a day. [More about updates](updates.md).

## From a command line

```text
OpenMKSF [--edition us|p1999] [--level NAME] [--disc FILE]
  --play            start the game without the launcher's window
  --setup-only      with --disc: check the image and build the game
  --smoke-test      check the installed game against a recorded run
  --check-updates   ask GitHub for a newer version
```

`--edition p1999 --level techno-club --play` in a shortcut starts right there. The names are in [the list of levels](levels.md). `--smoke-test` plays the first 1,200 frames without a window and compares the cycle count and the last picture with [the recorded run](../data/runs-us.json). Exit code 10 means that the edition needs its image, 11 that the image is the other edition's.

## Check the download

The release has a file `SHA256SUMS.txt`. Compare it with your file:

```powershell
Get-FileHash -Algorithm SHA256 OpenMKSF-win64.zip
```

```sh
sha256sum OpenMKSF-linux-x64.tar.gz
```

The packages are not signed, so Windows may ask before it starts the launcher. [How they are built](releasing.md) is public: from this repository, on GitHub, without a game disc.

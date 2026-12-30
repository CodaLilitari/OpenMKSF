# Making a release

GitHub builds both packages without a game disc ([Packages](../.github/workflows/packages.yml)). The same files are then tried with the real discs, and published by [Release](../.github/workflows/release.yml). A tester's discs and the games built from them stay outside every checkout.

1. **Prepare.** Pin a pushed [psyq-recomp](https://github.com/CodaLilitari/psyq-recomp) commit. Set [release.txt](../launcher/release.txt), and look through [Start here.txt](<../launcher/Start here.txt>), the README and the [launcher's guide](launcher.md). Run `python -B -m unittest discover tests` and the recorded runs of both editions, `--set levels` included ([how](../README.md#check-a-run-against-its-reference)). If anything in [port/](../port/) has changed, [compare it with the original](port.md) as well.
2. **Build.** Push to `main` or a `release-*` branch. The workflow runs the tests, builds both packages on Ubuntu 22.04 with the finished retail game in them, and tries them on Windows and six Linux systems with [check_package.py](https://github.com/CodaLilitari/psyq-recomp/blob/main/tests/check_package.py).
3. **Try them.** Download `windows` and `linux` from that run, and go through the list below on both systems.
4. **Write it down.** `docs/releases/vX.Y.Z.sha256` starts with the address of the run as a comment, then has a line for each file as `sha256sum` prints it. `docs/releases/vX.Y.Z.md` has the title as its first heading, an empty line, and the text, with complete addresses in its links. Those lead to the pages as they are at the tag, so the README and the guides have to be right for the day before you publish. Anything that goes into a package and changes after the run means building and trying again.
5. **Publish.** Start Release from the Actions page with the version. It checks the hashes, adds the source with the toolkit inside, makes the tag and publishes. Then download both files from the release page once and compare.

## With the real discs

- **Setup** of both editions from an empty data folder (retail's only checks and copies the disc, the prototype's compiles), one from the BIN and one from the CUE, one of them by dropping it on the window. The prototype's image while retail is chosen, a file that is no disc, and closing the window during setup.
- **`--smoke-test`** for both, and `python -B tools/check_mcp.py --package FOLDER --edition us` and `p1999`, which replays the recorded routes.
- **Coming from the last version**, with its data folder and a save in it: the save stays, retail moves to the finished game, the prototype builds again, and both play.
- **A session** of each edition from the window: every settings page, a level, the game with the settings chosen, and back.
- **On a real Windows PC:** started with a double-click, and once more while it is open. One sharp window without a console, its buttons, a file dropped on it, both games with Direct3D 12 and sound, the mouse in first person, F11, and Escape twice back to the launcher.
- **The update** from the last version, once the release is out.

Wine 9 runs the Windows package as well, without a screen: with `SDL_VIDEO_DRIVER=dummy` and `SDL_AUDIO_DRIVER=dummy` the launcher takes `--setup-only` and `--smoke-test`, and `play.exe --renderer cpu` the recorded runs. That shows whether the game does the same there. It says nothing about the window, Direct3D or the sound.

## Building them yourself

On Ubuntu 22.04 with what the workflow installs. For the Windows package alone any Linux with Python 3.10 will do.

```sh
python3 -B psyq-recomp/tools/get_build_tools.py linux ../downloads
python3 -B psyq-recomp/tools/get_build_tools.py windows ../downloads
psyq-recomp/tools/linux/build_sdl3.sh ../downloads/SDL3-3.4.22.tar.gz ../sdl3
python3 -B tools/package_linux.py --downloads ../downloads --sdl ../sdl3 --out ../linux
python3 -B tools/package_windows.py --downloads ../downloads --out ../windows
```

What is in them, and why it works without a compiler on the player's computer: [psyq-recomp's notes on packages](https://github.com/CodaLilitari/psyq-recomp/blob/main/docs/packaging.md). [launcher.c](../launcher/launcher.c) is the launcher, [settings.tsv](../launcher/settings.tsv) the settings, and [setup_game.py](../launcher/setup_game.py) does what the buttons say. Its artwork is Coda's, drawn by [Art.cs](../launcher/Art.cs), whose first lines say how to run it.

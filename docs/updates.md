# Updating OpenMKSF on Windows

The launchers can check for new releases since Preview 2. **Automatic checks start off.** The retail and prototype settings are independent. Setup, play and MCP work offline.

## Coming from an earlier preview

From Preview 2, open setup and select **Check Now**. Preview 1 cannot check for updates. Extract the [matching Preview 3 ZIP](https://github.com/CodaLilitari/OpenMKSF/releases/tag/v0.1.0-preview.3) into a **new, writable folder outside Git** and start its launcher. Keep the old folder until the new copy works. Each version uses the same local disc copy and memory card for that edition. Back up [your save](windows-launcher.md#saves-and-recovery) before changing versions. The launcher may rebuild the local player when you change versions. A rebuild needs about 650 MB free in addition to the new package.

## Choose when to check

On the [one-time setup screen](windows-launcher.md#4-play-again-or-change-settings), select **Check Now** for a single request or tick **Automatic Update Checks** to remember your preference. To change it later, reopen setup with **Level select** in the `app` folder. You can close the window immediately after changing the check box. In PowerShell, run one of these commands from the corresponding extracted folder.

| Action | US retail | May 1999 prototype |
| --- | --- | --- |
| Open settings | `.\OpenMKSF-US.exe --setup` | `.\OpenMKSF-Prototype.exe --setup` |
| Check once | `.\OpenMKSF-US.exe --check-updates` | `.\OpenMKSF-Prototype.exe --check-updates` |

When enabled, the launcher checks on a normal launch after setup, once 24 hours have passed since the last successful check. It sends a request to [GitHub's public release list](https://api.github.com/repos/CodaLilitari/OpenMKSF/releases?per_page=100). It sends no disc contents, file paths, game state or saves. A failed automatic check lets the current copy start. A manual check reports connection errors. Checking once leaves the setting unchanged.

The launcher saves `auto-update.txt` and the `last-update-check` timestamp under `%LOCALAPPDATA%\OpenMKSF\us` or `%LOCALAPPDATA%\OpenMKSF\p1999`. Unticking removes the preference file. No scheduled task or background service is installed. Specifying a disc, opening setup, running `--setup-only` or `--smoke-test`, and starting an agent session all skip automatic checks.

## Install a version

1. Read the offered version. **Details** shows the destination and expected SHA-256. **Later** continues normal startup. **Back** returns to setup after a manual check.
2. Select **Install and Open** to approve this download. The launcher checks the offer again, downloads that edition's ZIP and checks its size and SHA-256 against GitHub's metadata. It also validates the package layout, version and edition before opening the new launcher. This relies on GitHub and the project account. The ZIP and executable are unsigned.
3. Use the new folder from then on. For example, the retail folder for version `v1.0.0` would be `OpenMKSF-US-v1.0.0` beside the current directory. Update your shortcuts and [MCP paths](agent.md) manually. The old launcher remains available. Running it again can trigger another player rebuild.

The updater leaves an existing destination alone. If installation fails, check the message, free space and folder permissions. Keep using your current launcher or extract the matching ZIP manually to a fresh folder. The [setup code](../launcher/setup_game.py) tests a newly built player before replacing the current player. Avoid running setup while an agent session is using it.

## Release checklist

- Set `VERSION` in [package_windows.py](../tools/package_windows.py) to the exact intended tag before packaging. Use `vX.Y.Z-preview.N` for a GitHub prerelease and `vX.Y.Z` for a stable release. Versions sort numerically. A preview can advance to another preview or a stable version. Stable versions only offer later stable releases.
- Publish both edition ZIPs under their [standard names](windows-launcher.md) and include `SHA256SUMS.txt`. The [helper](../launcher/update_mksf.py) scans the latest 100 release entries and requires a unique uploaded asset for the edition, with a GitHub SHA-256 digest. It rejects incomplete releases, downloads over 128 MiB and archives with more than 4,096 entries or 512 MiB of uncompressed data.
- Run the [offline updater tests](../tests/test_update_mksf.py) and [Windows consent and handoff test](../tests/test_launcher_updates.py). Test both actual archives against an older version in disposable folders before publishing, and let the older version's updater find and install the release once it is out.
- A cloud session may push commits but neither tags nor releases. GitHub's release form does both: it creates the tag from the commit chosen under **Target**, and takes the ZIPs.

The [OpenMKGold update workflow](https://github.com/CodaLilitari/OpenMKGold/blob/548f171bd0fad78d36c53b8451c3b70ea8171d72/docs/updates.md) informed the opt-in setting, per-download approval and side-by-side installation. The [WinForms controls](../launcher/Updates.cs) and the Python helper are specific to OpenMKSF.

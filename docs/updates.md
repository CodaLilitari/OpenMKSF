# Updates

The launcher can look for a new version. It does so only if you ask: with **Updates** on its first page, or once a day if you choose that under **Settings**, **Game**. Setup, play and [agent sessions](agent.md) never need a network.

> This describes v0.2.0 and later. Preview 3's launchers work [a little differently](https://github.com/CodaLilitari/OpenMKSF/blob/v0.1.0-preview.3/docs/updates.md).

- **What is sent.** One request to GitHub for [the latest release](https://api.github.com/repos/CodaLilitari/OpenMKSF/releases/latest). Nothing about you, your disc or your saves goes with it.
- **What happens then.** If there is a new version, the launcher says so. It is downloaded only when you press **Download and open** on its page.
- **What is checked.** The size and the SHA-256 that GitHub publishes, that the archive has the files of a launcher and nothing outside its folder, and the package's own digest. This trusts GitHub and the project's account. The packages are not signed.
- **Where it goes.** Into a new folder beside the current one, such as `OpenMKSF-v0.3.0`. The version you have stays as it is. Both use the same discs, saves and settings. Each edition is built again when you first play it, from the copy of your disc.

Change your shortcuts and [MCP paths](agent.md) to the new folder yourself.

## From Previews 1 to 3

Download the new version by hand, once, extract it into a new folder and start it. The previews have a launcher for each edition and look for files of those names, which v0.2.0 no longer has. Your disc copies and saves are found where they are.

The shared [updater](https://github.com/CodaLilitari/psyq-recomp/blob/main/tools/psxupdate.py) is psyq-recomp's. Its idea, opt-in checks and a new folder for each version, came from [OpenMKGold](https://github.com/CodaLilitari/OpenMKGold/blob/548f171bd0fad78d36c53b8451c3b70ea8171d72/docs/updates.md).

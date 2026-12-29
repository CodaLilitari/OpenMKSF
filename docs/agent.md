# Offline agent sessions

The [OpenMKSF MCP server](../tools/mksf_mcp.py) starts a separate, paused player from your own installed game. It uses standard input and output. Each server process controls one offline, single-player session in a temporary directory. It opens no network port, launches no updater, reads no physical controls and mounts no memory card. Normal play and its saves stay separate.

**Use a trusted client.** The `screenshot` tool sends that client a PNG of the game display. If the client uses a hosted service, it may send the image there. Keep captures private. The server has no desktop capture, general file access tool, shell command or memory editor.

## With the download

1. [Set the edition up](launcher.md) with your own disc.
2. In a client that supports MCP over stdio, add the edition you want. This example uses an `mcpServers` file. Replace both paths with the absolute paths in your extracted folder. For the prototype, use `p1999` in place of `us` and another server name, such as `openmksf-prototype`.

```json
{
  "mcpServers": {
    "openmksf-us": {
      "command": "C:\\Games\\OpenMKSF\\app\\python\\python.exe",
      "args": ["-I", "-B", "-X", "utf8", "C:\\Games\\OpenMKSF\\app\\tools\\mksf_mcp.py", "--edition", "us"]
    }
  }
}
```

On Linux the command is `app/python/bin/python3`.

The launcher can be used by an agent too, on Windows and with a client that controls programs: [its buttons have names](launcher.md#without-a-mouse) and can be pressed in the background. The game's window has nothing of the kind. For playing, this server is the better way.

The bundled interpreter needs no pip install. Connecting only lists tools. Call `start` to run the game. Allow up to six minutes for a recorded route, and up to two minutes for a long step. If a client has a shorter timeout, increase it or try `boot` first. Use `stop` before switching routes or updating a package. After an update, run the new launcher once and point the client at that folder.

## Try a session

| Tool | Example arguments | Result |
| --- | --- | --- |
| `start` | `{"preset":"title"}` | Replays the title route and pauses at frame 6,000. |
| `start` | `{"preset":"title","level":"gateway"}` | The same, and the next new game starts at [that level](levels.md). Preview 3 or later. |
| `screenshot` | `{}` | Returns the game image, state and `frame_sha256` without advancing. |
| `step` | `{"sequence":[{"frames":2,"p1":["start"]},{"frames":60}]}` | Holds Start for two frames and releases it for sixty. |
| `step` | `{"frames":12,"p1":["up","cross"]}` | Holds both buttons for twelve frames. |
| `state` | `{}` | Reports `target`, `frame`, guest `cycles` and the last latched `buttons` mask. |
| `stop` | `{}` | Closes the player and removes session files. |

The default `boot` preset pauses at frame 1. Both editions also support `movie` (1,200), `title` (6,000) and `jax` (16,000). Only the prototype supports `sonya` (16,000). `level` goes with `boot`, `movie` and `title`; the longer routes play in the Warehouse. These routes replay the controller inputs in the [retail](../data/runs-us.json) and [prototype](../data/runs-p1999.json) manifests from boot. Check `cycles` and `frame_sha256` there, in the files of the version you run: up to v0.2.0 the picture was [drawn by other rules](handoff.md#the-picture-as-a-console-draws-it-29-december-2026), and [its files](https://github.com/CodaLilitari/OpenMKSF/tree/v0.2.0/data) have other hashes. The hash covers the original CPU frame in P6 PPM format before PNG encoding. It excludes desktop UI and HD presentation.

At paused frame F, the next hold applies to F through F + N − 1. Omit `p1` to release all buttons. The default duration is one frame. Each call allows one hold or up to 128 holds in `sequence`, with 7,200 frames total. In ascending bit order, the available buttons are `select`, `l3`, `r3`, `start`, `up`, `right`, `down`, `left`, `l2`, `r2`, `l1`, `r1`, `triangle`, `circle`, `cross` and `square`.

## Source builds

Use Python 3.10+ and the matching player from [build_play.py](../tools/build_play.py) built against the pinned toolkit. Supply the native host player, original extracted PlayStation boot file and disc separately. The server validates the disc and boot hashes. Choose the matching native player yourself. Packaged mode accepts no path overrides.

```sh
python -B tools/mksf_mcp.py --target us --game /work/build/mksf-play --exe /work/extracted/SLUS_008.24 --disc /work/disc/us.bin
python -B tools/mksf_mcp.py --target p1999 --game /work/build/mksf-play-p1999 --exe /work/prototype/PSX.EXE --disc /work/disc/prototype.bin
```

For work on the port itself, psyq-recomp's [Python client](https://github.com/CodaLilitari/psyq-recomp/blob/main/docs/agent.md#from-python) drives a [headless build](../README.md#recompile-and-run-headless) without this server. It can also read and write the game's memory and go back to an earlier moment.

## Verify a packaged player

After setup, run the [package check](../tools/check_mcp.py) from the source tree of the same version with a trusted extracted download. Omit `--preset` to check every route for that edition. It compares cycle counts and frame hashes, checks that a PNG came back and exercises button press and release. Captures stay in memory on the client side.

```sh
python -B tools/check_mcp.py --package ../OpenMKSF --preset movie
python -B tools/check_mcp.py --package ../OpenMKSF --edition p1999
```

The [bridge tests](../tests/test_mksf_mcp.py) use a synthetic player. The interface follows [OpenMKGold's agent workflow](https://github.com/CodaLilitari/OpenMKGold/blob/548f171bd0fad78d36c53b8451c3b70ea8171d72/docs/agent.md). OpenMKSF implements the controller timing and CPU captures through the toolkit's `--agent-stdio` mode.

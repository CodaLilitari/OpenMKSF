# Disc notes: US, SLUS-00824

Everything here was read from Andrei's copy of the US disc on 15 December 2026 with `psyq-recomp/tools/psxdisc.py`, `psyq-recomp/tools/psxscan.py` and `tools/mksf_cdf.py`. Figures from psxscan are heuristic counts and move as its analysis improves; those below are of 21 December.

## The image

- One data track, `MODE2/2352`, 135,963 sectors (319,784,976 bytes). CRC32 `fb8acac5`, MD5 `143dd30cd0412f1d25e06204f6a1d2b5`, SHA-1 `f6158493b87c456543853754366ce665ca6f28e0`, SHA-256 `3d954700…7e8925ab` ([data/disc-us.json](../data/disc-us.json)). These are the forms redump.org lists; nobody has compared them with its entry yet.
- Primary volume descriptor: system `PLAYSTATION`, no volume name, publisher `MIDWAY HOME ENTERTAINMENT, INC.`, 135,963 blocks. The creation field reads `0000061310005800` with a time-zone byte of `0x24` (+9 hours). If `0000` stands for the year 2000 (a guess), the disc was mastered on 13 June 2000.
- Sector 4 carries the licence text `Licensed by Sony Computer Entertainment Amer ica`, spaced as on every American disc.
- `SYSTEM.CNF`: `BOOT = cdrom:\SLUS_008.24;1`, `TCB = 4`, `EVENT = 10`, `STACK = 801fff00`.

## Files

Seventeen files, all in the root directory ([data/disc-files-us.tsv](../data/disc-files-us.tsv) has sectors, XA attributes and hashes).

| File | First sector | Bytes | What it is |
| --- | ---: | ---: | --- |
| `SYSTEM.CNF` | 23 | 69 | boot configuration |
| `SLUS_008.24` | 24 | 677,888 | the executable (dated 12 June 2000) |
| `SF.CDF` | 355 | 21,067,776 | Midway's archive: everything but the movies ([below](#sfcdf)) |
| 13 `.STR` files | | | movies; all but `LEGAL.STR` carry Form 2 (XA audio) sectors |
| `JUNK.PAD` | 121,164 | 30,000,000 | padding, dated 16 April 1999; presumably to move data on the disc (guess) |

The movies: `MIDWAY`, `LEGAL`, `TITLE`, `INTRO`, `TRANS1` to `TRANS4`, `BOSSROOM`, `ENDING`, `CREDITS`, `JAXSPCH`, `JAXSPCH2`.

## The executable

- `SLUS_008.24`, SHA-256 `cf4410711ed39bb9384f2ff489b357d85d7fa0e7cdd7781d689fbc94a4c3e9d8`. One segment loaded at `0x80010000` up to `0x800B5000` (675,840 bytes; the header's size matches the file). Entry point `0x8007D590`. `gp0` is 0, so there is no `$gp`-relative data. The header asks for the stack at `0x801FFFF0`; `SYSTEM.CNF` sets `0x801FFF00`.
- **Code and data.** 553,232 bytes (81.9%) are code, with 2,316 function starts: 1,328 called with `jal`, 252 found through code addresses kept in data or built by code (callbacks, mostly with no stack frame of their own), and 369 that nothing in the executable refers to. Some of those are named by a level overlay or a data file, and the rest may be leftovers, like the SELECT LEVEL screen ([levels.md](levels.md#us-retail)). Code ends at `0x8009B168`; tables and strings follow. (Earlier surveys found fewer: 70.4% and 1,858 starts at first, then 79.1% and 2,131 for most of December, until four levels stopped on functions it had missed: [thirteenth run](thirteenth-run.md).)
- **Where the libraries start.** `0x8007D590`, the entry point, is taken as the start of the linked libraries (a guess with evidence): no function below it touches an I/O register, the 87 functions that do lie between `0x8007DC40` and `0x800982EC`, and the 57 BIOS call stubs lie between `0x8008D4E4` and `0x80090BFC`. That leaves 1,604 game functions below it and 712 library functions from it. The entry point itself is PSY-Q's start-up code, and the first recompiled run confirmed the libraries above it by what they print and do ([first-run.md](first-run.md)).
- **Library versions.** Three RCS strings and a banner sit in the data:
  - `$Id: intr.c,v 1.75 1997/02/07 09:00:36 makoto Exp $`
  - `$Id: bios.c,v 1.86 1997/03/28 07:42:42 makoto Exp yos $`
  - `$Id: sys.c,v 1.140 1998/01/12 07:52:27 noda Exp yos $`
  - `Library Programs (c) 1993-1997 Sony Computer Entertainment Inc., All Rights Reserved.`

  The file names fit libetc (`intr.c`), libcd (`bios.c`) and libgpu (`sys.c`); confirm by behaviour.
- **Hardware, through the libraries only.** 404 register accesses in 87 functions, almost all through the 96 data words that hold an I/O address: SPU 106 accesses in 19 functions, DMA 78 in 28, CD-ROM 65 in 15, GPU 51 in 19, interrupt controller 30 in 16, controller and memory-card port 26 in 9, memory control 17 in 7, timers 16 in 9. The scratchpad (fast RAM, not hardware) is used by one function, `0x80010000`, the first in the executable.
- **BIOS calls.** 57 stubs: 23 to the A table, 31 to B, 3 to C. They include `printf` (called from 55 places), the memory-card functions (`InitCard`, `StartCard`, `StopCard`, `write_card_sector`, `allow_new_card`), file functions used on memory cards (`FileOpen` to `FileDelete`, `firstfile`, `nextfile`), events, the BIOS pad functions and `SysEnqIntRP`/`SysDeqIntRP`.
- **The GTE.** 2,142 GTE instructions in 105 functions, 1,764 of them inline in 66 game functions. Commands seen: MVMVA 96, RTPT 16, GPL 15, SQR 14, RTPS 13, DPCS 13, GPF 13, NCLIP 11, AVSZ3 4, OP 2, AVSZ4 1.
- **The boundary.** Game code calls 160 library functions ([data/library-boundary-us.tsv](../data/library-boundary-us.tsv)). 16 are BIOS stubs, 18 use the GTE, 9 touch I/O registers themselves (SPU 3, interrupt controller 2, CD-ROM 2, one of them with DMA and memory control, GPU with timers 1, timers 1), and 117 show no direct sign yet: they reach the hardware through other library functions, or are pure (string, maths, primitive set-up). Naming them is the next step.
- **The libraries, named by behaviour.** `psxscan.py --identify` labels each library function from the registers it touches, its GTE use, the BIOS calls it makes and the strings it prints, then from the labelled functions it calls, then by locality: 390 of 712 labelled, in 51 contiguous ranges ([data/libraries-us.tsv](../data/libraries-us.tsv)). The link order reads: start-up code, libpad with libsio (it touches SIO0), libspu, libcd (`0x80082C4C..0x80086E24`, 73 functions), libgte, libgpu (58), the BIOS stub pool, libapi, libcard, a still-unknown block, libsnd. All five hand-named library functions in the config match, but `VSync` (`0x80081F8C`), which polls GPUSTAT: the tool calls it libgpu, the config says libetc by what it does (it is libetc's). The last range, from `0x8009866C`, is probably not PSY-Q at all: the game sets up a sound library there (`mkmsf.wmd` and `mkmsf.wsd`). Of the 160 boundary functions, 92 now carry a library guess (libgte 26, libcd 21, BIOS stubs 16, libgpu 15, libcard 5, libsnd 4, libspu 3, libpad 1, libapi 1) and 68 stay unknown. The full per-function table stays with the local disc work. This makes it, and the two tables in `data/`:

  ```sh
  python -B psyq-recomp/tools/psxscan.py ../psx-work/extracted/SLUS_008.24 --lib-start 0x8007d590 --identify --roots 0x80084bbc --tsv ../psx-work/functions-us.tsv --boundary data/library-boundary-us.tsv --libraries data/libraries-us.tsv
  ```

- **Calls out of the executable.** Eleven calls to eight addresses outside it: `0x80122860`, `0x80122A80` and `0x80123C5C` in the level overlay region, and `0x801276C4`, `0x80127828`, `0x801278A4`, `0x80127960` and `0x80127ED4` in the movie overlay.

## SF.CDF

- **Format.** A table of 20-byte records at the start: a 12-byte name (NUL-padded unless it fills all 12), then two little-endian words. Record 0 holds the archive's own name (`sf.cdf`), the number of members, that is of the records after it (344), and the archive's size (21,067,776, the file's size). Every other record holds a byte offset from the start of the archive and a size. In `SF.CDF` the offsets are multiples of 2,048; in the archives inside it, members are packed from the end of the table, at most two bytes apart. Members can be archives in the same format: 17 are, and nesting gives 1,405 members in all ([data/cdf-us.tsv](../data/cdf-us.tsv)).
- **The count, corrected.** Until the second run, `tools/mksf_cdf.py` read the count as including record 0, and so missed the last member of every archive, 18 in all. The game's own reader asked for one of them by name, `loadscrn.rgb`, the last member of `SF.CDF` ([second-run.md](second-run.md#the-loading-picture)); the nested archives' tables also end one record later, right where their first member starts.
- **Contents by extension:** `.lvl` 958, `.skn` 174, `.map` 57, `.lsd` 53, `.mb` 34, `.tsq` 31, `.ovr` 22, `.bsp` 21, `.lcd` 19, `.cdf` 17, `.txd` 15, and one each of `.wmd`, `.wsd`, `.bin` and `.rgb`.
- **`loadscrn.rgb`** (28,800 bytes) is a 180×80 picture of the word `loading...` in 16-bit pixels, each stored with its bytes swapped: the game swaps them back after reading it ([second-run.md](second-run.md#the-loading-picture)).
- **Guesses from names**, not yet from contents: `.skn` are characters (`jaxsk.skn`, `kano2sk.skn`, `tasia.skn`, `goro.skn`), `.lvl` are objects and items (`shotgun.lvl`, `keycard.lvl`, `medipack.lvl`), `.mb` are motion banks (`mot_goro.mb`, `mot_tsia.mb`), `.lcd` and `.lsd` come in pairs per level (`JAXWHSE1.lcd`, `JAXWHSE1.lsd`), and `MKMSF.WMD` with `MKMSF.WSD` is the sound set. The `.map` files are binary.
- **Map names.** The archive's `.map` files include twelve that fit nothing in the game's own list of levels, `resort`, `hotel`, `smugg` and `dock` among them. Ten carry the names of levels in the May 1999 prototype; what retail kept of those levels is these small files, without geometry or textures ([levels.md](levels.md#may-1999-prototype)).

## Overlays

22 members of `SF.CDF` end in `.ovr` ([data/overlays-us.tsv](../data/overlays-us.tsv) has sizes, hashes, load addresses and the evidence for each).

- **The level overlays** (the 18 from `level1.ovr` to `level13b.ovr`) share one region at `0x80122600`, now confirmed from the loader itself: the executable's level table at `0x800ABBB8` holds `{data ptr, name}` pairs, `0x800719D8` indexes it by the halfword at `0x801195D0` and loads through `0x800220BC`, which reads the member into an allocated buffer and copies it to the address stored at `0x80011878` — `0x80122600`, for every one of them. The executable then reads fields from the per-level structure the table points into inside the loaded overlay, and calls three fixed addresses in the region (`0x80122860`, `0x80122A80`, `0x80123C5C`), which each overlay implements or leaves blank as its level needs. They are small (936 to 20,596 bytes), most begin with strings (`NEED KEY`, `EXIT LEVEL`), and they call into the executable. `level21.ovr` (248 bytes) is never loaded: the table's row for "Test Area 000" points into it, but names no file ([levels.md](levels.md#us-retail)). `level22.ovr` is empty.
- **The movie overlay** `movilib.ovr` loads at `0x80127674`, the address stored at `0x80011870`, through `0x8002203C`. That is `0x80122600` plus the size of `level1.ovr`, the largest level overlay: the linker placed it after the level region. All 15 calls inside it land on function starts at that address, and the executable calls five addresses in it. It begins with `MDEC_rest:bad option(%d)`, a message of Sony's MDEC library, and its seven I/O functions touch only the MDEC and DMA. **So part of PSY-Q lives in an overlay**, and the movie replacement has to cover code outside the executable.
- `mot_base.ovr` is data despite the name, and shares the movie region: the same loader `0x8002203C` reads it to `0x80127674` for gameplay (three call sites), over the movie library. It starts with the words `0xABCD0123` and `0x00015EE0`, and nothing calls into it. The words stored beside the two destinations (`0x80127674`/`0x16800`, `0x80122600`/`0x5800`) read as address-and-size pairs; both files that share the movie region fit its size.
- **Why files get read twice.** The member reader (`0x80021AE8`) checks every sector's header position against the expected LBA and restarts the whole member on a mismatch, twenty times, after which `0x80021A5C` sets mode `A0h` (double speed, whole sector), seeks and pauses, and the read goes again. A stale sector from an unpaused stream fails the first attempt on the sound files at boot, so each appears twice back to back ([second run](second-run.md#what-ran)). After the movies, which leave the drive in mode `C0h` (2,048-byte sectors), every header check fails until the reset: that is `mot_base.ovr`'s repeated reads in the [third run](third-run.md#open-questions). Both are the game's loader working as written.

## Memory map, as far as known

| Range | What |
| --- | --- |
| `0x80010000`–`0x800B5000` | `SLUS_008.24`; its last 1,160 bytes, from `0x800B4B78`, are zeros |
| `0x800B4B78`–`0x80122600` | uninitialised data (BSS), which PSY-Q's start-up clears ([first run](first-run.md#what-ran)); the head of Midway's process list (`0x801044F0`) and the loader's sector buffer (`0x8010F120`) are in it |
| `0x80122600`–`0x80127674` | level overlay region (the size of `level1.ovr`; the stored size word says `0x5800`) |
| `0x80127674`–`0x80139224` | `movilib.ovr`, or `mot_base.ovr` (data) over it during gameplay |
| `0x80122604`–`0x801F8004` | the BIOS heap, as the start-up's `InitHeap(0x80122604, 0xD5A00)` sets it. The overlay regions lie inside it, and in the third run the game calls `malloc` once, for 4 bytes, so it presumably manages this memory itself (a guess) |
| up to `0x801FFF00` | stack (`SYSTEM.CNF`) |

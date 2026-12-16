# Disc notes: US, SLUS-00824

Everything here was read from Andrei's copy of the US disc on 15 December 2026 with `psyq-recomp/tools/psxdisc.py`, `psyq-recomp/tools/psxscan.py` and `tools/mksf_cdf.py`. Figures from psxscan are heuristic counts; they will move as its analysis improves.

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
- **Code and data.** Following control flow reaches 511,868 bytes (75.7%) as code, with 2,060 function starts: 1,279 called with `jal`, 196 found through code addresses kept in data, mostly callbacks with no stack frame of their own. Code ends at `0x8009B168`; tables and strings follow. (The first survey, earlier on 15 December, counted 70.4% and 1,858 starts; it did not yet follow frameless callbacks or switch tables whose base sits in a saved register. psyq-recomp's analysis module does.)
- **Where the libraries start.** `0x8007D590`, the entry point, is taken as the start of the linked libraries (a guess with evidence): no function below it touches an I/O register, the 71 functions that do lie between `0x8007DCA8` and `0x800982EC`, and the 57 BIOS call stubs lie between `0x8008D4E4` and `0x80090BFC`. That leaves 1,472 game functions below it and 588 library functions from it. The entry point itself is PSY-Q's start-up code, and the first recompiled run confirmed the libraries above it by what they print and do ([first-run.md](first-run.md)).
- **Library versions.** Three RCS strings and a banner sit in the data:
  - `$Id: intr.c,v 1.75 1997/02/07 09:00:36 makoto Exp $`
  - `$Id: bios.c,v 1.86 1997/03/28 07:42:42 makoto Exp yos $`
  - `$Id: sys.c,v 1.140 1998/01/12 07:52:27 noda Exp yos $`
  - `Library Programs (c) 1993-1997 Sony Computer Entertainment Inc., All Rights Reserved.`

  The file names fit libetc (`intr.c`), libcd (`bios.c`) and libgpu (`sys.c`); confirm by behaviour.
- **Hardware, through the libraries only.** 375 register accesses in 71 functions, almost all through the 96 data words that hold an I/O address: SPU 101 accesses in 15 functions, DMA 63 in 23, CD-ROM 63 in 13, GPU 50 in 18, interrupt controller 27 in 13, controller and memory-card port 25 in 8, memory control 17 in 7, timers 14 in 7. The scratchpad (fast RAM, not hardware) is used by one function.
- **BIOS calls.** 57 stubs: 23 to the A table, 31 to B, 3 to C. They include `printf` (called from 55 places), the memory-card functions (`InitCard`, `StartCard`, `StopCard`, `write_card_sector`, `allow_new_card`), file functions used on memory cards (`FileOpen` to `FileDelete`, `firstfile`, `nextfile`), events, the BIOS pad functions and `SysEnqIntRP`/`SysDeqIntRP`.
- **The GTE.** 1,575 GTE instructions in 82 functions, 1,264 of them inline in 58 game functions. Commands seen: MVMVA 88, RTPT 14, GPF 13, RTPS 11, NCLIP 9, DPCS 5, AVSZ3 4, GPL 3, SQR 2, AVSZ4 1.
- **The boundary.** Game code calls 159 library functions ([data/library-boundary-us.tsv](../data/library-boundary-us.tsv)). 16 are BIOS stubs, 18 use the GTE, 8 touch I/O registers themselves (SPU 3, interrupt controller 2, GPU with timers 1, CD-ROM 1, timers 1), and 117 show no direct sign yet: they reach the hardware through other library functions, or are pure (string, maths, primitive set-up). Naming them is the next step.
- **Calls out of the executable.** Ten calls to eight addresses outside it: `0x80122860`, `0x80122A80` and `0x80123C5C` in the level overlay region, and `0x801276C4`, `0x80127828`, `0x801278A4`, `0x80127960` and `0x80127ED4` in the movie overlay.

## SF.CDF

- **Format.** A table of 20-byte records at the start: a 12-byte name (NUL-padded unless it fills all 12), then two little-endian words. Record 0 holds the archive's own name (`sf.cdf`), the number of records including itself (344) and the archive's size (21,067,776, the file's size). Every other record holds a byte offset from the start of the archive (always a multiple of 2,048) and a size. Members can be archives in the same format: 17 are, and nesting gives 1,387 members in all ([data/cdf-us.tsv](../data/cdf-us.tsv)).
- **Contents by extension:** `.lvl` 958, `.skn` 174, `.lsd` 53, `.map` 51, `.mb` 34, `.ovr` 22, `.bsp` 21, `.tsq` 21, `.lcd` 19, `.cdf` 17, `.txd` 15, `.wmd` 1, `.wsd` 1.
- **Guesses from names**, not yet from contents: `.skn` are characters (`jaxsk.skn`, `kano2sk.skn`, `tasia.skn`, `goro.skn`), `.lvl` are objects and items (`shotgun.lvl`, `keycard.lvl`, `medipack.lvl`), `.mb` are motion banks (`mot_goro.mb`, `mot_tsia.mb`), `.lcd` and `.lsd` come in pairs per level (`JAXWHSE1.lcd`, `JAXWHSE1.lsd`), and `MKMSF.WMD` with `MKMSF.WSD` is the sound set. The `.map` files are binary.
- **Map names.** The executable's level names read Warehouse, Sewer 1 to 3, Garage, Office 1 and 2, Canyons, Tunnels, Towers, Gateway, Outworld 1 to 3, their bosses, `Test Area 000` and `Fight Arena`. The archive's `.map` files also carry names the executable never shows, such as `resort`, `hotel`, `smugg` and `dock`. Whether those are cut levels is an open question. The executable also holds the strings `SELECT LEVEL` and `CHEATS`.

## Overlays

22 members of `SF.CDF` end in `.ovr` ([data/overlays-us.tsv](../data/overlays-us.tsv) has sizes, hashes, load addresses and the evidence for each).

- **The level overlays** (`level1.ovr` to `level13b.ovr`, `level21.ovr`; `level22.ovr` is empty) share one region at `0x80122600`. Confirmed for `level1.ovr`: 9 of the 13 calls inside it land on function starts at that address, and the executable calls three addresses in that region. For 11 of the other 18, absolute addresses in their code point at the starts of their own strings at that address; for the remaining 7 the address is assumed. They are small (248 to 20,596 bytes), most begin with strings (`NEED KEY`, `EXIT LEVEL`), and they call into the executable.
- **The movie overlay** `movilib.ovr` loads at `0x80127674`, which is `0x80122600` plus the size of `level1.ovr`, the largest level overlay: the linker placed it after the level region. All 15 calls inside it land on function starts at that address, and the executable calls five addresses in it. It begins with `MDEC_rest:bad option(%d)`, a message of Sony's MDEC library, and its seven I/O functions touch only the MDEC and DMA. **So part of PSY-Q lives in an overlay**, and the movie replacement has to cover code outside the executable.
- `mot_base.ovr` starts with the words `0xABCD0123` and `0x00015EE0` and no code was found in it: probably data despite the name (guess).

## Memory map, as far as known

| Range | What |
| --- | --- |
| `0x80010000`–`0x800B5000` | `SLUS_008.24` |
| from `0x800B5000` | addressed by the executable and the overlays: presumably its uninitialised data (guess) |
| `0x80122600`–`0x80127674` | level overlay region (the size of `level1.ovr`) |
| `0x80127674`–`0x80139224` | `movilib.ovr` |
| up to `0x801FFF00` | stack (`SYSTEM.CNF`) |

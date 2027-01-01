# Ghost Ship

<a href="art/cover.png"><img src="art/cover.png" width="300" alt="Ghost Ship box art"></a>

A haunted warship drifts above the clouds. Board it, battle its ghostly crew, find hidden passages, and take the Soulblade from Demos. An eight-deck, turn-based dungeon adventure for 8086-era DOS PCs and real-mode ELKS.

## Download and play

- [Download GHOST.COM](https://github.com/astrobleem/ghost-ship/releases/latest/download/GHOST.COM) (36 KB)
- [Instruction manual](MANUAL.md) ([PDF](MANUAL.PDF) | [DOS text](MANUAL.TXT))
- [Release downloads](https://github.com/astrobleem/ghost-ship/releases/latest)

**DOS:** run `GHOST.COM` directly. **ELKS:** install [dos2elks](https://github.com/toncho11/w16_dos2elks), copy `GHOST.COM`, and run `dos2elks GHOST.COM`.

Press **D** for a short live tutorial (any key returns to the title), or **1/Enter** to start your voyage. **Esc** saves your voyage in `GHOST.SAV` and quits, and **C** on the title takes you back to it.

![Ghost Ship title](docs/title.png)
![A chain of powder kegs on the Great Gangway](docs/blast.png)

It runs on an 8088 with DOS 2 or later and any 80-column display: Tandy 1000, PCjr, CGA, EGA, VGA, or monochrome. A Tandy's three-voice chip plays the sound if there is one, otherwise the PC speaker does. Under ELKS the game is silent, and keeps away from ports and video memory.

| Switch | |
|---|---|
| `/Q` | Start with the sound off. **B** turns it on and off. |
| `/S 42` | Sail voyage 42. The chart shows each voyage's number. |
| `/B` | Draw through the BIOS, for a display that is not quite compatible. |
| `/V` | On a CGA-compatible card that never snows, skip waiting for retrace. |

## Build

Use Open Watcom v2 with the 16-bit DOS target. Set `WATCOM` and run `./build.sh` (Linux) or `build.ps1` with Watcom on PATH (Windows). The result is `bin/GHOST.COM`.

`./test.sh` runs the rules, the save file and every screen on the build machine, with no DOS or emulator. `python3 art/title.py` redraws the title scene, and `python3 docs/manual.py` rebuilds the DOS text and PDF manuals from `MANUAL.md`.

GPLv3; see [LICENSE](LICENSE).

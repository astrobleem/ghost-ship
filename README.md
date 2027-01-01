# Ghost Ship

<a href="art/cover.png"><img src="art/cover.png" width="300" alt="Ghost Ship box art"></a>

A haunted warship drifts above the clouds. Board it, battle its ghostly crew, find hidden passages, and take the Soulblade from Demos. An eight-deck, turn-based dungeon adventure for 8086-era DOS PCs and real-mode ELKS.

## Download and play

- [Download GHOST.COM](https://github.com/astrobleem/ghost-ship/releases/latest/download/GHOST.COM) (36 KB)
- [Instruction manual](MANUAL.md) ([PDF](MANUAL.PDF) | [DOS text](MANUAL.TXT))
- [Release downloads](https://github.com/astrobleem/ghost-ship/releases/latest)

**DOS:** run `GHOST.COM` directly. **ELKS:** install [dos2elks](https://github.com/toncho11/w16_dos2elks), copy `GHOST.COM`, and run `dos2elks GHOST.COM`.

Press **D** for a short live tutorial (any key returns to the title), or **1/Enter** to start your voyage.

![Ghost Ship title](docs/title.png)
![The Great Gangway](docs/ship.png)

## Build

Use Open Watcom v2 with the 16-bit DOS target. Set `WATCOM` and run `./build.sh` (Linux) or `build.ps1` with Watcom on PATH (Windows). The result is `bin/GHOST.COM`.

GPLv3; see [LICENSE](LICENSE).

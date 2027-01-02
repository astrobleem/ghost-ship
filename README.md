# Ghost Ship

<a href="art/cover.png"><img src="art/cover.png" width="300" alt="Ghost Ship box art"></a>

A haunted warship drifts above the clouds. Board it, battle its ghostly crew, find hidden passages, and take the Soulblade from Demos. An eight-deck, turn-based dungeon adventure for 8086-era DOS PCs and real-mode ELKS.

## Download and play

- [Download GHOST.COM](https://github.com/astrobleem/ghost-ship/releases/latest/download/GHOST.COM) (38 KB)
- [Instruction manual](MANUAL.md) ([PDF](MANUAL.PDF) | [DOS text](MANUAL.TXT))
- [Release downloads](https://github.com/astrobleem/ghost-ship/releases/latest)

**DOS:** run `GHOST.COM` directly. **ELKS:** install [dos2elks](https://github.com/toncho11/w16_dos2elks), copy `GHOST.COM`, and run `dos2elks GHOST.COM`.

Press **D** for a short live tutorial (any key returns to the title), or **1/Enter** to start your voyage. **Esc** saves your voyage in `GHOST.SAV` and quits, and **C** on the title takes you back to it. The save before that is kept as `GHOST.BAK`, and **C** uses it if `GHOST.SAV` is missing or damaged.

![Ghost Ship title](docs/title.png)

![A chain of powder kegs on the Great Gangway](docs/blast.png)

| The Helm: the Captain holds the wheel | Black Keel: Demos raises his hand |
|---|---|
| [![The Helm](docs/helm.png)](docs/helm.png) | [![Demos' flame strike](docs/keel.png)](docs/keel.png) |

It runs on an 8088 with DOS 2 or later and any 80-column display: Tandy 1000, PCjr, CGA, EGA, VGA, or monochrome. A Tandy's three-voice chip plays the sound if there is one, otherwise the PC speaker does. Under ELKS the game is silent, and keeps away from ports and video memory.

| Switch | |
|---|---|
| `/Q` | Start with the sound off. **B** turns it on and off. |
| `/S 42` | Sail voyage 42. The chart shows each voyage's number. |
| `/B` | Draw through the BIOS, for a display that is not quite compatible. |
| `/V` | On a CGA-compatible card that never snows, skip waiting for retrace. |

## Build

Use Open Watcom v2 with the 16-bit DOS target. Set `WATCOM` and run `./build.sh` (Linux) or `build.ps1` with Watcom on PATH (Windows). The result is `bin/GHOST.COM`.

`./test.sh` checks the game on the build machine, with no DOS or emulator. It plays a whole voyage to the end, saves and resumes at every step of it, and makes each disk operation fail in turn to prove that the old save survives.

| To rebuild | Run |
|---|---|
| The title scene | `python3 art/title.py` |
| The PDF and DOS text manuals | `python3 docs/manual.py` |
| The cover | `art/cover/render.sh` |

The cover is a 3D model of the ship, rendered with Blender. Its lettering uses [Cinzel Decorative](art/cover/OFL-CinzelDecorative.txt) and [IM Fell DW Pica](art/cover/OFL-IMFell.txt), both under the Open Font License.

GPLv3; see [LICENSE](LICENSE).

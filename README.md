# Ghost Ship

**Episode I** is an eight-deck, turn-based dungeon adventure for 8086-era DOS PCs and ELKS. Board a haunted warship, fight its crew, uncover hidden passages, collect loot, and take the Soulblade from Demos.

![Ghost Ship title](docs/title.png)

## Download and play

[Download GHOST.COM](https://github.com/astrobleem/ghost-ship/raw/refs/heads/master/bin/GHOST.COM) (36 KB).

- **DOS:** run `GHOST.COM` directly.
- **Real-mode ELKS:** install [dos2elks](https://github.com/toncho11/w16_dos2elks), copy `GHOST.COM`, and run `dos2elks GHOST.COM`.

At the title, press **D** for a short live tutorial (any key returns to the title), or **1/Enter** to start a new voyage.

## Controls

| Key | Action |
|---|---|
| Arrows / numpad / I J K M | Move or bump a foe to attack |
| 7 / 9 / 1 / 3 | Diagonal movement |
| Space / W | Throw grenade / sweep with whip |
| H / . or 5 | Heal / wait |
| S | Search beside cracked boards |
| V | Chart, quest log and training |
| F / P / T | Train fencing, gunnery or toughness |
| R | Retry deck; after victory, new voyage |
| ? / Q / Esc | Guide / title / quit |

Chests contain randomized equipment and supplies; explore both secret rooms and train up to level five. Progress persists within a voyage, not across sessions.

![The Great Gangway](docs/ship.png)

## Build

Use Open Watcom v2 with the 16-bit DOS target. Set `WATCOM` and run `./build.sh` (Linux) or `build.ps1` with Watcom on PATH (Windows). The result is `bin/GHOST.COM`.

Gameplay is verified in DOS and real-mode ELKS emulation, and the game is playable on real vintage PC hardware.

GPLv3; see [LICENSE](LICENSE).

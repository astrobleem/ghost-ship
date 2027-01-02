# Ghost Ship — Instruction Manual

<a href="art/cover.png"><img src="art/cover.png" width="250" alt="Ghost Ship box art"></a>

## Board the ship

A silent warship hangs above the clouds. Below its decks, the stolen Soulblade calls to the dead. Your task is to find a way into the Black Keel, defeat Demos and break the curse.

Ghost Ship is a turn-based dungeon adventure. There is no need to race the clock: take a moment to read the deck, choose your next move, and watch how the crew responds.

## Getting started

- **DOS:** copy `GHOST.COM` to a directory and run it. No installer is required.
- **Real-mode ELKS:** install [dos2elks](https://github.com/toncho11/w16_dos2elks), copy `GHOST.COM`, then run `dos2elks GHOST.COM`.
- On the title screen, press **D** for the live demonstration. Any key returns to the title. Press **1** or **Enter** to start a new voyage, **C** to continue one, or **?** for the field guide.

## Controls

| Key | Action |
|---|---|
| Arrows / I J K M / keypad 8 4 6 2 | Move north, west, east or south. Bump a foe to attack. |
| 7 / 9 / 1 / 3 or U / O / N / , | Move northwest, northeast, southwest or southeast. |
| Space | Throw a grenade in the direction you face. |
| W | Sweep the nearby area with your whip. |
| H | Drink a healing draught. |
| S | Search beside cracked boards. |
| . or 5 | Wait one turn. |
| V | Open/close the ship's chart and character sheet. |
| F / P / T | Train fencing / gunnery / toughness if you have a point. |
| R, then R again | Retry from your arrival on this deck; after victory, sail again. |
| B | Turn the sound on or off. |
| ? | Field guide. |
| Q | Return to the title. Your voyage waits there: press C to go back. |
| Esc | Save the voyage and quit. |

## Read the deck

![The Great Gangway](docs/ship.png)

You are `@`, with an arrow showing your aim. The top of the screen shows health (HP), armor class (AC), level, experience, supplies, aim and turn count. The lower lines report objectives and combat results. Solid timber is the outer hull, lighter planking is a bulkhead, and each dot on the deck is one tile, which helps when you judge a throw.

| Symbol | Meaning |
|---|---|
| `H`, `R`, `G`, `M` | Hunters, riders, guards and maidens. Their adjacent number shows remaining HP; `+` means at least 10. |
| `T`, `C`, `B`, `X` | Battlemaster, captain, berserker and Demos. |
| `[]`, `!`, `w` | Keg, grenade supplies and whip charges. |
| `$?`, `+` | Treasure chest and healing draught. |
| `/+`, `A+` | Dancing Blade and silver plate. |
| `L*`, `&&` | Lodestone and anchor chains. |
| `#:` | Cracked boards hiding a passage. Search nearby or use a blast to reveal it. |
| `::` | Crates. A whip sweep or a blast clears them. |
| `>1`–`>8` | Hatches to other decks. Green is open; gray is locked. On a monochrome screen, open hatches are lit in reverse. |
| Red tiles | Demos' warning: move clear before the flame strike. |

## Fight to survive

Each successful movement, attack, search, drink or wait advances a turn. Nearby crew can follow and attack you. Bump an enemy to swing your blade; moving or bumping a wall changes your aim. Combat uses a d20 attack roll against armor class. A natural 1 misses; a natural 20 adds a second damage die.

Grenades travel up to five tiles. Kegs can be pushed or detonated in a chain, and your character is immune to ordinary blasts. Whip sweeps clear rubble and hit nearby foes. Use a healing draught before your HP gets too low. Demos also casts flame strikes, so watch for the red cross and step out of its reach.

When you are badly hurt, or Demos raises his hand, keys you typed ahead are thrown away so that you can stop and think.

## Find the Soulblade

1. Begin on the Great Gangway. Find the lodestone in the War Room on the left; it opens hatches to the Catapult Deck and Cargo Hold.
2. Collect the Battlemaster's token, the captain's seal, and the Berserker's brig key. The ship's chart shows which quest items you have.
3. Release both anchor chains in Smugglers' Run to reach the Black Keel.
4. Find the two secret decks, the Crow's Nest and Treasury, if you can. Their relics help with the final fight. Defeat Demos to claim the Soulblade.

Treasure chest contents vary with each voyage. Pick up silver plate, blades, supplies and relics along the way. Defeating crew grants experience; bosses grant more. On each new level, train one skill (up to level five):

- **Fencing (F):** +1 to hit and +1 melee damage.
- **Gunnery (P):** +2 blast damage and two grenades.
- **Toughness (T):** +1 armor class and recover up to 6 HP.

## If you fall

Press **R** to restore the current deck and your supplies to the moment you arrived. Previously visited decks retain changes during the same voyage.

## Put in to port

**Esc** saves your voyage in `GHOST.SAV`, in the current directory, and quits. Next time, press **C** on the title to carry on from the same step. There is one voyage to a directory. The save before the latest one is kept as `GHOST.BAK`, and **C** uses it if `GHOST.SAV` is missing or damaged. Both are deleted when you win. Leave the disk writable, with about 6 KB free: if the file cannot be written, the game says so, keeps your earlier save and lets you stay aboard.

## Switches

| Switch | |
|---|---|
| `GHOST /Q` | Start with the sound off. |
| `GHOST /S 42` | Sail voyage 42. The chart shows each voyage's number, so you can share a good one. |
| `GHOST /B` | Draw through the BIOS, for a display that is not quite compatible. |
| `GHOST /V` | On a CGA-compatible card that never snows, skip waiting for retrace. |

Good luck, sailor.

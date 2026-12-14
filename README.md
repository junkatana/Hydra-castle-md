# Hydra Castle Labyrinth — Mega Drive / Genesis

[Português](README.pt-BR.md)

Port of the metroidvania by E. Hashimoto (Buster, 2011), based on ptitSeb's C/SDL port (reference sources and game inputs in `original/`).
ROM: `hydra-castle.bin` (2944 KiB, with SRAM). To play: `./play.sh` with BlastEm installed.

## Free download

- [Download the complete ROM (.bin)](https://github.com/junkatana/Hydra-castle-md/raw/refs/heads/main/hydra-castle.bin)
- [Project page and screenshots](https://junkatana.github.io/projeto.html?id=hydra-castle)

No patch or original ROM is required. The supplied ROM is included as-is; see
[RELEASE_NOTES.md](RELEASE_NOTES.md) and `hydra-castle.sha256` for its identity.

## Support

The game is free. If you enjoy my work, you can [support me on Patreon](https://www.patreon.com/cw/JunkatanaGames).

## Controls
| Button | Action |
|---|---|
| B | sword (hold to charge, with the right item) |
| C | jump |
| A | secondary weapon |
| X, Y, Z or ↓ + A | switch secondary weapon |
| ↑ | open chest, enter door, save at the blue stone, climb ladder |
| Start | items (inside it, A opens the menu) |
| Mode | menu (continue, restart, options) |

Options: language (EN/JP) and autosave. The game saves itself in every room (RESUME option on the title screen);
dying or saving at the stone erases that autosave, as in the original.

## Building
`python3 build.py` (SGDK 2.11, marsdev GCC 13, Furnace, fluidsynth). `--art` and `--sound` rebuild the data.
`python3 build.py TEST_ROM` creates the test ROM; **run `build.py` with no arguments afterwards** to get the game ROM back.
Install Python dependencies with `python3 -m pip install -r requirements.txt`.
Paths can be configured through `SGDK` (default `/opt/sgdk`), `M68K_PREFIX` (compiler prefix),
and `FURNACE` (Furnace executable; otherwise resolved from PATH).
Tests require an external libretro core: set `MDCORE` to its full path. Emulator binaries are not included.
The original OGG reference recordings used by music-comparison tests are not included.

- `src/game/`: game logic (original C converted to C++ with the fixed point in `src/fix.h`; since edited by hand)
- `src/video.c` and `src/sound.c`: Mega Drive video and sound
- `art/music/*.dmf`: music, editable in DefleMask or Furnace. The game always uses these files; after editing,
  run `build.py --sound`. To redo one from the MIDI, delete the `.dmf`.
- `tools/test_*.py`: tests (they need the TEST_ROM build): `test_game.py` (saving, doors, chests, bosses, death, ending),
  `test_rooms.py`, `test_enemies.py`, `test_sound.py`, `test_monkey.py`. `MDCORE=blastem` uses the BlastEm core.

## Differences from the original
- 320x224 screen instead of 320x240: the camera moves up and down 16 lines with the hero.
- Colours reduced to the console's 4 palettes, without dithering.
- Hydra fight: logic runs at 60 steps per second, but the picture updates about 30 times. The heads flicker slightly because
  they exceed the console's sprites-per-line limit.
- Music: the 16 MIDI channels were reduced to 5 FM + 3 PSG + noise + sampled drums.

## License and credits
Game and SDL port: GPLv2 (the 3DS port is by an anonymous author; the SDL one is by ptitSeb). Music: Matajuurou.
The FM patches come from Wohlstand's XG bank (`tools/data/xg.wopn`), licensed under MIT.
The OPN2BankEditor application has a different license from the bank. FluidR3 GM drums are also MIT.
See [CREDITS.md](CREDITS.md) and `licenses/` for attribution and license notices.

## Robot that beats the game
- `tools/robot/`: `python3 model/build_model.py` compiles a copy of the logic for the PC; `python3 beat_game.py rom SEED [LOG FRAME]`
  plays on the ROM; `python3 record.py LOG.json OUTPUT.mp4 4200` replays a run from power-on and films it (logs in `work/robot`).
- The robot trains: when it dies, it goes back to an earlier point. The final log only has the run that worked.
- Recorded inputs are only valid for the exact ROM they were made on.

## Known bug (from the original)
- `src/game/enemies/seal.cpp`: the seal reads `s->x`/`s->y` after `enemyDestroy`; the item falls 12 px aside and 6 up. Not fixed.

## Repository contents

`src/`, `art/`, `tools/` and `original/` contain the code and assets needed for the port.
Videos, MP3/OGG recordings, development backups, build caches, save files, toolchains and emulator binaries
are excluded. The MIDI and DMF music sources and original WAV sound effects are build inputs and are included.
Do not run `tools/translate_source.py --force`: it overwrites manual changes to `src/game/`.

# Release notes

## English project layout — December 14, 2026

Updated the repository from the project's English file layout and documentation:

- `src/game/` replaces `src/jogo/`; `src/sound.c` replaces `src/som.c`.
- `art/sheets/` and `art/music/` replace `arte/folhas/` and `arte/musica/`.
- Development scripts and test entry points use English filenames.
- Launch with `play.sh`; conversion options are `--art` and `--sound`; test builds use `TEST_ROM`.
- English is the default README, with Portuguese available in `README.pt-BR.md`.
- Existing configurable tool paths and third-party license notices are retained.

### Supplied ROM

The existing project ROM was copied without rebuilding it:

- File: `hydra-castle.bin`
- Size: **3,014,656 bytes (2944 KiB)**
- SHA-256: `c90d6a0d15a85743f2c25ebd313f6f8a6267797bd352a71699b922cf3d514bc9`

This is the ROM already present in the updated project, not a new build made for this upload.
This update checks file selection, Python syntax, launch-script syntax and the supplied ROM's header/checksum.
No build command or game-asset generator was run for this update.
Videos, MP3/OGG recordings, backups, logs, caches and emulator binaries remain excluded.

## Initial publication — December 14, 2026

The previous ROM had SHA-256
`2c85efc6511ec43e12cb44a9102c04f5b639dcd115d7a3585fba608023b7cf84`.
For that initial publication, a clean build matched the then-current project ROM byte for byte.
A 470-frame Genesis Plus GX smoke test exercised the title, new game, movement, jump, attack and audio.
Those historical checks apply to that earlier ROM; no repeat build is claimed for the English-layout update.

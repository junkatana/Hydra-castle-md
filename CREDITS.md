# Credits and licenses

- **Hydra Castle Labyrinth**: E. Hashimoto (Buster), 2011.
- **Music**: Matajuurou.
- **3DS port**: anonymous author, as credited by the upstream project.
- **C/SDL port**: ptitSeb — https://github.com/ptitSeb/hydracastlelabyrinth.
  Reference commit: `e31648688434a789e3056e52cdf1b9a842eeed48`.
  GPLv2; license text in `LICENSE` and `original/LICENSE`.
- **Mega Drive port**: Junkatana. Adaptations in `src/` and converters in `tools/`.
- **SGDK**: Stéphane Dallongeville and contributors, MIT; notice in `licenses/SGDK.txt`.
- **XG FM instrument bank**: Vitaliy Novichkov (Wohlstand), MIT.
  File: `tools/data/xg.wopn`, SHA-256:
  `6f1f25a75140ae3732c31c708bf3d5d7bf65454fd9a00dee44bc99ad2e009d58`.
  Identical to the bank in `Wohlstand/libOPNMIDI` at commit
  `4df2394bacc00bbc6b86a251d7ea466c2b008b69`.
  Author's bank license notice:
  https://github.com/Wohlstand/libOPNMIDI/blob/4df2394bacc00bbc6b86a251d7ea466c2b008b69/fm_banks/readme.txt.
  Notices are preserved in `licenses/XG-bank.txt` and `licenses/MIT-XG.txt`.
- **FluidR3 GM drums**: Frank Wen and contributors, MIT; notice in `licenses/FluidR3.txt`.

The GPLv3 license of the OPN2BankEditor application is separate from the instrument bank's MIT license.
The bank and the supplied ROM's audio have not been modified for publication.
`original/src/xBRZ/` has its own license notices. This SDL scaling code is not compiled into the Mega Drive ROM.
Upstream OGG recordings and browser builds are omitted from this repository.

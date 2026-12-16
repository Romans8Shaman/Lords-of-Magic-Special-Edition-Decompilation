# Lords of Magic Special Edition Decompilation 1.01c

v1.01c is a small fix release on top of v1.01b. It is a rebuilt standalone exe that can run natively on Windows 11.

You need a legitimate copy of Lords of Magic Special Edition. This release is not the original game; it is a replacement exe to use with your own install.

## What this version fixes over 1.01b

- **Leftover sound debug log (`004fec80`).** Earlier builds wrote a file called `lomse_sa_audio.log` next to the exe, adding a line every time a sound played or a file was opened. The original game does not do this. The file could grow large and it caused extra disk work during play. The log is now switched off, so no file is written. Nothing else changed: the sound, music and file loading code is the same as in 1.01b.

All 1.01b fixes are still in: fortress gate sprite (`00411ba0`), low-memory warning text (`00505d80`), ambient sound arguments (`0047aa20`), debug grid colour (`00504ce0`), sound-buffer counter (`00478f60`), and lighting grid exact match (`00519b30`). See `RELEASE_NOTES_v1.01b.md` (in this folder) and `CHANGES.md` for details.

## Testing notes

The rebuilt object files for all 6,123 C functions were compared with the v1.01b build: only `004fec80` differs. The hookset is unchanged. The whole-image equivalence suite passes (OVERALL PASS). A function-level replay against the original game (`difftest`) of the five callers now matches the original for four of them (`004fe720`, `00478570`, `00478c00`, `004feb10`), which used to differ only because of the log writes. The other two (`004fec80`, `004783d0`) differ from the original by design (no-CD and Windows 11 sound handling, unchanged since 1.0).

## How to play

Download `Lords_of_Magic_SE_Decompile_v1.01c_Ready_to_Play.zip`, unzip it, and follow the instructions in `Ready to Play/HOW TO PLAY.txt`. Copy `lomse_sa.exe` and `lomse_sa.exe.manifest` into the English folder of your Lords of Magic Special Edition install, next to the original `lomse.exe`. Leave the original `lomse.exe` in place. Turn off XP compatibility mode on `lomse_sa.exe`, then double-click `lomse_sa.exe`.

SHA256 of Ready to Play/lomse_sa.exe:
ff76adbfabce95397078901eb23835d0d022ce9484500cb9bbec0f22c40aa51a

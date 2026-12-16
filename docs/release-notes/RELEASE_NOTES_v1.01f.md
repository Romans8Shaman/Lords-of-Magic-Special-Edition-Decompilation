# Lords of Magic Special Edition Decompilation 1.01f

v1.01f is a small bug-fix release on top of v1.01e. It adds one fix for a crash that was already in the original 1998 game. It is a rebuilt standalone exe that can run natively on Windows 11.

You need a legitimate copy of Lords of Magic Special Edition. This release is not the original game; it is a replacement exe to use with your own install.

## Which version to use

- **All Fixes (default, recommended).** v1.01e plus the new maximum-health crash fix, so it has the 7 rebuild fixes and 20 fixes for bugs that were already in the original 1998 game. This is the version on the `main` branch (tag `v1.01f`) and in `Ready to Play/All Fixes/`.
- **Rebuild-Fixes Only.** Unchanged from v1.01e. It has only the 7 rebuild fixes and behaves like the original 1998 game, including this crash. It is the tag `v1.01e-port-only` and is in `Ready to Play/Rebuild-Fixes Only/` on `main`. The Rebuild-Fixes Only download for v1.01f is `LordsOfMagicSE_v1.01f_RebuildFixesOnly.zip`; its content is the same as the v1.01e download `LordsOfMagicSE_v1.01e_RebuildFixesOnly.zip`, only the file name changed.

## What is new in v1.01f (All Fixes only)

- **Maximum health of 0 crashes the game (`00404ae0`, `004268b0`, `00521f30`, `004e80a0`).** Three Order artifacts, the Grail Shield, the Pure Sword and the Sword of Advent, each cut 10 points off the maximum health of an Order warrior who is not the item's own hero. The item scripts keep current health at 1 or more, but nothing stops maximum health from reaching 0. When maximum health is 0, the health-percentage code divides by zero and the game crashes. The percentage is worked out in five places: `00404ae0` (tactical combat, the "below 20%" test), `004268b0` (script check `needhealing?`), `00521f30` (two places; the health-percent stat) and `004e80a0` (script command `getaveunithealth`). In All Fixes, when the maximum health used as the divisor is 0, the percentage is taken as 0% (badly hurt) instead of dividing, so the game keeps running. When maximum health is not 0, the result is the same as before.

In the original game, putting on the Grail Shield lowered an Order warrior's maximum health from 36 to 26, and the Pure Sword lowered it from 26 to 16. By the game's data, a level-1 Yeoman Lord (20 maximum health) wearing the shield and one of the swords would land on exactly 0; this was worked out from the numbers, not played. With other starting values the maximum can go below 0 instead (for example a level-1 Paladin reaches -6). That does not crash, and it was not changed.

## Testing notes

- The All Fixes exe was rebuilt from this source and is byte-for-byte the same as the exe tested for this fix. All 6,123 C functions compile with 0 warnings and 0 errors, and the whole-image equivalence suite passes (OVERALL PASS). The hook list is unchanged (`hookset_r149.txt`).
- The crash was reproduced in the original game: the maximum health was lowered by the real artifacts, then set to exactly 0 with a test-only step, and the original exe stopped with a division-by-zero error. The fixed All Fixes exe did not crash and reported that the unit needs healing. At normal health both behave the same.
- The Rebuild-Fixes Only tag `v1.01e-port-only` still rebuilds byte-for-byte to its v1.01e exe.
- Not tested on real Windows 11 hardware or in a real multiplayer game.

## How to play

Download `LordsOfMagicSE_v1.01f_AllFixes.zip`, unzip it, and follow the instructions in `Ready to Play/HOW TO PLAY.txt`. Copy `lomse_sa.exe` and `lomse_sa.exe.manifest` into the English folder of your Lords of Magic Special Edition install, next to the original `lomse.exe`. Leave the original `lomse.exe` in place. Turn off XP compatibility mode on `lomse_sa.exe`, then double-click `lomse_sa.exe`.

SHA256 of All Fixes `lomse_sa.exe`:
80570bbad0050fa5a0839dbced89e9f65219eae6414154b76a113a1bd76088f2

SHA256 of Rebuild-Fixes Only `lomse_sa.exe` (unchanged from v1.01e):
73958d0fbb992036c80d7ab3761aa9548ffe9a5ae71341785e8e17da35f50761

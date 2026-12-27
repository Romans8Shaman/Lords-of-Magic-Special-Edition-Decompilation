# Lords of Magic Special Edition Decompilation 1.01h

v1.01h is a bug-fix release on top of v1.01g. It is a rebuilt standalone exe that can run natively on Windows 11.

You need a legitimate copy of Lords of Magic Special Edition. This release is not the original game; it is a replacement exe to use with your own install.

## Which version to use

- **All Fixes (default, recommended).** v1.01g All Fixes plus five fixes for bugs that are already in the original game. This is the version on the `main` branch and in `Ready to Play/All Fixes/`.
- **Rebuild-Fixes Only.** Unchanged from v1.01g. It is in `Ready to Play/Rebuild-Fixes Only/` on `main` and otherwise behaves like the original 1998 game.

## What is new in v1.01h

### Original-game bug fixes (All Fixes only)

- **Crash when checking a building or unit with an invalid owner (`00442880`, `004425b0`, `00445390`, `0043e820`, `00445830`, `0044ede0`).** A building or unit whose owner is outside 0..15 (neutral -1, or 16 and above) has no player record. The train and hire resource check `00442880` (`train_hire_multiple_getresourcesinfo`) still read the owner's resources through that empty pointer and crashed. The original game and both v1.01g builds crash this way. In All Fixes, `00442880` and the matching check `004425b0` now use an all-zero stand-in player record, so the owner counts as having no resources and the function returns its normal results. The afford checks `00445390`, `0043e820`, `00445830` and `0044ede0` now treat such an owner as unable to afford it.

- **Crash later in the setup of a quest whose map file is missing (`004a8300`, `004a8330`, `004f6030`, `004a5170`, `004a8b50`).** The Life Quest of Legends of Urak asks for the map file `map/life.lgd`, which is not included in the game. v1.01g stopped the first two division-by-zero crashes, but All Fixes then crashed on a read of the empty tile object list in `004a8300`, and after that was guarded, on a write through the empty object table in `004f6030`. In All Fixes, `004a8300` and `004a8330` now report that nothing is there when the tile object list is empty, and `004f6030` does not add the object when the object table is empty. Two more places that divide by the map width, `004a5170` and the direction helper `004a8b50`, now return 0 or "no direction" when the map width is 0 or less. The Life Quest still cannot start without its map file: the game shows "Failed to load map!" and stays open instead of crashing. Normal games with a loaded map are not affected.

- **Crash on the next end of turn after a damaged save fails to load (`004f5f40`, `004f7930`, `004f7770`, `004f7800`, `004f7850`, `004f7890`, `004f78e0`).** When a damaged save fails to load, for example one whose stored `LS_MULT` length runs past the real data, the game frees its object table but leaves the scan range of that table set. The next end of turn then scanned the table through the empty pointer and crashed (`004f7930`, then `004f7770`). The original game and both v1.01g builds crash this way. In All Fixes, `004f5f40` now marks the scan range as empty when it frees the table, and the six scan functions return without scanning when there is no table. The failed load still leaves the game empty, as before, but the game no longer crashes. Loading a normal save is unchanged.

- **Cone targeting when two objects share a tile (`0040a0e0`).** The direction helper returns 8 when two objects are on the same tile, and `0040a0e0` used that value as an index into an 8-slot array, so the original game read and wrote one slot past the end of the array. This is the same pattern that was fixed in the combat AI (`00402020`) in v1.01e. In All Fixes, `0040a0e0` now skips directions outside 0..7. In the stacked-unit test the chosen target was the same as before, so this is a safety fix for a write past the array.

- **A save made during a battle could not be loaded again (`00482af0`).** On turn 2 of the Order Quest of Legends of Urak, a Pellinor encounter starts a battle. Saving during that battle reported success, but the save could not be loaded again, even from a fresh start, in the original game and in v1.01g. During a battle the live map is the battle map, and the save writer stored that 48x48 battle map and the battle objects. In All Fixes, a save requested during a battle copies the strategic snapshot that the game itself saved just before the battle started (`savegame/lastsave.lom`, or `multisav/lastsave.lom` in multiplayer) to the requested file. Loading that save returns to the strategic map on turn 2, just before the battle; the battle itself is not resumed. Saving outside a battle is unchanged. The copy uses file functions the game already imports, so there are no new imports.

## Testing notes

Verification: both exes were rebuilt from source with the same compiler and hookset, and the whole-image equivalence suite passes (OVERALL PASS). The Rebuild-Fixes Only exe is byte-for-byte the v1.01g Rebuild-Fixes Only exe. In All Fixes v1.01h: the invalid-owner test (owners -1, 16 and 99) returned the normal "cannot afford" results and the afford, upgrade and enter-building steps completed without a crash; the Life Quest showed "Failed to load map!" and kept running until the time limit with no crash; the damaged save failed to load and the next end of turn completed without a crash, while a normal save (`n19`) still loaded and ended its turn normally; the stacked-unit cone target test finished with the same result as v1.01g and the original; the Order Quest battle save loaded again, both in the same session and from a fresh start, and returned to the strategic map on turn 2, and the saved file is byte-identical to `lastsave.lom`. Smoke tests of the Death Quest (turns 1-3, save and reload), a Life campaign (turns 1-9) and a battle with stacked units ran without crashes. Not tested on real Windows 11 or in live multiplayer.

## How to play

Follow the instructions in `Ready to Play/All Fixes/HOW TO PLAY.txt` or `Ready to Play/Rebuild-Fixes Only/HOW TO PLAY.txt`. Copy `lomse_sa.exe` and `lomse_sa.exe.manifest` into the English folder of your Lords of Magic Special Edition install, next to the original `lomse.exe`. Leave the original `lomse.exe` in place. Turn off XP compatibility mode on `lomse_sa.exe`, then double-click `lomse_sa.exe`.

SHA256 of All Fixes `lomse_sa.exe`:
fa21a5a6deb37eedf67a3a8d51fabdfffdb66f3f208d0902770f00ec3b9482a8

SHA256 of Rebuild-Fixes Only `lomse_sa.exe`:
67b797a54e39acea7f361552dffc367e72c2172493e6584ce834f84a11d6e362

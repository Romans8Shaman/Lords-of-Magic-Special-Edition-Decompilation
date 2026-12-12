# Lords of Magic Special Edition Decompilation 1.01d

v1.01d is a bug-fix release on top of v1.01c. It is a rebuilt standalone exe that can run natively on Windows 11.

You need a legitimate copy of Lords of Magic Special Edition. This release is not the original game; it is a replacement exe to use with your own install.

## Original-game bug fix

- **Search miss read an uninitialised value (`004e74d0`).** In the original game, this function searches a 32-slot table (from `param_2` up to slot 0x1f) for a used slot. When the search finds nothing, the original never sets its result variable and instead reads a stack slot that was never written (`[esp+0x10]`), then decides what to do based on that leftover value. Which branch ran depended on whatever happened to be on the stack. The result variable now starts at `-1`, so a miss always takes the clean "nothing found" (`found == -1`) path. When the search does find a slot, nothing changed.

Two other original-game bugs were already fixed in earlier builds and are still fixed: an uninitialised local variable in `004d2180`, and a divide-by-zero crash in `004a9220`.

## Rebuild bug fixes (7 fixes across 5 functions)

These are places where the rebuilt C did not behave exactly like the original game. They are now fixed to match the original.

- **`00421180` (2 fixes).**
  - Four unit float fields (`+0x59c` to `+0x5a8`) were converted from their raw integer bit patterns instead of being read as floats. With normal numbers this gave wrong results: for example `10.0 + 1.0` clamped to 0-100 gave `100.0` instead of `11.0`, and `10.0 + 0.0` gave about 1.09 billion. They are now read as floats.
  - The distance square root now uses the original's 32-bit float rounding. Before, the rebuilt result could be off by 1 for some inputs.
- **`0044b210` and `0044acd0` (multiplayer).** The DirectPlay `Send`, `EnumPlayers`, `GetPlayerData` and `SetPlayerData` calls passed one extra stack argument. This left 4 extra bytes on the stack on each call, which can corrupt the stack or crash network games. The extra argument is removed.
- **`0041ae90` (2 spots) and `00519b30` (1 spot).** Float comparisons now take the same branch as the original MSVC code when a value is `NaN` (an invalid float). Normal numbers were not affected.

## Testing notes

- All 6,123 C functions compile with 0 warnings and 0 errors. The whole-image equivalence suite passes (OVERALL PASS). The hook list is unchanged (`hookset_r149.txt`, 6,777 entries).
- Function-level replay against the original game (`difftest`): each fixed rebuild function passed 1,000 side-by-side trials with 0 mismatches, plus thousands of targeted edge-case checks (5,832 clamp tests and 20,000 distance tests for `00421180`; over 6,300 NaN edge cases for `0041ae90` and `00519b30`). `0044b210` passed 617 full comparisons, and `0044acd0` now returns cleanly where it used to crash on the first trial.
- `004e74d0`: with every table slot valid (hit path), the fixed function matches the original on every trial. With every searched slot empty (miss path), the original took the miss path on all 48 trials; once its stale stack slot is set to `-1` (the clean miss), the fixed function matches it on every trial.
- Run under Wine on a copy of the game folder, the v1.01d exe started, played the intro and kept running. These builds were not tested on real Windows 11 hardware or in a real multiplayer game.

## How to play

Download `Lords_of_Magic_SE_Decompile_v1.01d_Ready_to_Play.zip`, unzip it, and follow the instructions in `Ready to Play/HOW TO PLAY.txt`. Copy `lomse_sa.exe` and `lomse_sa.exe.manifest` into the English folder of your Lords of Magic Special Edition install, next to the original `lomse.exe`. Leave the original `lomse.exe` in place. Turn off XP compatibility mode on `lomse_sa.exe`, then double-click `lomse_sa.exe`.

SHA256 of Ready to Play/lomse_sa.exe:
7efbfd84dcf20d8d855ed021b5acb07eba253f712efad102ae86af75c1029a59

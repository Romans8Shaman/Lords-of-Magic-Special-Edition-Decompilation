# CHANGES

Lords of Magic Special Edition 3.01 (`lomse.exe`, md5 `92a0d830e54a9d2934bb3e9b71dcad80`) rebuilt from source.

## v1.01i — 31 December 2026 (All Fixes: 8 original-game bug fixes from static analysis)

All eight fixes (across 18 functions) are for bugs already present in the original 1998 game and are applied to **All Fixes** only. **Rebuild-Fixes Only** is unchanged from v1.01g / v1.01h.

1. **`004a5400` (map-save helper called by `op_savemap` `004dfbe0`):** Check `fopen` (`00539610`) for `NULL` and return `0` instead of crashing on `fwrite`/`fclose(NULL)`.
2. **`004f73e0`, `004f6e70`, `004f7120` (save-game and map sprite loaders):** Check `fread` return values and reject negative counts, unrecognized sprite types (where `005047d0` is a no-op stub), and allocation failures instead of dereferencing a `NULL` or stale pointer; clear the loading flag on error.
3. **`004a52e0` (map tile loader):** Validate `fread` return values, map dimensions (`1..4096`), tile record size (`1..8`), and final-chunk bounds to prevent heap buffer overflows on damaged maps or saves.
4. **`004fbc50` (strategic-map army movement path preview):** Initialize `local_c = 0` and guard the end-marker write with `iVar1 >= 0` so an empty movement path cannot write 88 bytes (`-0x58`) before the marker buffer.
5. **`004a3360` (diagonal step generator):** Change `else if (iVar2 < iVar7)` to `else` so exact 45-degree diagonals (`|dx| == |dy|`) initialize `local_20` and `local_1c` cleanly instead of reading uninitialized stack values.
6. **`00431310` (diplomatic trade / treaty execution):** Guard `NULL` player pointers for invalid owners (`< 0` or `> 15`) and guard `NULL` lookups from `00482ac0` for traded cities (`case 8`), buildings (`case 9`), and special sites (`case 11`).
7. **`004a9470` (tactical-map terrain copy):** When an out-of-range terrain index leaves `puVar6` `NULL` after the no-op stub `005047d0`, zero-fill the destination tile record instead of dereferencing `NULL`.
8. **`00416a90`, `00481f80`, `004bb5a0`, `0044ffd0`, `0044ee90`, `00451d30`, `004225a0`, `004b6fc0`, `004b6be0` (remaining unchecked player-record `NULL` dereferences):** Guard all nine remaining sites where an owner outside `0..15` sets the player pointer to `NULL` before reading or writing player fields.

**EXE SHA-256:**
- All Fixes: `14490ae4c0b05937ce2bad6a10baec490fc11cfb3b0078ea325ad26326c24042`
- Rebuild-Fixes Only: `67b797a54e39acea7f361552dffc367e72c2172493e6584ce834f84a11d6e362` (unchanged from v1.01g / v1.01h)

---

## v1.01h — Five Original-Game Bug Fixes (All Fixes)

Same compiler and hookset as v1.01g (llvm-mingw 20261104, `hookset_r149.txt`,
6,777 entries). No new PE imports. The sidecar `lomse_sa.exe.manifest` is unchanged.

- **All Fixes (default, `Ready to Play/All Fixes/`):** `lomse_sa.exe` SHA256
  `fa21a5a6deb37eedf67a3a8d51fabdfffdb66f3f208d0902770f00ec3b9482a8`.
  v1.01g All Fixes plus 5 original-game bug fixes.
- **Rebuild-Fixes Only (`Ready to Play/Rebuild-Fixes Only/`):**
  `lomse_sa.exe` SHA256 `67b797a54e39acea7f361552dffc367e72c2172493e6584ce834f84a11d6e362`.
  Unchanged from v1.01g; otherwise behaves like the original game.

### Original-game bug fixes (All Fixes only)

- **Crash when checking a building or unit with an invalid owner (`00442880`, `004425b0`, `00445390`, `0043e820`, `00445830`, `0044ede0`).** A building or unit whose owner is outside 0..15 (neutral -1, or 16 and above) has no player record. The train and hire resource check `00442880` (`train_hire_multiple_getresourcesinfo`) still read the owner's resources through that empty pointer and crashed. The original game and both v1.01g builds crash this way. In All Fixes, `00442880` and the matching check `004425b0` now use an all-zero stand-in player record, so the owner counts as having no resources and the function returns its normal results. The afford checks `00445390`, `0043e820`, `00445830` and `0044ede0` now treat such an owner as unable to afford it.

- **Crash later in the setup of a quest whose map file is missing (`004a8300`, `004a8330`, `004f6030`, `004a5170`, `004a8b50`).** The Life Quest of Legends of Urak asks for the map file `map/life.lgd`, which is not included in the game. v1.01g stopped the first two division-by-zero crashes, but All Fixes then crashed on a read of the empty tile object list in `004a8300`, and after that was guarded, on a write through the empty object table in `004f6030`. In All Fixes, `004a8300` and `004a8330` now report that nothing is there when the tile object list is empty, and `004f6030` does not add the object when the object table is empty. Two more places that divide by the map width, `004a5170` and the direction helper `004a8b50`, now return 0 or "no direction" when the map width is 0 or less. The Life Quest still cannot start without its map file: the game shows "Failed to load map!" and stays open instead of crashing. Normal games with a loaded map are not affected.

- **Crash on the next end of turn after a damaged save fails to load (`004f5f40`, `004f7930`, `004f7770`, `004f7800`, `004f7850`, `004f7890`, `004f78e0`).** When a damaged save fails to load, for example one whose stored `LS_MULT` length runs past the real data, the game frees its object table but leaves the scan range of that table set. The next end of turn then scanned the table through the empty pointer and crashed (`004f7930`, then `004f7770`). The original game and both v1.01g builds crash this way. In All Fixes, `004f5f40` now marks the scan range as empty when it frees the table, and the six scan functions return without scanning when there is no table. The failed load still leaves the game empty, as before, but the game no longer crashes. Loading a normal save is unchanged.

- **Cone targeting when two objects share a tile (`0040a0e0`).** The direction helper returns 8 when two objects are on the same tile, and `0040a0e0` used that value as an index into an 8-slot array, so the original game read and wrote one slot past the end of the array. This is the same pattern that was fixed in the combat AI (`00402020`) in v1.01e. In All Fixes, `0040a0e0` now skips directions outside 0..7. In the stacked-unit test the chosen target was the same as before, so this is a safety fix for a write past the array.

- **A save made during a battle could not be loaded again (`00482af0`).** On turn 2 of the Order Quest of Legends of Urak, a Pellinor encounter starts a battle. Saving during that battle reported success, but the save could not be loaded again, even from a fresh start, in the original game and in v1.01g. During a battle the live map is the battle map, and the save writer stored that 48x48 battle map and the battle objects. In All Fixes, a save requested during a battle copies the strategic snapshot that the game itself saved just before the battle started (`savegame/lastsave.lom`, or `multisav/lastsave.lom` in multiplayer) to the requested file. Loading that save returns to the strategic map on turn 2, just before the battle; the battle itself is not resumed. Saving outside a battle is unchanged. The copy uses file functions the game already imports, so there are no new imports.

Verification: both exes were rebuilt from source with the same compiler and hookset, and the whole-image equivalence suite passes (OVERALL PASS). The Rebuild-Fixes Only exe is byte-for-byte the v1.01g Rebuild-Fixes Only exe. In All Fixes v1.01h: the invalid-owner test (owners -1, 16 and 99) returned the normal "cannot afford" results and the afford, upgrade and enter-building steps completed without a crash; the Life Quest showed "Failed to load map!" and kept running until the time limit with no crash; the damaged save failed to load and the next end of turn completed without a crash, while a normal save (`n19`) still loaded and ended its turn normally; the stacked-unit cone target test finished with the same result as v1.01g and the original; the Order Quest battle save loaded again, both in the same session and from a fresh start, and returned to the strategic map on turn 2, and the saved file is byte-identical to `lastsave.lom`. Smoke tests of the Death Quest (turns 1-3, save and reload), a Life campaign (turns 1-9) and a battle with stacked units ran without crashes. Not tested on real Windows 11 or in live multiplayer.

## v1.01g — Resource Addition Rebuild Fix and Missing Scenario Map Guards

Same compiler and hookset as v1.01f (llvm-mingw 20261104, `hookset_r149.txt`,
6,777 entries). No new PE imports. The sidecar `lomse_sa.exe.manifest` is unchanged.

- **All Fixes (default, `Ready to Play/All Fixes/`):** `lomse_sa.exe` SHA256
  `3a05319e76c0f709d2a6fd9780b64b221514d93e365decacd787657fb832e44b`.
  v1.01f All Fixes plus 1 rebuild accuracy fix and guards in 2 functions for an original-game crash.
- **Rebuild-Fixes Only (`Ready to Play/Rebuild-Fixes Only/`):**
  `lomse_sa.exe` SHA256 `67b797a54e39acea7f361552dffc367e72c2172493e6584ce834f84a11d6e362`.
  v1.01e Rebuild-Fixes Only plus the 1 rebuild accuracy fix; otherwise behaves like the original game.

### Rebuild accuracy fix (both versions)

- **Resource addition read the wrong values (`0050f290`).** This script-engine function adds a list of five resource amounts. In the original game the call just before the addition loop removes its own 4-byte argument from the stack, so the loop reads the five amounts from the right place. The decompiler missed that stack cleanup and wrote the loop shifted by 4 bytes: it added a leftover stack value and the first four amounts, and never added the fifth. Because of this, computer players could end a turn with slightly different resources, fame and army results than in the original game. The loop now adds the same five amounts as the original. This is a rebuild accuracy fix, so it is in both All Fixes and Rebuild-Fixes Only.

### Original-game crash guards (All Fixes only)

- **Crash after a scenario map fails to load (`004a51c0`, `004e4900`).** The Life Quest of Legends of Urak asks for the map file `map/life.lgd`. That file is not included in the game's `map` folder (the Earth, Fire, Death, Order and Hidden scenario maps are there). The game script shows "Failed to load map!" but then keeps setting up the world on an empty map whose width and height are 0. Two places then divide by the map width, which is a division by zero, and the game crashes. The original game and Rebuild-Fixes Only still crash this way. In All Fixes, `004a51c0` returns 0 when the map width or height is 0, and `004e4900` uses 0 instead of dividing when the map width is 0 or less. This removes those two division-by-zero crashes, but it does not make the Life Quest playable: the setup continues with missing data and the game still stops later with a memory error. Normal games with a loaded map are not affected.

Verification: both exes were rebuilt from source with the same compiler and hookset, and the whole-image equivalence suite passes (OVERALL PASS). With the same saved game (`n19`) and the same random seed, the resources, food, crystals and fame of all eight players after the computer players' turn now match the original game in both rebuilt versions (checked three times each). Army positions and army counts vary a little from run to run in the original game itself, so they are not a reliable comparison. Tactical combat (test 1a) still gives the same unit-by-unit results as the original. The naval and building test (5b) now gives the same player resources as the original. Save and reload still match exactly. Not tested on real Windows 11 or in live multiplayer.

## v1.01f — Maximum Health Crash Fix (All Fixes)

Same compiler and hookset as v1.01e (llvm-mingw 20261104, `hookset_r149.txt`,
6,777 entries). No new PE imports. The sidecar `lomse_sa.exe.manifest` is unchanged.

- **All Fixes (default, tag `v1.01f`, `Ready to Play/All Fixes/`):** `lomse_sa.exe` SHA256
  `80570bbad0050fa5a0839dbced89e9f65219eae6414154b76a113a1bd76088f2`.
  v1.01e All Fixes plus 1 original-game fix.
- **Rebuild-Fixes Only (tag `v1.01e-port-only`, `Ready to Play/Rebuild-Fixes Only/`):**
  unchanged from v1.01e; `lomse_sa.exe` SHA256 `73958d0fbb992036c80d7ab3761aa9548ffe9a5ae71341785e8e17da35f50761`.
  7 rebuild fixes only; behaves like the original game.

### Original-game fix (All Fixes only)

- **Maximum health of 0 (`00404ae0`, `004268b0`, `00521f30` x2, `004e80a0`).** Three Order artifacts, the Grail Shield, the Pure Sword and the Sword of Advent, each cut 10 points off the maximum health of an Order warrior who is not the item's own hero. The item scripts keep current health at 1 or more, but nothing stops maximum health from reaching 0. When maximum health is 0, the health-percentage code divides by zero and the game crashes. The percentage is worked out in five places: `00404ae0` (tactical combat, the "below 20%" test), `004268b0` (script check `needhealing?`), `00521f30` (two places; the health-percent stat) and `004e80a0` (script command `getaveunithealth`). In All Fixes, when the maximum health used as the divisor is 0, the percentage is taken as 0% (badly hurt) instead of dividing, so the game keeps running. When maximum health is not 0, the result is the same as before.

In the original game, putting on the Grail Shield lowered an Order warrior's maximum health from 36 to 26, and the Pure Sword lowered it from 26 to 16. By the game's data, a level-1 Yeoman Lord (20 maximum health) wearing the shield and one of the swords would land on exactly 0; this was worked out from the numbers, not played. With other starting values the maximum can go below 0 instead (for example a level-1 Paladin reaches -6). That does not crash, and it was not changed.

Verification: the rebuilt exe is byte-for-byte the tested fix exe; all C objects compile
with 0 warnings and 0 errors; equivalence suite OVERALL PASS. The `v1.01e-port-only` tag
still rebuilds byte-for-byte to its v1.01e exe. Not tested on real Windows 11 or in live multiplayer.

## v1.01e — Rebuild and Original-Game Bug Fixes (two versions)

Two images, same compiler and hookset as v1.01d (llvm-mingw 20261104, `hookset_r149.txt`,
6,777 entries). No new PE imports. The sidecar `lomse_sa.exe.manifest` is unchanged.

- **All Fixes (default, tag `v1.01e`, `Ready to Play/All Fixes/`):** `lomse_sa.exe` SHA256
  `596c7c594f86c376f6823c0598e10bf26255bdbbbd3a019e12439f52a211cd02`.
  7 rebuild fixes plus 19 original-game fixes.
- **Rebuild-Fixes Only (tag `v1.01e-port-only`, `Ready to Play/Rebuild-Fixes Only/`):**
  `lomse_sa.exe` SHA256 `73958d0fbb992036c80d7ab3761aa9548ffe9a5ae71341785e8e17da35f50761`.
  7 rebuild fixes only; behaves like the original game.

### Rebuild fixes versus v1.01d (both versions, 7 fixes across 6 functions)

- **`00517e10` (map scrolling).** After the map scrolls, the second black fill used the wrong rectangle and a stale settings block, because the rebuilt code had its stack offsets shifted. The fill could fail or clear the wrong area. It now uses the same rectangle and settings as the original.
- **`004f3130` (2 fixes, sprite surfaces).** The transparent colour key was leftover stack data instead of the real palette colour, and the surface width was cleared right after it was set, so DirectDraw got a width of 0. Both now match the original.
- **`004d1a80` and `004d1e10` (script text).** The "name (id=N)" text the script engine builds for object references printed a garbage id number. It now prints the real id.
- **`00539af0` (exception handling helper).** The exception translator callback received the wrong first argument. It now gets the exception code, as in the original.
- **`0049ca00` (video-memory counter).** The counter added the wrong field when a sprite surface was created, so it drifted and could go negative. It now adds pitch times height, as the original does.

### Original-game fixes (All Fixes only, 19 fixes across 18 functions)

- **`004c8670` (who owns a site).** The second step of the owner pick could never choose anyone, so it always fell through to the third step. An unowned site with one clear leader now goes to that player. This is a real gameplay change.
- **`004f6830` (animation tick).** The function always reported "frame changed" (`| 2` where `& 2` was meant), so the draw list was re-sorted every tick. It now reports the real frame-changed bit. This is the most debatable fix; it has no crash risk.
- **`004dde50` (script command `getxywhdata`).** A script call with a bad id read through a null pointer and crashed. It now returns the "no data" results instead.
- **`0043d0a0`, `004516a0`, `00483a10` (loading saves).** The loader used a length stored in the file to read into a fixed-size buffer, so a damaged or foreign save could overflow it (for `00483a10`, a bad file in the save folder could overflow the save list). Reads are now capped at the buffer size. Normal saves load exactly as before.
- **`0043f6d0` (script command `enterbuilding`).** When there was no army, the original logged "no army" and then used a null pointer. It now stops after the log.
- **`00445390` (script command `canaffordbuilding`).** A failed building or army lookup used a null or wrong pointer. It now takes the normal "cannot afford" exit.
- **`00507b60`.** A lookup result was checked for null in one place and then used unchecked. Both uses are now checked.
- **`0044b210`, `0046f7c0`, `00471070` (multiplayer sends).** With no session or an empty player slot, the player pointer was null. These now take the normal "send failed" exit.
- **`00402020` (combat AI).** When two objects were on the same tile, the original wrote past the end of a small local array. The write is now kept inside the array.
- **`00487580` (loading `lom.cfg`).** A damaged `lom.cfg` with a large record count could overflow the record array. The count is now capped.
- **`00447b00` (unit title text).** A long title plus name (over 30 characters) overflowed a 30-byte text buffer. The shown text was already cut to 30 characters and still is; the overflow is gone.
- **`004b23e0`, `004b2d60` (2 fixes, multiplayer chat).** Long chat lines are now copied with size limits into the network message and into the "<name> text" line, and the echoed chat line is capped at 99 characters so it can no longer overwrite the chat length counter stored right after it.
- **`0052be20` (unit-type count).** A loop could write past its 1,000-entry local array if the game data defined more than 1,000 unit types. It is now capped at 1,000. The stock game data has far fewer.

Verification: all C objects compile with 0 warnings and 0 errors in both versions;
equivalence suite OVERALL PASS; whole-tree `difftest` against the original found no
remaining rebuild mismatch; each original-game fix changes only its bad-input path.
Both exes reach the main menu under Wine. Not tested on real Windows 11 or in live multiplayer.

## v1.01d — Original-Game Search Bug and Rebuild Accuracy Fixes

Official image: standalone `lomse_sa.exe` 1.01d, md5 `0df16402ae55cf1fbffc563aa23772f4`,
SHA256 `7efbfd84dcf20d8d855ed021b5acb07eba253f712efad102ae86af75c1029a59`
(3255808 bytes). Hookset `hookset_r149.txt` (unchanged, 6,777 entries). Official
compiler: llvm-mingw 20261104 (msvcrt, clang 23.1.5). No new PE imports.
The sidecar `lomse_sa.exe.manifest` is unchanged.

### Original-game bug fix

**Search miss read an uninitialised stack slot (`004e74d0`).** The search over
`DAT_00584610` from `param_2` to slot 0x1f stores its result only on a hit
(4e76ed). On a miss the original loads the never-written slot `[esp+0x10]`
(4e7523, 4e755d) and branches on it (`cmp edi,-1`). `found` now starts at `-1`,
so a miss always takes the `found == -1` path. The hit path is unchanged.
The original-game fixes in `004d2180` (uninitialised local) and `004a9220`
(divide by zero) from earlier builds are still in.

### Rebuild fixes versus v1.01c (7 fixes across 5 functions)

- **`00421180`:** the unit float fields `+0x59c..+0x5a8` were converted from
  their raw integer bit patterns instead of being read as floats (for example
  `10.0 + 1.0` clamped to 0..100 gave `100.0`, not `11.0`); and the distance
  square root now rounds to 32-bit float as the original does.
- **`0044b210`, `0044acd0`:** removed an extra stack argument on the DirectPlay
  `Send`, `EnumPlayers`, `GetPlayerData` and `SetPlayerData` calls (4 bytes left
  on the stack per call).
- **`0041ae90` (2 sites), `00519b30` (1 site):** x87 compares now take the same
  branch as the original MSVC code when an operand is NaN.

Verification: all C objects compile with 0 warnings and 0 errors; equivalence
suite OVERALL PASS; `difftest` 1,000 trials with 0 mismatches per fixed rebuild
function plus targeted edge cases; `004e74d0` matches the original on the hit
path and on the miss path once the original's stale slot is set to `-1`.

## v1.01c — Sound Debug Log Fix

Official image: standalone `lomse_sa.exe` 1.01c, md5 `fb00fde2447e41e5a4311a16dd3fb8b3`,
SHA256 `ff76adbfabce95397078901eb23835d0d022ce9484500cb9bbec0f22c40aa51a`
(3255296 bytes). Hookset `hookset_r149.txt` (unchanged, 6,777 entries). Official
compiler: llvm-mingw 20261104 (msvcrt, clang 23.1.5). No new PE imports.
The sidecar `lomse_sa.exe.manifest` is unchanged.

### Fix versus v1.01b

**Leftover sound debug log (`004fec80`).** Versions 1.6 and 1.7 of the
rebuild added a diagnostic log, `lomse_sa_audio.log`, written next to the exe.
It was called from five sound and file-open functions (`004783d0`, `00478570`,
`00478c00`, `004fe720`, `004feb10`). Each call opened the file, appended a line
and closed it again, on every sound play and every file open. The original
game writes no such file, so this was extra disk work, plus a log file that
grows without limit. The three logger functions in `src/fn/004fec80.c`
(`v16_audio_log`, `v16_audio_log_hr`, `v16_audio_log_i`) are now empty unless
the source is built with `-DLOM_AUDIO_LOG`. The five callers are unchanged.
Only `004fec80.o` differs from v1.01b (all 6,123 other C objects compare
identical). Gameplay, sound and file-lookup behaviour are unchanged; the only
difference is that no log file is written.

## v1.01b — Fortress Gate and Sound Fixes

Official image: standalone `lomse_sa.exe` 1.01b, md5 `8ecab7e3ab6888202cd28287ff5a513a`,
SHA256 `8d4d0071d524c2328b2a9515e22be5f58866f8e3bb28df7dadafdc3725411404`
(3256320 bytes). Hookset `hookset_r149.txt` (unchanged from 1.01). Official
compiler: llvm-mingw 20261104 (msvcrt, clang 23.1.5). No new PE imports.
The sidecar `lomse_sa.exe.manifest` is unchanged from 1.0.

### Bug fixes versus v1.01a

This 1.01b image includes six decompiled-C fixes versus the v1.01a
`lomse_sa.exe` (SHA256
`e1ce821d19a72e5da6eda5145cb25807e4b41ad360d028ac0694d3fb2355c95e`).
Each was confirmed against the vanilla 3.01 `lomse.exe` (md5
`92a0d830e54a9d2934bb3e9b71dcad80`).

**Missing fortress gate sprite (`00411ba0`).** During a live siege, the
fortress gate unit was present (it had hit points and a map position)
but was not drawn, so the gate appeared to be missing. The rebuilt
function stored a converted integer where the original game stores the
raw floating-point bits used as coordinates. Those six stores now keep
the original bit pattern, and the gate sprite draws as it does in the
original game.

**Low-memory warning text (`00505d80`).** The low-memory warning dialog
printed "(null)" in place of the expected wording, for example
"WARNING! Your system has only 86 (null)". A placeholder 0 was passed
instead of the string id. The dialog now shows the original wording,
including "megabytes of available space."

**Ambient sound arguments (`0047aa20`).** The rebuilt ambient-sound
script command dropped the first argument and converted a raw integer
as if it were a float. Both arguments are now popped and converted the
way the original game does, then passed in the original order.

**Debug grid colour (`00504ce0`).** The debug grid was drawn with a
placeholder colour of 0. The original values are restored: 100 for the
centre cell and 0xff otherwise. This only affects debug drawing.

**Sound-buffer size counter (`00478f60`).** A sound-memory counter
subtracted the DirectSound caps `dwSize` field instead of
`dwBufferBytes`. The counter is not used for gameplay, so this had no
visible effect, but the subtraction now matches the original game.

**Lighting grid exact match (`00519b30`).** The lighting/shade grid
function summed its dot product in the order z+y+x where the original
game sums x+y+z, and it did not clear four unused stack dwords that the
original clears. Neither change affected gameplay (at most the last bit
of an extended-precision sum), but the function now adds in the original
order and clears the same four dwords, so it matches the original game
exactly.

### Testing notes

All 102 functions captured in a live soak were replayed against the
original game (52 matched in full, 50 stopped early without a mismatch).
Those 50 were then checked by hand against the original disassembly: 48
were identical (including `00519b30`, which was brought into exact
agreement), and 1 was a harmless difference (the optional RGB565 display
mode in `004750b0`). Gate and wall damage during a siege was not exercised
in testing; the gate stayed at full hit points in both the rebuild and
the original game in those runs.

## v1.01a — Number Formatting Bug Fix

Official image: standalone `lomse_sa.exe` 1.01a, md5 `16fb2cfc97c740ff8c2779ceece9dfd2`,
SHA256 `e1ce821d19a72e5da6eda5145cb25807e4b41ad360d028ac0694d3fb2355c95e`
(3256832 bytes). Hookset `hookset_r149.txt` (unchanged from 1.01). Official
compiler: llvm-mingw 20261104 (msvcrt, clang 23.1.5). No new PE imports.
The sidecar `lomse_sa.exe.manifest` is unchanged from 1.0.

### Bug fixes versus v1.01

This 1.01a image includes one decompiled-C bug fix versus the v1.01
`lomse_sa.exe` (SHA256
`8d8b8cb2980be2085767b31334462ca3cf228661b5fc10a2de37055da64f9ceb`).
It was confirmed against the vanilla 3.01 `lomse.exe` (md5
`92a0d830e54a9d2934bb3e9b71dcad80`).

**Number formatting (`0053ca20`).** Numbers printed with the `%g` format
had their decimal point shifted one place to the left. For example, a
gold value of 56 showed as "5.6", 56.5 showed as "5.65", and an
experience value of 4675 showed as "467.5". The underlying values were
correct; only the on-screen text was wrong. This affected any game text
built with `%g` from fixed-point or floating-point values.

The rebuilt function wrote `decpt-1` back into the STRFLT record before
the follow-on formatter used it. In the original game, that `decpt-1`
value stays in a register and is not written back. The source now keeps
the original register behavior, so printed numbers match the original
game.

This bug was found and verified during full automated testing of all 192
spells and unit abilities against the original game. After the fix,
those tests, plus follow-up checks of stances in live battles, spells at
higher caster levels, previously stalled spells, and adventure-map
effects, matched the original game. No other rebuild bugs were found in
that sweep.

## v1.01 — Script Engine and Multiplayer Fixes

Official image: standalone `lomse_sa.exe` 1.01, md5 `4a65e1b2d31caacf8cf14ab1682a19af`,
SHA256 `8d8b8cb2980be2085767b31334462ca3cf228661b5fc10a2de37055da64f9ceb`
(3256832 bytes). Hookset `hookset_r149.txt` (unchanged from 1.0). Official
compiler: llvm-mingw 20261104 (msvcrt, clang 23.1.5). No new PE imports.
The sidecar `lomse_sa.exe.manifest` is unchanged from 1.0.

### Bug fixes versus v1.0

This 1.01 image includes 23 decompiled-C bug fixes versus the v1.0
`lomse_sa.exe` (SHA256
`73d0e0ad50dc3a55e6558c57a8a128713db0fbb2c906909a872d065360edf893`).
Each was confirmed against the vanilla 3.01 `lomse.exe` (md5
`92a0d830e54a9d2934bb3e9b71dcad80`).

**Script-engine uninitialized stack (22 functions).** When a script tried
to read a value from an empty operand stack, the rebuilt code used leftover
garbage, or a previous function's return value, instead of a defined
result. That leftover could feed a bad type or value into a script, or
drop a later use of the value. The rebuilt functions now treat an empty
stack as zero, which is a stable, defined value.

The five the compiler flagged as sometimes-uninitialized:

- `004bf800` — an empty VM pop left `local_4` undefined; the compiled
  code could store a callee's return into an out-parameter.
- `004bf9b0` — an empty VM pop left `uStack_4` undefined; the compiled
  code could write a leftover register into a global.
- `004d3e20` — an empty VM pop left `local_4` undefined; the compiled
  code could store a callee's return into a VM slot.
- `0050d2a0` — an empty VM pop left `local_40` undefined; the compiled
  code could copy that garbage into `local_24`.
- `0051d200` — same class as `004bf800`: an empty VM pop left `local_4`
  undefined, so a callee's return could be stored into an out-parameter.

The seventeen of the same class, each zero-initialized on the empty-stack
path so later uses are defined:

- `00410760`
- `004895d0`
- `004ab290`
- `004b0ff0`
- `004cc430`
- `004cc2a0`
- `004cc140`
- `004cd700`
- `004cd7f0`
- `004d1720`
- `004d7140`
- `004da690`
- `004da840`
- `004e54f0`
- `004eeea0`
- `004f01b0`
- `00505d80`

**Multiplayer provider setup (`0044abc0`).** `SelectProvider` called
`DirectSoundCreate` (the sound system, `DSOUND.DLL` ordinal 1 at
`00533858`) instead of `DirectPlayCreate` (the networking system,
`DPLAYX.DLL` ordinal 1 at `00533852`). The decompiler mixed up two
Windows imports that were both labeled `Ordinal_1`. Multiplayer provider
setup would fail or hit the sound API. The thunk now points at
`DirectPlayCreate`.

`python3 tools/equiv_suite.py` and a 33-function regression smoke test
both PASS on this 1.01 image.

## v1.0 — First Public Release

Official images: standalone `lomse_sa.exe` 1.0, md5 `317aee03b0dcce517dfde70ffa773b1c`,
SHA256 `73d0e0ad50dc3a55e6558c57a8a128713db0fbb2c906909a872d065360edf893`
(3256832 bytes). Hookset `hookset_r149.txt` (6777 entries: 6123 fn + 3 asmfn +
651 asm; same membership as earlier hooksets in this tree). Official compiler:
llvm-mingw 20261104 (msvcrt, clang 23.1.5). No new PE imports. A sidecar
`lomse_sa.exe.manifest` (dpiAware / per-monitor v2, supportedOS through
Windows 10/11) is shipped next to the exe, not embedded, so vanilla `.rsrc`
stays byte-identical.

### Bug fixes versus the previously published 1.0

The previously published 1.0 `lomse_sa.exe` was SHA256
`827320ca6d91616d7a1bbc4cf9f2d6128f7e9170cdefdebd9ff331977304409b`,
md5 `73ce4d82d85460d153117871c9a3835b`. This 1.0 image includes five
decompiled-C bug fixes versus that build. Each was confirmed against the
vanilla 3.01 `lomse.exe` (md5 `92a0d830e54a9d2934bb3e9b71dcad80`).

1. `004638d0` — An uninitialized C register let clang `-O2` delete the
   function tail, so the rebuilt code skipped work the vanilla function
   always finished. The source now keeps that tail so the compiled path
   matches vanilla.

2. `00539bc0` — Inline assembly shifted ESP, so later stack accesses used
   the wrong slots. The assembly now keeps ESP stable and the stack layout
   matches vanilla.

3. `0046a150` — The x87 / rounding sequence did not match vanilla. It is
   now a naked stream with an indirect `__ftol` call, so the compiled
   rounding path matches vanilla.

4. `004cc5c0` — An `else` path left a register uninitialized, so compiled
   control flow diverged from vanilla. The source now initializes that path
   so the compiled function matches vanilla.

5. `004cfed0` — The same class of uninitialized-`else` bug as `004cc5c0`.
   The source now initializes that path so the compiled function matches
   vanilla.

`python3 tools/equiv_suite.py` and a 10-function regression smoke test both
PASS on this 1.0 image.

This is the first public release of the complete decompilation. You need a
legitimate copy of Lords of Magic Special Edition to play; this package is
the rebuilt standalone exe and its sidecar manifest, not the original game
data. It includes fixes from internal development builds. The list below is
what this release actually does.

### Complete decompile and relink

Every function of Lords of Magic SE 3.01 is present as C or sourced assembly
and can be relinked into a standalone `lomse_sa.exe`. See "What is in this
tree" below.

### Direct exe launch (no DPStub handoff)

Vanilla WinMain (`src/fn/004ff8b0.c`) treats a command line that does not
start with `/*` by probing the DirectPlay lobby and, if that returns 0,
`ShellExecute`s `DPStub.exe` and exits so DPStub can re-launch the game. A
double-click of `lomse_sa.exe` took that path. Against the rebuilt exe,
DPStub page-faults; if `DPStub.exe` is missing, Windows shows that it cannot
find it.

This build takes the vanilla `/*` path unconditionally: it only sets
`DAT_005d1e88 = 1` and does not call `00477dd0` or `00477c70`. A no-args
double-click of `lomse_sa.exe` starts the game directly. DirectPlay lobby
startup via DPStub is intentionally not used for the standalone.

### No CD and no Sierra registry keys

`src/fn/004fec80.c` still reads `HKLM\SOFTWARE\Sierra OnLine\Setup\LOMSE`
value `CDPath` into the game object at offset `0x110`. If that key is
missing or the query fails, it falls back to the directory of
`lomse_sa.exe` (`GetModuleFileNameA`, keep the trailing slash). Steam and
GOG English folders already contain the MPQs and other game data.

Steam's `installscript.vdf` can also write `CDPath=c:\` (the drive root,
which has no MPQs). If a registry CDPath is present but does not contain
`special.mpq` or `sndfx.mpq`, it is ignored and the exe folder is used, or
`exe\English\` if the exe sits at the game root. The process then
`SetCurrentDirectory`s to that data folder (safe: it has the MPQs, so it
will not prompt for a CD).

`src/fn/004feb10.c`: if opening an MPQ from cwd and from CDPath both fail,
retry the exe folder and `exe\English\`.

Vanilla `src/fn/004fed50.c` chdirs to CDPath, looks for the CD token
`lomse.dat` (not present in the Steam English folder), and calls
`GetDriveType`. `SetCurrentDirectory` on an empty optical drive raises
Windows' "Please insert a disk / CD-ROM" dialog. This build makes that
function always return 1 and does not touch any drive.

### Native Windows 11 display (no XP compatibility mode)

Exclusive DirectDraw `DDSCL_EXCLUSIVE|DDSCL_FULLSCREEN` plus
`SetDisplayMode(640, 480, 16)` often fails on Windows 11 without the XP
compat shim; vanilla then destroys the window and exits (~2 seconds, no
window, exit code 0).

`src/fn/004751e0.c` still tries exclusive 640x480x16 first. If that fails,
it tries exclusive 640x480x32 (what current Windows usually still allows,
and a fullscreen primary so selection tooltips are not subject to a 16-bit
windowed GetDC/DWM path). If exclusive modes fail, it sets offset `0x6ac`
to 0 and retries the already-existing windowed `DDSCL_NORMAL` path. No
ddraw wrapper (dgVoodoo / cnc-ddraw) is shipped.

On real Windows 11, exclusive 16-bit often fails, so the 32-bit exclusive
retry succeeds. The primary then becomes 32-bpp, but the game still assumes
16-bit surfaces: `00474f30` (555/565 detection) mis-reads 888 masks as a
16-bit layout, software blitters and Smacker (`005319b0`) write `ushort`
pixels at a 640-pixel pitch, and `004e4460` fills `width*height*2` bytes.
That produces noisy magenta/purple and lime-green speckles, with the
picture occupying only the left part of the frame.

After the primary is created, if `GetSurfaceDesc` reports a bit count other
than 16, the real primary is stashed at object+`0x900` (a field vanilla
only zeroed and never read) and slot 0 is replaced with a 16-bit RGB565
offscreen "fake primary". `src/fn/004750b0.c`: when +`0x900` is set, 16-bit
`CreateSurface` requests explicit RGB565 so offscreens stay 16-bit on a
32-bpp display. When the real primary is already 16-bit, the vanilla
inherit-format path is used (so 555 vs 565 still comes from the display).
`00474f30` then runs on the 16-bit fake primary and records the correct
masks. Present sites (`004753d0`, `00504c30`, `00504ce0`, `00530f00`,
`00531030`, `0043b280`, `00476980`, `004e4460`) `Blt` the 16-bit fake
primary onto the real 32-bpp primary with dest rect `{0,0,640,480}`
(`DDBLT_WAIT`), which is DirectDraw's own 16→32 conversion. `00475360`
Restores the stashed primary; `00475370` Releases it. A `LOM_FORCE32`
compile switch exists only to verify this path in Wine; it is not set in
the shipped image.

Class and faith hover labels are script tooltip strings from `gs.mpq`,
drawn with bitmap fonts also stored in the MPQs. They appear on hover (the
same as vanilla). Copy both the exe and the sidecar manifest, and turn XP
compatibility off, so the native path is the one that runs.

### Selection voice and Special-mpq without a Sierra Special key

Class names (Warrior / Mage / Thief) and faith names (Order, Chaos, Life, …)
are also spoken. The announcer is script-driven, not CD-audio; the clips
live inside both `special.mpq` and `sndfx.mpq`.

The retail MPQ set (the one that opens `special.mpq`) is chosen by
`004fec10`, which reads `HKLM\SOFTWARE\Sierra OnLine\Setup\LOM` value
`Special` (note LOM, not LOMSE). Steam's `installscript.vdf` writes only
`LOMSE\cdpath=c:\` and never writes `Special`. Without `Special`, vanilla
did not open `special.mpq`.

`src/fn/004fec10.c`: initialize the registry result to 0; treat a missing
or odd-sized `Special` query as 0; if `Special` is non-zero, keep it;
otherwise, if `special.mpq` can be opened in the current directory or in
the exe folder, return 1 so the retail MPQ set including `special.mpq` is
opened.

`src/fn/004d6ef0.c`: `op_fileexists` also tries `004fe670` (the existing
CDPath / exe-folder prefix open) after the raw cwd open fails, so
`"special.mpq"fileexists` works when cwd is not the English folder.

`src/fn/004783d0.c`: if `SetCooperativeLevel(DSSCL_NORMAL)` fails, retry
`DSSCL_PRIORITY` on the same hwnd. If the stored hwnd is NULL or both coop
levels fail, retry `DSSCL_NORMAL` / `DSSCL_PRIORITY` with
`GetForegroundWindow`, so DirectSound / speech can still initialize on a
modern DWM window.

`src/fn/00478570.c`: if `CreateSoundBuffer` fails, retry with
`LOCSOFTWARE|GLOBALFOCUS`, then drop `CTRLFREQUENCY`/`CTRLPAN`; if the WAV
is 8-bit and still fails, upsample to 16-bit signed PCM and create that
buffer. This release always upsamples 8-bit PCM to signed 16-bit *before*
CreateSoundBuffer (do not wait for a CSB failure), because Windows 11 can
return DS_OK for an 8-bit `DSBCAPS_STATIC` buffer that then mixes silence.
Prefer music-like flags `0xE0|LOCSOFTWARE|GLOBALFOCUS`, then `0xE0`, then
the STATIC retries.

### Menu clicks and announcer (sample Play flags)

The music path (`004b36d0` / `004b3320`) creates a streaming secondary
buffer with flags `0xE0` (CTRLFREQUENCY|CTRLPAN|CTRLVOLUME, no STATIC) and
calls `IDirectSoundBuffer::Play(reserved=0, priority=0, flags=1)` with all
three arguments.

The sample path goes through `00478c00`. Vanilla at `00478e2e` calls Play
with three arguments, including `dwFlags` (`uStack_14` = 1 for LOOPING, 0
for once). The Ghidra/gen rebuild of `00478c00` called `Play(buf, 0, 0)` —
only two arguments — and then *returned* `uStack_14` as the function
result. That left `dwFlags` as leftover stack. Wine's DirectSound often
treats that leftover as 0 (play once), so earlier internal builds still
spoke in Wine. Windows 11 DirectSound rejects a garbage flag
(`DSERR_INVALIDPARAM`) or otherwise fails to start the buffer, so every
static sample was silent while music (correct 3-arg Play) kept working.
The "upsample only if CreateSoundBuffer fails" path never ran in that
situation, because CSB itself was succeeding.

`src/fn/00478c00.c`: call `Play(buf, 0, 0, uStack_14)` matching vanilla.
Log every play request (name, id, IDirectSound pointer, table count,
volume at `0x13a0` and `0x136c`, the `0x13ac` loop gate), the Play
HRESULT, and dwFlags / SetVolume.

`src/fn/004fe720.c`: log each sample/file open (name, `DAT_00584c14`
use-MPQ flag, pointer, status, size). This also logs GS/LBM loads, so the
log can be a few hundred KB after a menu visit.

`src/fn/004fec80.c`: add `v16_audio_log_i` for signed decimal volumes.

A `lomse_sa_audio.log` is written next to the exe. It uses only
already-imported APIs (`CreateFileA` / `WriteFile`).

### 0053cff0 (`_output`) cdecl fix

`src/fn/0053cff0.c` (printf-family `_output`) had called `PTR_FUN_00574968`
(`_cfltcvt`) as `__stdcall`, but vanilla at `0x0053d4cd` is `call dword ptr
[0x574968]` followed by `add esp, 0x14` (cdecl, five arguments, including
the format character). Leftover stack made the post-call `strlen` of the
converted buffer dereference `ecx=0x67` (`'g'`). The game's only float
formats in the image are `"%g"` at `0x0055e360` and `"%f%n"` at
`0x0055e71c`. A first-run install (vanilla-default `lom.cfg` `6cb919a4`,
help flags on) raises the PARTY MOVEMENT scroll; Escape on that path
exercised `%g` and page-faulted. Vanilla does not fault. The call is now
`__cdecl`. `tools/test_0053cff0.py` compares original `0053cff0` to the
rebuilt function on those formats plus help-scroll `%s` / `%d` variants:
PASS 375 cases; a stdcall mutant is killed with the same `00000067` page
fault. After this fix, the first-run Escape path is CLEAN on vanilla,
harness, and standalone.

### Proof

- `python3 tools/equiv_suite.py` on the official 1.0 / `hookset_r149.txt`
  image: OVERALL PASS (9.1, 9.4, 9.5). Intended differences live only in
  `.rbtext`.
- Wine, 32-bit prefix, only `HKLM\Software\Sierra OnLine\Setup\LOMSE`
  `CDPath=c:\` (no LOM\Special, no Path), process cwd `D:\English`, 1.0
  installed in LoM_rb: dummy CDPath was ignored, all MPQs opened from cwd,
  DS init 0/0. The log shows `wav/welcome.wav` upsampled 8-to-16 (22050 Hz,
  16-bit, stereo, 500196 bytes), CreateSoundBuffer `E0|SW|GF` 0, Lock 0,
  Play 0, dwFlags 0, SetVolume 0; then `wav/button.wav`, `wav/warrior.wav`,
  `wav/mage.wav`, `wav/thief.wav` (and faith clips) with the same Play 0.
  Pulse capture matched `welcome.wav` (peak_corr 0.744 at 4.63s on a 0–15s
  window, same 0.72+ threshold used in earlier internal tests). Registry
  keys were restored after the test.
- The Play-arity bug cannot be fully reproduced as silence in Wine
  (leftover dwFlags is often 0 there), which is why earlier internal
  builds still spoke in Wine and not on a Windows 11 test machine.
- Color path: Wine exclusive (16-bit granted) main-menu crop was
  pixel-identical to the prior no-CD menu reference (corr 1.000); intro
  Smacker and class / faith screens had correct colors. A Wine forced
  32-bpp path (unshipped `LOM_FORCE32` build) also matched (menu corr
  1.000; faith panel 0.999).
- Earlier internal development tests also confirmed no-registry voice
  (Pulse capture matched welcome / warrior / mage / thief / button clips
  extracted from `special.mpq`), class and faith hover labels, and a
  no-args start with Sierra keys removed and no CD probe.

To test on Windows 11, turn off XP compatibility on `lomse_sa.exe` and
copy both `lomse_sa.exe` and `lomse_sa.exe.manifest` into the English
folder. After you run it, `lomse_sa_audio.log` appears next to the exe;
if Welcome, menu clicks, or the announcer are still silent, please send
that log. It also helps to say whether the original `lomse.exe` (vanilla,
via Steam) speaks the class and faith names on the same PC.

### What to install

Copy `Ready to Play/All Fixes/lomse_sa.exe` and `Ready to Play/All Fixes/lomse_sa.exe.manifest`
into the `English` folder of an installed Lords of Magic Special Edition
(leave the original `lomse.exe` untouched; replace any older
`lomse_sa.exe`). Turn off XP compatibility mode on `lomse_sa.exe` before
testing. No Sierra registry keys and no CD are required. Follow
`Ready to Play/All Fixes/HOW TO PLAY.txt`.

## What is in this tree

- 6123 functions as C (`src/fn`), 651 EH funclets as generated naked C (`src/asm`),
  and 3 stay-asmfn helpers as assembly (`src/asmfn`: `004d5735`, `005399b0`, `00539630`).
- Mid-entry bodyrefs are implemented: 19 mid-entry `jmp` stubs at original VAs so
  vanilla-identical `.rdata` scope tables still land (`raw_bodyref` 0). `00544d57`
  is a mid-byte false start, not a hook.
- Sourced `.rsrc` (`tools/gen_rsrc.py`), `.rdata` / initialized `.data` / BSS
  (`tools/gen_data.py`), and a generated PE header + import directory / IAT at
  `0x0054d000` (`tools/gen_pe.py`, `src/pe/lomse.ld`) — compared to vanilla.
  The official standalone has expected structural diffs vs vanilla: 9 sections
  vs 4, larger SizeOfImage. 33 `.text` jmp*IAT thunks match vanilla.
- Remaining `.text` gaps (padding, jump tables, mid-entry tails) as assemblable
  `src/rawtext` (`tools/gen_rawtext.py`; about 57589 gap bytes).
- A standalone exe (`tools/build_standalone.py`, `SA_STRICT=0`, `SA_PE=1`,
  `SA_RAWSRC`, `SA_RDATA` / `SA_DATA` / `SA_RSRC`) and a hook harness DLL
  (`tools/build_harness.py`). Links use `-Wl,--no-insert-timestamp` and
  `-Wl,--build-id=none`.
- Whole-game equivalence tools under `tools/equiv_*.py` (section identity,
  three-way screenshot compare, hook-hit / thunk / EH tests, no-original-`.text` gate).

## What is not claimed

- The official standalone is not a byte-identical copy of vanilla `lomse.exe`
  (extra `.rbtext` / `.rbrdata` / `.rbbuild` / `.rbdata` / `.rbpad` sections).
  Behavioural equivalence is the target.
- Remaining `src/rawtext` bytes are padding, tables, and tails — they are
  expected to stay as sourced bytes.
- Three-way vanilla / harness / standalone screenshot identity can (and in an
  earlier help-off Fire Mage run did) diverge from turn 2 because world-gen and
  unit placement are unseeded. That is a WARN, not automatically a FAIL, when
  every lane has unique turns and no crash. A crash on only some lanes is a FAIL.
- Vanilla `game/LoM` and `Lords_of_Magic_Special_Edition` are never edited.

## How to build

Official compiler: llvm-mingw 20261104 (`/opt/llvm-mingw`). From this directory:

    ./build.sh

or `./build.sh research/hookset_r149.txt build/release`. `research/hookset_r149.txt` is the
default if you just run `./build.sh`. Install the resulting `lomse_sa.exe` /
`smackw32.dll` only into `game/LoM_rb` and `game/LoM_rb2`. For the harness,
also copy vanilla `smackw32.dll` to `smackw32_orig.dll` in that English
directory.

## Play-suite results (2026-11-19)

These results were collected during internal development of the `_output`
fix and earlier standalone / harness images (sa83 / r141 and the sa82 /
r140 images they replaced). They still stand as evidence for that fix.

- Official Fire Mage pair on sa83 / r141: CLEAN (sa83M1a cap 80, unique 80/80, still in play; r141M2a real GAME OVER at iteration 57, unique 56/56, 6777 hooks, 3290 unique hits, only benign 40010006).
- First-run three-way with vanilla-default `lom.cfg` `6cb919a4` (test copies only): CLEAN on all three lanes — no `0053cff0` page fault after Escape on the PARTY MOVEMENT scroll. fr2Van (vanilla) cap 15; fr2DLL (r141 harness) cap 15, including a second Escape; fr3SA (sa83 standalone) cap 15, three Escape/Resume cycles. (Escape opens Options; turnsL Resumes and may return to the still-visible scroll. That is a turnsL/UI limitation, not a product crash.)
- Earlier sa82 / r140 evidence still stands as history: official Fire Mage pair CLEAN (GAME OVER 44 / 42); help-off three-way tw2SA / tw2DLL CLEAN at cap 25 with a WARN for unseeded turn-2 screenshot divergence; corpus Chaos/Earth standalone cap 30 and Water harness real GAME OVER 28, all CLEAN. Those images were replaced by sa83 / r141 after the `0053cff0` fix.
- A clean checkout of the sa83 / r141 tree, built with `./build.sh hookset_r141.txt build/release` and official llvm-mingw 20261104, reproduced md5s `15ef228b0071cee22b8c74fb2a8a4bac` / `94e629176adb02e108c00a7dd7801b65` and `equiv_suite` OVERALL PASS.

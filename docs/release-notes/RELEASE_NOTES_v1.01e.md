# Lords of Magic Special Edition Decompilation 1.01e

v1.01e is a bug-fix release on top of v1.01d. It is a rebuilt standalone exe that can run natively on Windows 11. It comes in two versions.

You need a legitimate copy of Lords of Magic Special Edition. This release is not the original game; it is a replacement exe to use with your own install.

## Which version to use

- **All Fixes (default, recommended).** The 7 rebuild fixes plus 19 fixes for bugs that were already in the original 1998 game. This is the version on the `main` branch (tag `v1.01e`) and in `Ready to Play/All Fixes/`.
- **Rebuild-Fixes Only.** Only the 7 rebuild fixes, so it behaves like the original 1998 game. It is the tag `v1.01e-port-only` and is also in `Ready to Play/Rebuild-Fixes Only/` on `main`.

## Rebuild bug fixes (both versions, 7 fixes across 6 functions)

These are places where the rebuilt C did not behave exactly like the original game. They are now fixed to match the original.

- **`00517e10` (map scrolling).** After the map scrolls, the second black fill used the wrong rectangle and a stale settings block, because the rebuilt code had its stack offsets shifted. The fill could fail or clear the wrong area. It now uses the same rectangle and settings as the original.
- **`004f3130` (2 fixes, sprite surfaces).** The transparent colour key was leftover stack data instead of the real palette colour, and the surface width was cleared right after it was set, so DirectDraw got a width of 0. Both now match the original.
- **`004d1a80` and `004d1e10` (script text).** The "name (id=N)" text the script engine builds for object references printed a garbage id number. It now prints the real id.
- **`00539af0` (exception handling helper).** The exception translator callback received the wrong first argument. It now gets the exception code, as in the original.
- **`0049ca00` (video-memory counter).** The counter added the wrong field when a sprite surface was created, so it drifted and could go negative. It now adds pitch times height, as the original does.

## Original-game bug fixes (All Fixes only, 19 fixes across 18 functions)

These are bugs in the original 1998 game. Most are crashes or memory overwrites that only happen with bad input, such as a damaged save file, a bad script id, or a very long chat line. Normal play is not affected except where noted.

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

The three original-game fixes from earlier releases (`004e74d0`, `004d2180`, `004a9220`) are still in both versions.

## Testing notes

- Both versions: all 6,123 C functions compile with 0 warnings and 0 errors, and the whole-image equivalence suite passes (OVERALL PASS). The hook list is unchanged (`hookset_r149.txt`).
- A function-level replay against the original game (`difftest`) over the whole tree found no remaining rebuild mismatch. Each fixed function was also checked against the original machine code.
- Each original-game fix was checked to change only the bad-input path; on normal input it matches the original.
- Run under Wine on a copy of the game folder, both exes reached the main menu and kept running after clicks. These builds were not tested on real Windows 11 hardware or in a real multiplayer game.

## How to play

Download `LordsOfMagicSE_v1.01e_AllFixes.zip` (or `LordsOfMagicSE_v1.01e_RebuildFixesOnly.zip`), unzip it, and follow the instructions in `Ready to Play/HOW TO PLAY.txt`. Copy `lomse_sa.exe` and `lomse_sa.exe.manifest` into the English folder of your Lords of Magic Special Edition install, next to the original `lomse.exe`. Leave the original `lomse.exe` in place. Turn off XP compatibility mode on `lomse_sa.exe`, then double-click `lomse_sa.exe`.

The separate `lomse_sa_port_only.exe` download is the Rebuild-Fixes Only exe. Rename it to `lomse_sa.exe` before use so the manifest applies.

SHA256 of All Fixes `lomse_sa.exe`:
596c7c594f86c376f6823c0598e10bf26255bdbbbd3a019e12439f52a211cd02

SHA256 of Rebuild-Fixes Only `lomse_sa.exe`:
73958d0fbb992036c80d7ab3761aa9548ffe9a5ae71341785e8e17da35f50761

# Lords of Magic Special Edition Decompilation 1.01i

v1.01i is a bug-fix release on top of v1.01h. It is a rebuilt standalone exe that can run natively on Windows 11.

You need a legitimate copy of Lords of Magic Special Edition. This release is not the original game; it is a replacement exe to use with your own install.

## Which version to use

- **All Fixes (default, recommended).** v1.01h All Fixes plus eight fixes (across 18 functions) for bugs that are already in the original game, found by a fresh static analysis pass. This is the version on the `main` branch and in `Ready to Play/All Fixes/`.
- **Rebuild-Fixes Only.** Unchanged from v1.01g and v1.01h (zero rebuild-only bugs were found). It is in `Ready to Play/Rebuild-Fixes Only/` on `main` and otherwise behaves like the original 1998 game.

## What is new in v1.01i

### Original-game bug fixes (All Fixes only)

1. **Crash saving a map to an invalid or unwritable path (`004a5400`).** The map-saving helper opened the output file with `fopen` (`00539610`) and passed the result straight to `004a5440` and `fclose` without checking for `NULL`, even though its caller `op_savemap` (`004dfbe0`) checks for a `0` return. Live testing on v1.01h crashed with an unhandled page fault reading `0x0000000C`; v1.01i now returns `0` cleanly.

2. **Crash loading damaged save-game or map sprite lists (`004f73e0`, `004f6e70`, `004f7120`).** In `004f73e0`, an unrecognized sprite type called the release no-op stub `005047d0` and fell through to dereference a `NULL` or stale object pointer. All three sibling loaders now verify `fread` return values, reject negative sprite counts, return `0` on unrecognized types or allocation failures, and clear the loading flag cleanly.

3. **Heap buffer overflow loading a damaged map tile block (`004a52e0`).** The map tile loader read a 4-byte record size from the file and copied `chunk_size << 6` bytes per 64-tile chunk into an 8-byte-per-tile heap array without bounds checking. Live testing on v1.01h with a corrupt record size crashed with a `0x41414141` heap-overflow page fault; v1.01i validates dimensions (`1..4096`), record size (`1..8`), `fread` results, and final-chunk bounds, rejecting damaged files cleanly (`0`).

4. **Heap underflow and uninitialized flag in strategic-map movement path preview (`004fbc50`).** If a movement path ended immediately (first step sentinel `8`) or the marker count was negative, the loop exited with index `-1` and an uninitialized flag, writing 88 bytes (`-0x58`) before the marker buffer. `local_c` is now initialized and the end-marker write is guarded by `iVar1 >= 0`.

5. **Uninitialized step values on exact 45-degree diagonals (`004a3360`).** When `|dx| == |dy|`, neither strict inequality branch ran, leaving `local_20` and `local_1c` as uninitialized stack values. The second branch now handles equality (`else`), initializing both step values consistently.

6. **Crashes during diplomatic trade execution (`00431310`).** Trading skipped `NULL` checks on both player pointers (when an owner is outside `0..15`) and on city (`case 8`), building (`case 9`), and special-site (`case 11`) lookups (`00482ac0`). Invalid players are now skipped and missing objects are guarded before dereferencing.

7. **Crash copying tactical-map terrain tiles on a bad terrain index (`004a9470`).** An out-of-range terrain index set `puVar6` to `NULL`, called the no-op stub `005047d0`, and then dereferenced `*puVar6`. Out-of-range entries now zero-fill the destination tile record instead of crashing.

8. **Remaining nine unchecked NULL player-record dereferences (`00416a90`, `00481f80`, `004bb5a0`, `0044ffd0`, `0044ee90`, `00451d30`, `004225a0`, `004b6fc0`, `004b6be0`).** All nine functions explicitly set their player pointer to `NULL` for owners outside `0..15` and then read or wrote through it (including two sites each in `00416a90` and `0044ffd0`, and a direct read of `NULL + 0x15dc` in `004b6fc0`). All nine now guard for `NULL`.

## Verification

- Built with official `llvm-mingw 20261104` via `./build.sh`; `equiv_suite.py` passed (`9.1` section byte-identity, `9.4` import thunk encodings, `9.5` no-original-`.text` gate: `OVERALL PASS`).
- Live before/after tests under Wine confirmed v1.01h crashes and v1.01i returns `0` cleanly on both `savemap` with an unwritable path (`004a5400`) and `loadmap` with a corrupt tile record size (`004a52e0`).
- Live regression sweep on v1.01i passed with zero crashes: valid `savemap`/`loadmap` round-trip on a 128x128 campaign map (`n19`), `savegame`/`loadgame` round-trip (46 armies, 47 buildings, 8 cities), 3 campaign turns, stacked-unit battle arena fight, strategic diagonal movement, valid save load, and truncated save load.

## Checksums (SHA-256)

- `Ready to Play/All Fixes/lomse_sa.exe`: `14490ae4c0b05937ce2bad6a10baec490fc11cfb3b0078ea325ad26326c24042`
- `Ready to Play/Rebuild-Fixes Only/lomse_sa.exe`: `67b797a54e39acea7f361552dffc367e72c2172493e6584ce834f84a11d6e362` (unchanged from v1.01g / v1.01h)

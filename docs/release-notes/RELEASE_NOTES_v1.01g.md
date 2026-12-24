# Lords of Magic Special Edition Decompilation 1.01g

v1.01g is a small bug-fix release on top of v1.01f. It is a rebuilt standalone exe that can run natively on Windows 11.

You need a legitimate copy of Lords of Magic Special Edition. This release is not the original game; it is a replacement exe to use with your own install.

## Which version to use

- **All Fixes (default, recommended).** v1.01f All Fixes plus the resource addition rebuild fix and the missing-map crash guards. This is the version on the `main` branch and in `Ready to Play/All Fixes/`.
- **Rebuild-Fixes Only.** v1.01e Rebuild-Fixes Only plus the resource addition rebuild fix. It is in `Ready to Play/Rebuild-Fixes Only/` on `main` and otherwise behaves like the original 1998 game.

## What is new in v1.01g

### Rebuild accuracy fix (both versions)

- **Resource addition read the wrong values (`0050f290`).** This script-engine function adds a list of five resource amounts. In the original game the call just before the addition loop removes its own 4-byte argument from the stack, so the loop reads the five amounts from the right place. The decompiler missed that stack cleanup and wrote the loop shifted by 4 bytes: it added a leftover stack value and the first four amounts, and never added the fifth. Because of this, computer players could end a turn with slightly different resources, fame and army results than in the original game. The loop now adds the same five amounts as the original. This is a rebuild accuracy fix, so it is in both All Fixes and Rebuild-Fixes Only.

### Original-game crash guards (All Fixes only)

- **Crash after a scenario map fails to load (`004a51c0`, `004e4900`).** The Life Quest of Legends of Urak asks for the map file `map/life.lgd`. That file is not included in the game's `map` folder (the Earth, Fire, Death, Order and Hidden scenario maps are there). The game script shows "Failed to load map!" but then keeps setting up the world on an empty map whose width and height are 0. Two places then divide by the map width, which is a division by zero, and the game crashes. The original game and Rebuild-Fixes Only still crash this way. In All Fixes, `004a51c0` returns 0 when the map width or height is 0, and `004e4900` uses 0 instead of dividing when the map width is 0 or less. This removes those two division-by-zero crashes, but it does not make the Life Quest playable: the setup continues with missing data and the game still stops later with a memory error. Normal games with a loaded map are not affected.

## Testing notes

Verification: both exes were rebuilt from source with the same compiler and hookset, and the whole-image equivalence suite passes (OVERALL PASS). With the same saved game (`n19`) and the same random seed, the resources, food, crystals and fame of all eight players after the computer players' turn now match the original game in both rebuilt versions (checked three times each). Army positions and army counts vary a little from run to run in the original game itself, so they are not a reliable comparison. Tactical combat (test 1a) still gives the same unit-by-unit results as the original. The naval and building test (5b) now gives the same player resources as the original. Save and reload still match exactly. Not tested on real Windows 11 or in live multiplayer.

## How to play

Follow the instructions in `Ready to Play/All Fixes/HOW TO PLAY.txt` or `Ready to Play/Rebuild-Fixes Only/HOW TO PLAY.txt`. Copy `lomse_sa.exe` and `lomse_sa.exe.manifest` into the English folder of your Lords of Magic Special Edition install, next to the original `lomse.exe`. Leave the original `lomse.exe` in place. Turn off XP compatibility mode on `lomse_sa.exe`, then double-click `lomse_sa.exe`.

SHA256 of All Fixes `lomse_sa.exe`:
3a05319e76c0f709d2a6fd9780b64b221514d93e365decacd787657fb832e44b

SHA256 of Rebuild-Fixes Only `lomse_sa.exe`:
67b797a54e39acea7f361552dffc367e72c2172493e6584ce834f84a11d6e362

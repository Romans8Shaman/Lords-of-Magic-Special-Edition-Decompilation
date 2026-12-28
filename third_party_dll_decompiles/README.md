# Third-party DLL decompilations (smackw32.dll and storm.dll)

Lords of Magic Special Edition (`lomse.exe`, including the v1.01h builds) loads two third-party DLLs: `smackw32.dll` (RAD Game Tools Smacker video playback) and `storm.dll` (Blizzard Storm 1.06, used for the game's MPQ archives and memory). This folder holds clean C reimplementations of both, the build scripts, and the rebuilt DLLs that were tested.

## In plain English

- Both DLLs the game actually uses have been rewritten as readable C source and rebuilt.
- The rebuilt `smackw32.dll` plays every movie in the game exactly like the original: all 23 `.smk` movies, 8,481 frames, with 0 mismatched frames or palettes.
- The rebuilt `storm.dll` reads the game's archives exactly like the original: 4,602 of 4,602 tested files came out byte-identical.
- With both rebuilt DLLs in place, v1.01h started normally under Wine: the intro movies, the main menu, new-game setup, and the Fire campaign map on turn 1 all displayed correctly, and the game stayed running.
- Limits: the rebuilt `storm.dll` does not implement multiplayer. The 16 network (SNet) functions the game imports only give "no network" answers, and the other 205 exported ordinals are stubs that return 0. Multiplayer and the DirectPlay providers (`Standard.snp`, `Battle.snp`) were not tested and are not supported by this rebuild.
- The other three DLLs shipped with the game (`goggame.dll`, `GameuxInstallHelper.dll`, and `Launcher_dbghelp.dll`) are GOG, installer, and launcher files. `lomse.exe` does not use them, so they were not decompiled. See `INVENTORY.md`.

## Contents

| Path | What it is |
|---|---|
| `INVENTORY.md` | Inventory of all five bundled DLLs: sizes, hashes, exports, and which ones `lomse.exe` uses |
| `STATIC_ANALYSIS_REPORT.md` | Static analysis of both decompilations: suspected issues, which were real, the fixes, and re-verification results |
| `smackw32/src/` | C source for `smackw32.dll` (`smackw32.c`, `smk_decode.c`, `smk_audio.c`, headers) and the export file `smackw32.def` |
| `smackw32/build.sh` | Build script for `smackw32.dll` |
| `smackw32/build/smackw32.dll` | The verified rebuilt DLL |
| `storm/src/` | C source for `storm.dll` (`storm.c`), export file `storm.def`, stub assembly `stubs.s`, ordinal table `export_purge.tsv`, and the bundled `zlib/` (inflate, zlib 1.3.1) and `blast/` (PKWARE implode decoder) sources |
| `storm/build.sh` | Build script for `storm.dll` |
| `storm/build/storm.dll` | The verified rebuilt DLL |

The original proprietary DLLs, decompiler output, and test dumps are not included.

## Building

Both scripts use the llvm-mingw 32-bit compiler `i686-w64-mingw32-clang`. If it is not on `PATH`, set `LLVM_MINGW_BIN` to the folder that contains it.

```sh
cd smackw32
./build.sh
# same as:
# i686-w64-mingw32-clang -O2 -g -shared -o build/smackw32.dll \
#     src/smackw32.c src/smk_decode.c src/smk_audio.c src/smackw32.def -lwinmm

cd ../storm
./build.sh
# same as:
# i686-w64-mingw32-clang -O2 -g -shared -DZ_SOLO -o build/storm.dll \
#     src/storm.c src/stubs.s src/blast/blast.c \
#     src/zlib/adler32.c src/zlib/crc32.c src/zlib/inffast.c \
#     src/zlib/inflate.c src/zlib/inftrees.c src/zlib/zutil.c \
#     src/storm.def
```

`Z_SOLO` stops the bundled zlib from including its gzip file helpers, which are not part of this folder.

Note: `build.sh` writes to `build/` and replaces the DLL stored there. Copy the checked-in DLL somewhere safe first if you want to keep the verified file. A fresh build is not byte-identical to the checked-in DLL: the PE timestamp, debug information, and compiler version can differ, and a rebuild with llvm-mingw clang 23.1.5 gave `storm.dll` identical code, data, and relocation sections, while `smackw32.dll` differed only in the encoding of one address calculation inside the audio decoder (same behaviour). Compare rebuilt files by their code and exports, not by whole-file hash.

## Using the rebuilt DLLs

### Step-by-step instructions

1. **Find your game folder:** Open the Lords of Magic Special Edition folder that contains `lomse.exe` (or your rebuilt game executable) along with the original `smackw32.dll` and `storm.dll`. On most installs this is the `English` folder.
2. **Back up the originals:** Move the original `smackw32.dll` and `storm.dll` into a separate backup folder, or rename them (for example, `smackw32.dll.orig` and `storm.dll.orig`).
3. **Copy in the rebuilt DLLs:** Copy both rebuilt files into that same game folder:
   - `smackw32/build/smackw32.dll` -> `<game folder>/smackw32.dll`
   - `storm/build/storm.dll` -> `<game folder>/storm.dll`
   Keep the exact filenames `smackw32.dll` and `storm.dll`.
4. **Run the game normally:** Start the game as usual (works with both the original `lomse.exe` and the rebuilt `lomse_sa.exe` / `v1.01h` builds). No extra settings, launch options, or changes to the `.exe` are needed.

### How the game uses them

When `lomse.exe` starts, Windows automatically looks in the game's own folder first for `smackw32.dll` and `storm.dll`. Because the rebuilt files use the exact same filenames and answer all the same calls the game expects, the game loads and uses them automatically instead of the originals.

### Important notes

- **Single-player only for `storm.dll`:** Both DLLs are a straight drop-in replacement for single-player (campaigns, quests, battles, and all in-game movies). Multiplayer networking is not implemented in the rebuilt `storm.dll`; if you need multiplayer, use the original `storm.dll` (you can still use the rebuilt `smackw32.dll` by itself).
- **Switching back:** Remove the rebuilt `smackw32.dll` and `storm.dll` from the game folder and restore your backed-up originals.

## Technical summary

### smackw32.dll

- Original: RAD Game Tools, 1997, 71,680 bytes, 39 named exports (ordinals 1-39).
- `lomse.exe` imports 8 ordinals: 14 `_SmackOpen@12`, 17 `_SmackSoundOnOff@8`, 18 `_SmackClose@4`, 19 `_SmackDoFrame@4`, 21 `_SmackNextFrame@4`, 23 `_SmackToBuffer@28`, 32 `_SmackWait@4`, 38 `_SmackSoundUseDirectSound@4`. `storm.dll` also looks up Smacker exports by name.
- The rebuild exports the same 39 names at the same ordinals (checked against the original export table) and keeps the public Smack structure layout, including the fields the game reads: Width, Height, Frames, NewPalette, Palette, and FrameNum.
- Video decoding (Smacker video) is in `smk_decode.c`; audio decoding is in `smk_audio.c`. Sound output goes through DirectSound, loaded at run time.
- Rebuilt file: 227,840 bytes (larger than the earlier build because this build stores more debug information; the code itself is similar in size).

### storm.dll

- Original: Blizzard Storm Library 1.06, 1998, 202,752 bytes, 236 exports, all by ordinal (base 101, range 101-552, no names).
- `lomse.exe` imports 26 ordinals: SNet 101, 102, 103, 104, 105, 107, 109, 113, 114, 116, 117, 118, 121, 123, 127, 130; SFile 252, 253, 265, 266, 268, 269; StormDestroy 301; SMemAlloc 401; SMemFree 403; SErrSuppressErrors 468.
- The rebuild exports the same 236 ordinals with no names (checked against the original export table).
- Implemented in C (31 ordinals): SFile 252, 253, 265, 266, 267, 268, 269, 271; SMem 401, 403; SErr 463, 465, 468; StormDestroy 301; StormGetInstance 302; and the 16 SNet ordinals listed above. MPQ reading handles encrypted hash and block tables, encrypted sectors, PKWARE implode (via `blast`), and zlib sectors (via `zlib`). The SNet functions return the "no provider / no game" results Storm gives when no network provider is selected.
- The other 205 ordinals are `stdcall` stubs in `stubs.s` that return 0 and remove the right number of argument bytes from the stack. `export_purge.tsv` lists each ordinal's calling convention and argument byte count.
- Several ordinals imported by the DirectPlay providers are among those stubs (for example 206, 208, 211, 216, 346, 357, 423, 501, and, for `Battle.snp`, 251 and others), so multiplayer is not supported.
- Rebuilt file: 187,904 bytes (larger than the earlier build because this build stores more debug information; the code itself is similar in size).

## Verification results

| Test | Result |
|---|---|
| `smackw32.dll`: all 23 game movies decoded through the same API sequence the game uses, original vs rebuilt, every displayed frame (8-bit pixels) and palette compared | 23/23 movies, 8,481 frames, 0 mismatches |
| `smackw32.dll` exports | 39/39 names and ordinals match the original |
| `storm.dll`: every listed file in `gs.mpq` (1,315), `imp.mpq` (32), `pic.mpq` (160), `sndfx.mpq` (1,878), and `special.mpq` (1,217) opened and fully read, original vs rebuilt, size and hash of the decoded bytes compared | 4,602/4,602 files byte-identical, 0 failures |
| `storm.dll`: SMemAlloc with the zero-fill flag, and SMemFree | Same result on original and rebuilt |
| `storm.dll` exports | 236/236 ordinals match the original, ordinal base 101, no names |
| Live test: v1.01h All Fixes under Wine with both rebuilt DLLs | Passed: intro movies, main menu, new-game setup, and Fire campaign map on turn 1 displayed normally; process stayed alive; both rebuilt DLLs loaded from the game folder |

Comparison notes:

- The original `storm.dll` sets up its MPQ decryption table only when it is loaded as a static import. A console test that loads it with `LoadLibrary` makes the original fail to open archived files, so the comparison program imports `storm.dll` statically, as the game does.
- `imp.mpq` and `pic.mpq` have no internal file list, so only file names recovered from the game scripts were tested for those two archives.

## SHA-256 checksums

Verified rebuilt DLLs:

```
7ad284310b5285eae36ad9652003234046dbf719177dfaf77367c902a372984b  smackw32/build/smackw32.dll
daab0027c5578106f46989b6ffafec8e266c0614af2cffb9b3ca449b02a97d9a  storm/build/storm.dll
```

Original DLLs (for reference, not included here):

```
bb909b8c25320ba9b443b9ac42eccfb36c7f1b7671b3e3e18799bef6abdf8526  smackw32.dll (original)
44b824964d6994ebeaed46daf3ac4c1d7e48b4b8100102ed234098ed76822f99  storm.dll (original)
```

Source and scripts:

```
934898a93b8aa1694c168733b2eeb604c098b1b96f6ce09007c390f14a3b5c43  INVENTORY.md
c92acc9423aed591bf3b63b514fbf81ae0c730c42fba12f906ca7fb402072c0c  smackw32/build.sh
0cbabbdcb20ec41e8fa5bcc8a46e58fd128819c492af72b3daab3206283f13a1  smackw32/src/smackw32.c
1877222d56950eb5d32e99f923575e800f2f3c5235ef753ae59ca0100f40e382  smackw32/src/smackw32.def
384d4d098a52ff58c2a6ebab1c81d00aa83b31efbbd27b4fb8a50c4ef80b82dd  smackw32/src/smk.h
659fd5e2fb8d5df4a2d06cfe34715954261a2b40d0aabed6ebdb275a65044b1c  smackw32/src/smk_audio.c
a0914c9de42e25af1801cea508fecb17103772d31e89edc731149da24590a7f6  smackw32/src/smk_audio_internal.h
2429cddbebbb7e7fd2b01cb76831a03f8d4cad4a76dbe51e6b0a11f036c3d22c  smackw32/src/smk_decode.c
0547eaa9bbed48aa95ebe6aba5d68cd0b6f41fde55e4707825dad6f6faf6a476  storm/build.sh
ebe6ec1b37dbd2b03959f453a5eab298621dcb6e593954bf22fe88d1abcfa72e  storm/src/blast/blast.c
2b99276c3b40fd231a09df942a95a7cf007858e6bdf0a051fe29719316cc58a7  storm/src/blast/blast.h
354fe10ef33305a575c083fccfd9fb52d14cddd5ca98cdd9f4f4384f0d16376b  storm/src/export_purge.tsv
e09bddb046473995ca18e203f5e9737a50fd01a9080a8e12c5e8f24920218330  storm/src/storm.c
e105bc24ea3c20e6c008efe2274503ad321b8d07c595faf921cc3cdd1300b74d  storm/src/storm.def
26a8468ae23e5cacbd1bc8a731b26e865a266c45f0d495c87d03027b0b2df213  storm/src/stubs.s
d2af81a407f981ca99f88ce96c96920f0fa4687450b9f19b094411a9b90b15bc  storm/src/zlib/adler32.c
1b2d362913df80ff8c36e27cafeeee309c79cb1dc9a3332ba0b4910914e40800  storm/src/zlib/crc32.c
db28cf4a63a393dcc3b48501442c39520ae6c3cc6e4e105b6b0ee6bbfe234ed0  storm/src/zlib/inffast.c
ffa287937f391015ac93c30e1f663cae491348cf054b24b7d605fbfb212d01cd  storm/src/zlib/inffast.h
ecdd7c90aa0336a9c5225d330ab12029c8cdcf21ae20bb95d570404f673135b4  storm/src/zlib/inffixed.h
2bf18aca68cf441583132dffeb4f58fc829e874eb3b3d74507a6d11563ea0c12  storm/src/zlib/inflate.c
5cab8e1905005d20203078506199a9ade312ae47658d370b8e7e2fec3faa9ad2  storm/src/zlib/inflate.h
8c7cc065f8aaed52befa04ec75ee09f3ccf46699fc4f6cea12fdb645d98b4411  storm/src/zlib/inftrees.c
298daca458b45d57502c4631eb0b015fdd3c18be31418b56a1675992fcbe59c8  storm/src/zlib/inftrees.h
4f73e2d80113813452f7e3c0117e0847db323902a795902dca0466d3488e53a7  storm/src/zlib/zconf.h
5b3dc1c20e9b852ec1ef77f598c89129bae58de98d3773f91a4fc3071dd8cabf  storm/src/zlib/zlib.h
c368365bfb0325ac2c8dae3bb9b503daf371515707f020c54060e38ceb4d1206  storm/src/zlib/zutil.c
d757abb6e1bfe3fbc97f8179a8ca9865988a5eafacfe6ee48b5c6de6f18be8de  storm/src/zlib/zutil.h
```

## Third-party source notices

- `storm/src/zlib/` is zlib 1.3.1 inflate code, zlib License.
- `storm/src/blast/` is the PKWARE implode decompressor by Mark Adler, zlib-style license (see `blast.h`).

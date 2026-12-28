# lomse.exe rebuild tree (vanilla only — no mods here)

Goal: C source for every function of Lords of Magic SE 3.01 `lomse.exe` that behaves the same as the
original, proven one function at a time, then a standalone relink.

**Current entry point:** `./build.sh` produces `lomse_sa.exe` and `smackw32.dll` from source
(official llvm-mingw 20261104, default hookset `research/hookset_r149.txt`). Equivalence checks:
`python3 tools/equiv_suite.py --help`. Layout and release notes: `CHANGES.md`. Source-only
data/header emitters: `tools/gen_rsrc.py`, `tools/gen_data.py`, `tools/gen_pe.py`.
Never write into vanilla `game/LoM`.

**Current release:** v1.01h. It is built on v1.01g. **All Fixes**
(the default, in `Ready to Play/All Fixes/`) fixes five more bugs that were
already in the original 1998 game: a crash when checking train or hire
resources for a building or unit with an invalid owner, the later crash while
setting up a quest whose map file is missing (such as the Life Quest, which
still cannot start without its map file), a crash on the next end of turn
after a damaged save fails to load, a write past the end of an array when
cone targeting picks between objects on the same tile, and a save made during
a battle (such as the Order Quest Pellinor encounter) that could not be
loaded again. **Rebuild-Fixes Only** (in `Ready to Play/Rebuild-Fixes Only/`)
is unchanged from v1.01g and otherwise behaves like the original game. See
`CHANGES.md` and `docs/release-notes/RELEASE_NOTES_v1.01h.md`.

v1.01g was built on v1.01f. In both versions it fixes
one place where the rebuilt code did not match the original: the resource
addition in `0050f290` read its five amounts shifted by 4 bytes, which could
make computer players end a turn differently from the original game. **All Fixes**
(the default, in `Ready to Play/All Fixes/`) also adds guards in `004a51c0` and
`004e4900` for the division by zero that happens after a scenario map fails to
load, for example the Life Quest, whose map file `map/life.lgd` is not included
in the game. Those guards remove that division-by-zero crash, but the Life Quest
still cannot start without its map file and the game still stops later.
**Rebuild-Fixes Only** (in `Ready to Play/Rebuild-Fixes Only/`) has the resource
fix and otherwise behaves like the original game. See `CHANGES.md` and
`docs/release-notes/RELEASE_NOTES_v1.01g.md`.

v1.01f was built on v1.01e and fixes one more
bug that was already in the original 1998 game: cursed Order artifacts
(the Grail Shield, the Pure Sword and the Sword of Advent) can push an
Order warrior's maximum health down to 0, and the game then divides by
zero and crashes. **All Fixes** (the default, in `Ready to Play/All Fixes/`) has
this fix. **Rebuild-Fixes Only** (in `Ready to Play/Rebuild-Fixes Only/`,
tag `v1.01e-port-only`) is unchanged from v1.01e and behaves like the
original game. See `CHANGES.md` and `docs/release-notes/RELEASE_NOTES_v1.01f.md`.

v1.01e was built on v1.01d and came in two
versions. **All Fixes** fixed seven more
places where the rebuilt code did not match the original, plus 19 bugs that
were already in the original 1998 game (mostly crashes or memory overwrites
on bad input such as damaged saves, bad script ids or long chat lines).
**Rebuild-Fixes Only** had just the seven rebuild fixes and behaved like the
original game. See `CHANGES.md` and `docs/release-notes/RELEASE_NOTES_v1.01e.md`.

v1.01d was built on v1.01c. It fixed one
original-game bug: in `004e74d0` a table search that found nothing read a
never-written stack value instead of taking the clean "not found" path. It
also fixes seven places where the rebuilt code did not match the original:
four unit float fields read as integer bits and the distance square-root
rounding (`00421180`), an extra argument on DirectPlay multiplayer calls
(`0044b210`, `0044acd0`), and NaN float-comparison branches (`0041ae90`,
`00519b30`). See `CHANGES.md` and `docs/release-notes/RELEASE_NOTES_v1.01d.md`.

v1.01c was built on v1.01b and had one change: the
leftover sound debug log (`lomse_sa_audio.log`) is removed. v1.01b wrote that
file next to the exe on every sound play and file open, which the original game
never does. The change is in `004fec80` only. See `CHANGES.md` and
`docs/release-notes/RELEASE_NOTES_v1.01c.md`.

v1.01b built on the v1.01a release and added
six fixes versus that image. The visible one is a missing fortress
gate sprite during sieges (`00411ba0`). The others are a low-memory
warning that printed "(null)" (`00505d80`), wrong arguments on the
ambient-sound script command (`0047aa20`), a wrong debug-grid colour
(`00504ce0`), a sound-buffer counter that subtracted the wrong
field (`00478f60`, no gameplay effect), and an exact-match cleanup of
the lighting-grid function (`00519b30`, no gameplay effect). See `CHANGES.md` and
`docs/release-notes/RELEASE_NOTES_v1.01b.md` for the function-level notes.

v1.01a fixed number formatting (`0053ca20`): values printed with `%g`
had their decimal point shifted one place to the left (for example, 56
showed as "5.6" and 4675 showed as "467.5").

v1.01 added 23 bug fixes versus v1.0: 22 script-engine cases where
an empty stack read leftover garbage instead of zero, and one multiplayer
setup bug where `SelectProvider` (`0044abc0`) called the sound API
(`DirectSoundCreate`) instead of the networking API (`DirectPlayCreate`).

v1.0 was the first public release. It is a complete
decompile of Lords of Magic Special Edition 3.01, rebuilt so a standalone
`lomse_sa.exe` can run natively on Windows 11 from a legitimate install,
without a CD or Sierra registry keys. It includes fixes from internal
development builds: direct exe launch (no DPStub handoff), No-CD path
handling, a 16-bit fake-primary color fix, Special-mpq / announcer
fallbacks, and the sample-playback fix. `IDirectSoundBuffer::Play` in
`00478c00` now passes vanilla's third `dwFlags` argument (`uStack_14`).
An earlier two-argument `Play(buf, 0, 0)` call left Windows 11 dropping
every static sample (menu clicks and announcer) while menu music (correct
3-arg Play) still worked. 8-bit SFX are always upsampled to 16-bit before
CreateSoundBuffer, with music-like `0xE0|LOCSOFTWARE|GLOBALFOCUS` flags
first. (v1.0 to v1.01b also wrote a `lomse_sa_audio.log` debug log; it is removed in v1.01c.) See `CHANGES.md`.

Official inputs (read-only): vanilla `lomse.exe` md5 `92a0d830e54a9d2934bb3e9b71dcad80`,
vanilla `smackw32.dll` md5 `069f9a1bb3a768e2e42ccd2b66c0f77d`. The tools default to
`/workspace/lom_project/game/LoM/English/lomse.exe`. The harness forwards all 39 Smack
exports to `smackw32_orig.dll` (copy the vanilla DLL to that name next to the rebuilt
`smackw32.dll`).

## Folder layout

- `README.md`, `CHANGES.md`, `build.sh`, `SHA256SUMS` – this guide, the change log,
  the build script, and the checksum list.
- `Ready to Play/` – the playable games: `All Fixes/` (the default) and
  `Rebuild-Fixes Only/`, each with `lomse_sa.exe`, its `.manifest` and `HOW TO PLAY.txt`.
- `src/` – the rebuilt game code.
- `include/` – shared header files used when compiling `src/`.
- `harness/` – source of the test DLL `smackw32.dll`, which `build.sh` also builds.
- `tools/` – the build and check scripts.
- `docs/release-notes/` – release notes.
- `third_party_dll_decompiles/` – clean C reimplementations, build scripts, static analysis report, and verified rebuilt copies of `smackw32.dll` and `storm.dll`.
- `research/` – material kept for reference: the raw decompiler output
  (`research/ghidra_out/`), the hookset (`research/hookset_r149.txt`, used by the build)
  and older one-off scripts (`research/tools/`).

## Layout
- `research/ghidra_out/` – exported by `ghidra_scripts/ExportRebuildInfo.java` + `ExportExternals.java`
  (read-only on the Ghidra project): `funcs.tsv`, `globals.tsv`, `externals.tsv`, `types.h`,
  `code/<addr>.c` (raw decomp), `overrides.tsv`.
- `include/lom.h` – prelude: Ghidra types, CONCAT/SUB/ZEXT/CARRY helpers, minimal Win32 types.
- `src/fn/<addr>.c` – accepted C (6123 functions).
- `src/asm/<addr>.c` – generated naked C for 651 EH funclets.
- `src/asmfn/<addr>.c` – three stay-asmfn helpers (`004d5735`, `00539630`, `005399b0`).
- `src/rt/rt.c` – memcpy/memset/memmove/memcmp for the freestanding build.
- `src/rdata`, `src/data`, `src/rsrc`, `src/pe` – sourced sections and the PE/IAT script.
- `src/rawtext` – remaining `.text` gaps (padding, jump tables, mid-entry tails) as assemblable bytes.
- `harness/` – `hook.c` (proxy `smackw32.dll` that patches rebuilt functions into `lomse.exe` at load)
  and `smackw32.def` (forwards all 39 exports to `smackw32_orig.dll`).
- `research/hookset_r149.txt` – official hookset (6777 entries: 6123 fn + 3 asmfn + 651 asm; same
  membership as r142 / r141 / r140). Sidecar `lomse_sa.exe.manifest` (dpiAware,
  supportedOS Win10/11) is shipped next to the exe, not embedded, so vanilla `.rsrc`
  stays byte-identical.
- `tools/` – the scripts `build.sh` and the equivalence check run (see Pipeline below).
- `research/tools/` – one-off analysis, test and debug scripts from development,
  including `research/tools/test_0053cff0.py` (native `_output` difftest). Not needed to build.
- `docs/release-notes/` – the notes for each release (v1.01b to v1.01h).
- `SHA256SUMS` – SHA256 of every file in this tree, to check a download is complete.
  `build/` – objects, test DLLs, reports (regenerable; not required in a clean checkout).

## How to build

Official compiler: llvm-mingw 20261104 (`/opt/llvm-mingw`). From this directory:

    ./build.sh

or `./build.sh research/hookset_r149.txt build/release`. Install the resulting `lomse_sa.exe` /
`smackw32.dll` only into `game/LoM_rb` and `game/LoM_rb2`. The harness also needs
`smackw32_orig.dll` (vanilla) in the same English directory.

Rebuild flags used for the official 1.01b and 1.01c / hookset_r149 images include
`-Wl,--no-insert-timestamp` and `-Wl,--build-id=none` on the rb_part and harness links.
The shipped v1.01c Ready to Play `lomse_sa.exe` is md5 `fb00fde2447e41e5a4311a16dd3fb8b3`,
SHA256 `ff76adbfabce95397078901eb23835d0d022ce9484500cb9bbec0f22c40aa51a`
(3255296 bytes). The v1.01b exe was md5 `8ecab7e3ab6888202cd28287ff5a513a`,
SHA256 `8d4d0071d524c2328b2a9515e22be5f58866f8e3bb28df7dadafdc3725411404`.

This 1.01b image includes six decompiled-C fixes versus the v1.01a
`lomse_sa.exe` (SHA256
`e1ce821d19a72e5da6eda5145cb25807e4b41ad360d028ac0694d3fb2355c95e`). See
`CHANGES.md` for the function-level notes.

## Pipeline (lower-level)

```
export PATH=/opt/llvm-mingw/bin:$PATH
python3 tools/cc.py fn
python3 tools/cc.py asm
python3 tools/cc.py asmfn
python3 tools/cc.py rt
SA_STRICT=0 SA_PE=1 SA_RAWSRC=... SA_RDATA=src/rdata/rdata.bin \
  SA_DATA=src/data/data.bin SA_RSRC=src/rsrc/rsrc.bin \
  python3 tools/build_standalone.py research/hookset_r149.txt build/release/lomse_sa.exe
python3 tools/build_harness.py research/hookset_r149.txt fn
```

Harness env vars: `LOMRB_HOOKS=none` (load but patch nothing), `LOMRB_SKIP=addr,addr`,
`LOMRB_ONLY=addr,addr`.

## Equivalence

`python3 tools/equiv_suite.py --exe lomse_sa.exe --hookset research/hookset_r149.txt` runs the
section / thunk / hook-hit / no-original-`.text` checks (see `CHANGES.md` and
`tools/equiv_*.py`). A live three-way compare of turn screenshots is
`tools/equiv_threeway.py`. In-game tests must use copies (`LoM_rb` / `LoM_rb2` or isolated
test trees), never vanilla `game/LoM`.

## Third-Party DLL Decompilations (`smackw32.dll` and `storm.dll`)

`third_party_dll_decompiles/` contains clean C reimplementations, build scripts, static analysis results, and verified rebuilt copies of the two third-party DLLs that `lomse.exe` loads:
- `smackw32.dll` (Smacker video playback — verified across all 23 `.smk` movies, 8,481 frames, 0 mismatches).
- `storm.dll` (MPQ archive reading and memory — verified across all 4,602 archive files, byte-identical).

### How to use the rebuilt DLLs

1. **Find your game folder:** Open the Lords of Magic Special Edition folder that contains `lomse.exe` (or `lomse_sa.exe`) and the original `smackw32.dll` and `storm.dll` (usually the `English` folder).
2. **Back up the originals:** Move the original `smackw32.dll` and `storm.dll` to a backup folder, or rename them (for example, `smackw32.dll.orig` and `storm.dll.orig`).
3. **Copy in the rebuilt DLLs:** Copy both files into that game folder keeping their exact filenames:
   - `third_party_dll_decompiles/smackw32/build/smackw32.dll` -> `<game folder>/smackw32.dll`
   - `third_party_dll_decompiles/storm/build/storm.dll` -> `<game folder>/storm.dll`
4. **Launch the game normally:** Windows automatically looks in the game's own folder first for `smackw32.dll` and `storm.dll`, so the game loads the rebuilt DLLs on its own with no extra setup or changes to the `.exe`.

**Notes:**
- Both DLLs are a drop-in swap for single-player (campaigns, quests, battles, and all movies). Multiplayer networking is not implemented in the rebuilt `storm.dll`; keep the original `storm.dll` if you need multiplayer.
- To switch back, remove the rebuilt DLLs and restore your backed-up originals.
- See `third_party_dll_decompiles/README.md` for full build steps, verification details, and SHA-256 checksums, and `third_party_dll_decompiles/STATIC_ANALYSIS_REPORT.md` for the static analysis report.

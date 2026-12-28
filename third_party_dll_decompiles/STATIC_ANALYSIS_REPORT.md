# Static analysis of the smackw32.dll and storm.dll decompilations

This report covers the C reimplementations in `smackw32/src/` and `storm/src/`. It lists every suspected issue the analyzers and a manual review raised, says which ones were real, describes each fix, and gives the re-verification results.

## In plain English

- The code was checked with four automatic analyzers (compiler warnings, the Clang Static Analyzer, clang-tidy, and cppcheck) and then read by hand for memory, bounds, leak, and calling-convention problems.
- **Four real bugs were found and fixed:**
  1. **storm.dll network functions cleaned up the wrong number of arguments.** Three network functions that the game imports (ordinals 101, 103 and 104) removed the wrong number of argument bytes from the stack when they returned. After such a call the game's stack pointer would be off by 4, 4 and 12 bytes. This only matters on multiplayer screens, which this rebuild does not support, but it was a real mismatch with the original DLL and is now corrected.
  2. **smackw32.dll leaked memory when a movie file was rejected.** If a file started like a Smacker movie but was damaged further in, the partially built decoder state was thrown away without being freed.
  3. **smackw32.dll could hang on a movie with an impossible frame count.** A damaged header claiming about 4 billion frames made the frame-table size calculation wrap around, and opening the file then looped for a very long time. The edge-case test reproduced this hang before the fix; afterwards the file is rejected straight away.
  4. **storm.dll leaked a small file record when an archived file failed to decode,** and it accepted archives with an impossible sector-size setting that could make later decoding divide by zero or loop forever.
- Several smaller safety gaps were also closed: missing checks for failed memory allocations, missing limits on movie dimensions, and a missing guard against a video being drawn past the right edge of its destination.
- After the fixes, both DLLs still match the originals exactly: all 23 movies (8,481 frames) decode with 0 mismatches, and all 4,602 archive files are byte-identical. The game (v1.01h All Fixes) ran under Wine with both rebuilt DLLs through the intro movies, the main menu, and the Life campaign map on turn 1, with no errors.
- The remaining analyzer warnings are false positives or harmless style notes, explained below. The bundled zlib and blast sources were left unchanged.

## Tools used

| Tool | Settings |
|---|---|
| `i686-w64-mingw32-clang` (llvm-mingw) | `-O2 -Wall -Wextra -Wshadow -Wformat=2 -Wconversion`, plus `-Wall -Wextra` alone |
| Clang Static Analyzer | `clang --analyze` with the same 32-bit Windows target |
| clang-tidy 19.1.7 | default checks, 32-bit Windows target |
| cppcheck 2.17.1 | `--enable=all --inconclusive --check-level=exhaustive` |
| Manual review | bounds, integer overflow, NULL checks, leaks, calling conventions, and a comparison of every export's stack cleanup (`ret N`) between the original and rebuilt DLLs |

## Findings before the fixes

### Compiler warnings (`-Wall -Wextra -Wshadow -Wformat=2 -Wconversion`)

| File | Warning | Verdict |
|---|---|---|
| `smackw32.c` | `g_last_open_ms` set but never used | Harmless. Removed the unused variable. |
| `smackw32.c` | missing `format(printf)` attribute on `dbg` | Harmless. Attribute added; all debug format strings were already correct. |
| `smackw32.c`, `smk_decode.c`, `smk_audio.c`, `smk_audio_internal.h` | 13 `implicit conversion changes signedness` notes (`-Wconversion`) | Harmless: all values were small non-negative numbers. Explicit casts added anyway so the files are clean under `-Wconversion`. |
| `storm.c` | `suppress_errors` and `open_seq` set but never used | Harmless. Removed. |

Under `-Wall -Wextra` alone, the only warnings were the three unused-variable ones above.

### Clang Static Analyzer and clang-tidy

| Location | Warning | Verdict |
|---|---|---|
| `smk_audio.c:49` | "left operand of '+' is a garbage value" on `pred[idx / 2]` | **False positive.** `stereo` is a single bit (0 or 1), so the loop `for (i = stereo; i >= 0; i--)` always fills `pred[0]`, and `pred[1]` when stereo. The analyzer did not see that `stereo` cannot be negative. The array is now zero-initialized, which changes nothing but silences the warning. |
| `storm.c` | "use of memory allocated with size zero" / "malloc allocation size of 0" | **Mostly false positive.** `malloc(b->fsize)` is only reached after `fsize == 0` has been handled. `block_count == 0` could make `malloc(0)`, which is harmless here; it now allocates at least one entry. The sector-table allocation could theoretically be zero only if the size wrapped; a guard was added. |
| `storm.c` and `smackw32.c` | clang-tidy "call to memcpy/memset is insecure" (DeprecatedOrUnsafeBufferHandling) | **False positive.** This check flags every `memcpy`/`memset` because the optional C11 Annex K functions are not used. Each call site was checked by hand instead (see manual review). |
| `zlib/inflate.c` | 5 "left shift overflows" notes | Vendored zlib 1.3.1 code; known analyzer noise in its window-size checks. Not changed. |

### cppcheck

No errors or warnings in our own files. Only style notes (exported functions look unused because cppcheck does not see the export table, pointers that could be `const`, and similar). In vendored code, cppcheck reported one "uninitialized variable: buf" in `zlib/inflate.c` (`inflateSync`), which is a known false positive in zlib and is not used by the game. `blast.c` produced only the same style notes.

### Export calling conventions and stack cleanup

Every export of the original DLLs was disassembled and its `ret N` (bytes removed from the stack on return) compared with the rebuilt DLL.

- **smackw32.dll:** all 39 exports match the original names, ordinals, and stack cleanup.
- **storm.dll:** 233 of 236 exports matched. Three did not:

| Ordinal | Function | Original `ret` | Rebuild before fix | Game call sites |
|---|---|---|---|---|
| 101 | SNetCreateGame | 40 (10 arguments) | 36 (9 arguments) | pushes 10 arguments |
| 103 | SNetEnumProviders | 4 (1 argument) | 8 (2 arguments) | pushes 1 argument |
| 104 | SNetEnumDevices | 16 (4 arguments) | 4 (1 argument) | pushes 4 arguments |

Two other differences were checked and are not bugs: ordinal 465 (SErrSetLastError) ends in a tail jump to `SetLastError`, which removes the 4 argument bytes itself, and ordinal 334 is an unused stub whose original uses an indirect jump.

## Real issues and fixes

### storm.dll

1. **Wrong stack cleanup in SNet ordinals 101, 103 and 104 (real bug).** The function signatures in `storm.c` and the `@N` sizes in `storm.def` now match the original: 101 takes 10 arguments, 103 takes 1, and 104 takes 4. A small test program measured the stack pointer after calling each function with the number of arguments the game pushes: before the fix the stack was off by +4, -4 and +12 bytes; after the fix all three are 0, the same as the original.
2. **Impossible sector-size shift accepted (real risk on damaged archives).** `sector_size = 512 << shift` used the 16-bit shift from the header without checking it. A shift of 32 or more is undefined behaviour, and a shift that produced 0 would make later sector loops divide by zero or never end. Archives with a shift above 16 are now rejected, and decoding checks that the sector size is not zero. All five game archives use shift 0.
3. **Leaked file record when decoding failed (real leak).** When an archived file was found but could not be decoded, the new file record stayed in the open-file list with its marker cleared, so it could never be closed or freed. It is now removed from the list and freed.
4. **Allocation sizes.** Hash and block tables are allocated with `size_t` arithmetic, a zero block count allocates one entry instead of zero bytes, the sector count is computed in 64-bit arithmetic, and an impossible sector count or sector-table size is rejected.

### smackw32.dll

5. **Leak when a movie was rejected after its header was read (real leak).** `smk_parse` takes ownership of the file data once the header is accepted, but when it failed later (truncated tables, bad trees, failed allocation) `SmackOpen` freed only the data and the wrapper, leaking the frame tables, trees, and frame buffer. It now calls `smk_free` in that case.
6. **Hang on an impossible frame count (real bug on damaged files).** With a frame count near 4 billion, `5 * frame count` wrapped around in 32-bit arithmetic, the table-size check passed, and opening the file looped over billions of frames. Headers with more than 16,777,216 frames are now rejected, and the table-size check uses 64-bit arithmetic. The game's largest movie has 1,098 frames.
7. **No limit on movie dimensions (risk on damaged files).** Width times height could overflow and give an undersized frame buffer. Width and height must now be between 1 and 8,192. The game's movies are 500x292 or 640x480.
8. **Unchecked allocations in `SmackOpen` (risk if memory runs out).** The frame-audio table, current image, and audio buffer growth (`realloc`) were not checked, and the audio buffer size could overflow. Failures now free everything and return NULL, and an audio buffer larger than 2 GB is refused.
9. **Unchecked allocations in the frame cache (risk if memory runs out).** The per-frame image and palette cache did not check `malloc`, and its cleanup walked the list until a NULL entry. Allocation failures are now handled, and cleanup uses the stored frame count.
10. **Huffman tree walk bounds (hardening).** The big-tree decoder stopped only at `count + 4`, which could be past the allocated nodes for a damaged tree, and the "last value" slots were not checked. The walk now stays within the node count, and the reset checks its indexes. Valid trees never reach these limits, and the movie comparison confirms no change.
11. **Drawing past the right edge of the destination (hardening).** `SmackToBuffer` clipped the bottom but not the right edge. It now clips each row to the destination pitch. The game always passes a pitch at least as wide as the video, so normal playback is unchanged.
12. **Debug message in the wrong place.** "open file failed" was logged after a successful read. It is now logged only when the read fails.

## Not changed

- The rebuilt storm.dll still does not implement multiplayer. The SNet functions return "no network" answers, and the other 205 ordinals are stubs. The stack cleanup of those stubs already matched the original.
- Closing an archive while files from it are still open is not supported by the original API contract either; decoded file data is owned by each file handle, so reading an open file after closing its archive is still safe.
- Vendored `zlib/` and `blast/` sources were not modified.

## Re-verification after the fixes

| Check | Result |
|---|---|
| `-Wall -Wextra -Wshadow -Wformat=2 -Wconversion` on `smackw32.c`, `smk_decode.c`, `smk_audio.c`, `storm.c` | 0 warnings |
| Clang Static Analyzer and clang-tidy on our own files | 0 warnings (apart from the blanket "insecure memcpy/memset" style check) |
| smackw32.dll movies: original vs rebuilt through the game's API sequence, all 23 `.smk` movies | 23 movies, 8,481 frames, `mismatched_files=0` |
| smackw32.dll edge cases: NULL handle calls, NULL name, missing file, empty file, garbage file, header/tables/half/tail truncated files, huge width, huge frame count, zero width, corrupt frame-size table, then a good file | All handled without crashing; damaged headers rejected; good file still plays. Before the fix, the huge-frame-count file hung until the test timed out. |
| storm.dll archives: original vs rebuilt, every listed file in gs.mpq (1,315), imp.mpq (32), pic.mpq (160), sndfx.mpq (1,878), special.mpq (1,217), decoded bytes compared directly | 4,602/4,602 byte-identical, 0 failures |
| storm.dll edge cases: NULL names and outputs, missing archive, non-archive file, invalid and NULL handles, double close, read with NULL buffer, read past end, negative seek, damaged archives (sector shift 40, huge hash count, block table past end, zero block count, truncated archive) | All returned errors without crashing; the good archive still reads correctly afterwards |
| storm.dll SNet stack cleanup for ordinals 101, 103, 104 | Matches the original (0 bytes difference) |
| Export tables | smackw32.dll 39/39 names and ordinals match; storm.dll 236/236 ordinals match |
| Live test: v1.01h All Fixes under Wine with both rebuilt DLLs | Intro movies, main menu, new-game setup, and the Life campaign map on turn 1 displayed normally; process stayed alive; both rebuilt DLLs loaded from the game folder; Wine log empty |

## SHA-256 of the rebuilt DLLs after the fixes

```
7ad284310b5285eae36ad9652003234046dbf719177dfaf77367c902a372984b  smackw32/build/smackw32.dll
daab0027c5578106f46989b6ffafec8e266c0614af2cffb9b3ca449b02a97d9a  storm/build/storm.dll
```

# Lords of Magic Special Edition — third-party DLL inventory

Source copies are in `original/`. Hashes below are of those copies, which match the files in the installed game folder.

`lomse.exe` (original and v1.01h All Fixes) statically imports only two of the five DLLs: `smackw32.dll` and `storm.dll`. Neither `lomse.exe` nor v1.01h contains the strings `goggame`, `GameuxInstallHelper`, or `dbghelp`, so those three are not loaded by the game through `LoadLibrary` either.

## Summary

| DLL | Size (bytes) | Exports | Used by lomse.exe? | Role |
|---|---:|---:|---|---|
| smackw32.dll | 71,680 | 39 named | Yes, static import by ordinal | RAD Smacker video playback |
| storm.dll | 202,752 | 236, all by ordinal (no names) | Yes, static import by ordinal | Blizzard Storm 1.06: MPQ archives, memory, network |
| goggame.dll | 277,824 | 0 | No | GOG Games Explorer definition resource |
| GameuxInstallHelper.dll | 96,264 | 20 named | No | Microsoft Game Explorer install helper |
| Launcher_dbghelp.dll | 1,230,992 | 231 named | No | Microsoft DbgHelp, shipped beside the GOG launcher |

## smackw32.dll

- Size: 71,680 bytes
- SHA-256: `bb909b8c25320ba9b443b9ac42eccfb36c7f1b7671b3e3e18799bef6abdf8526`
- MD5: `069f9a1bb3a768e2e42ccd2b66c0f77d`
- PE timestamp: 1997-01-28 (RAD Game Tools, Watcom linker 2.18)
- Exports: 39, all named (`_SmackOpen@12`, `_SmackDoFrame@4`, ...), ordinals 1–39
- `lomse.exe` imports 8 ordinals:

| Ordinal | Name |
|---:|---|
| 14 | `_SmackOpen@12` |
| 17 | `_SmackSoundOnOff@8` |
| 18 | `_SmackClose@4` |
| 19 | `_SmackDoFrame@4` |
| 21 | `_SmackNextFrame@4` |
| 23 | `_SmackToBuffer@28` |
| 32 | `_SmackWait@4` |
| 38 | `_SmackSoundUseDirectSound@4` |

- Also referenced by name from `storm.dll` (`smackw32.dll` string), which loads Smacker for its own video functions.
- Used by `lomse.exe` itself: yes.
- Rebuilt C replacement: `smackw32/build/smackw32.dll`.

## storm.dll

- Size: 202,752 bytes
- SHA-256: `44b824964d6994ebeaed46daf3ac4c1d7e48b4b8100102ed234098ed76822f99`
- MD5: `b6799c17cca98ea61d01e0402e89264c`
- Version resource: Blizzard Entertainment, Storm Library, FileVersion 1.06, 1998
- Exports: 236, ordinal base 101, ordinal range 101–552, **0 named**. Callers import by ordinal.
- `lomse.exe` imports 26 ordinals (same list in v1.01h All Fixes):

| Ordinal | Name |
|---:|---|
| 101 | SNetCreateGame |
| 102 | SNetDestroy |
| 103 | SNetEnumProviders |
| 104 | SNetEnumDevices |
| 105 | SNetEnumGames |
| 107 | SNetGetGameInfo |
| 109 | SNetGetNumPlayers |
| 113 | SNetGetPlayerName |
| 114 | SNetGetProviderCaps |
| 116 | SNetInitializeDevice |
| 117 | SNetInitializeProvider |
| 118 | SNetJoinGame |
| 121 | SNetReceiveMessage |
| 123 | SNetRegisterEventHandler |
| 127 | SNetSendMessage |
| 130 | SNetSetGameMode |
| 252 | SFileCloseArchive |
| 253 | SFileCloseFile |
| 265 | SFileGetFileSize |
| 266 | SFileOpenArchive |
| 268 | SFileOpenFileEx |
| 269 | SFileReadFile |
| 301 | StormDestroy |
| 401 | SMemAlloc |
| 403 | SMemFree |
| 468 | SErrSuppressErrors |

- Also statically imported by the DirectPlay service providers `Standard.snp` (13 ordinals: 118, 206, 208, 211, 216, 222, 346, 357, 401, 403, 423, 465, 501) and `Battle.snp` (48 ordinals, including the SFile set 251, 252, 253, 265, 266, 268, 269).
- No `LoadLibrary` of other storm names was found in `lomse.exe`.
- Used by `lomse.exe` itself: yes.

## goggame.dll

- Size: 277,824 bytes
- SHA-256: `85825c954c4533684902f6c9a9d9a90e38293dcc78566d22bd7bdb0993d62598`
- MD5: `fceea6c35b5c9d179e8289ba8c2251c6`
- PE timestamp: 2013-11-05. Internal name `GDF_GOGgame.dll`.
- Exports: 0
- Imports: KERNEL32 only (58 functions)
- Contains a Windows Games Explorer `GameDefinition` resource naming `lomse.exe` and a GOG support link. Most of the file is resources.
- Not imported by `lomse.exe`, the launcher, or `DPStub.exe`, and its name does not appear in those binaries.
- Used by `lomse.exe` itself: no. GOG packaging / Games Explorer metadata only.

## GameuxInstallHelper.dll

- Size: 96,264 bytes
- SHA-256: `b07ffcd0af80f6b9fba09abe816ba2f0ff0d336639f1768fc317291bc635ece6`
- MD5: `4d3ac88054df63fc810427bdaa96c458`
- Version resource: Microsoft Corporation, Game Explorer Install Helper DLL, 1.00.000.0000
- PE timestamp: 2008-03-05
- Exports: 20 named (AddToGameExplorerA/W, RemoveFromGameExplorer, CreateTaskA/W, RegisterWithMediaCenterA/W, and related install helpers)
- Not imported by `lomse.exe`, the launcher, or `DPStub.exe`, and its name does not appear in those binaries.
- Used by `lomse.exe` itself: no. Installer / Games Explorer registration only.

## Launcher_dbghelp.dll

- Size: 1,230,992 bytes
- SHA-256: `a2b0274e4215e778bfd122ac9b0e389984f6ea4d7f97019c2027d95e7916331e`
- MD5: `9963772b75e3bd3fc3ffc61fbdaa4546`
- Installed as `English/Launcher/dbghelp.dll`. The inventory copy is named `Launcher_dbghelp.dll`.
- Version resource: Microsoft DbgHelp, file version 6.3.9600.17298
- PE timestamp: 2014-10-25
- Exports: 231 named (symbol and minidump APIs, including `MiniDumpWriteDump`)
- Not imported by `lomse.exe`.
- `Launcher/LOMLauncher.exe` contains the strings `MiniDumpWriteDump` and `launcher_crash_report`, so the launcher loads this DLL for crash reports. It is not a static import of the launcher.
- Used by `lomse.exe` itself: no. GOG launcher crash-report helper only.

## LoadLibrary check

`lomse.exe` imports `LoadLibraryA` and `GetProcAddress`, but the only third-party DLL names stored in the executable are `STORM.dll` and `smackw32.DLL`. `SNWValid.dll` and `SierraNW.dll` are mentioned as optional network checks and are not present in the game folder.

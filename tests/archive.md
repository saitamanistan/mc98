# SPEC / TEST: Archive Tool Integration (Issue #10)

## Specification
- Detects `.LZH`/`.LHA` (LHA) and `.RAR` (RAR) case-insensitively via `src/archive.inc`.
- External tools (`LHA.EXE`/`LHA.COM`, `RAR.EXE`/`RAR.COM`) are resolved from `MC98.INI` (`LHA=`/`RAR=`), `PATH`, or the current directory. External tools are not bundled.
- Supports extracting (`Shift+F6`), creating a new archive from a single file (`Shift+F7`), and listing (`Shift+F9`).

## Test Cases
- Normal: `.LZH`, `.LHA`, `.RAR` in upper/lower/mixed case return expected kinds.
- Boundary/Error: no extension, unsupported extension (`.ZIP`), empty string return `0`.
- Integration (FreeDOS + Unicorn): create, overwrite protection, list, extract, and content verification with user-supplied `LHA 2.55e`.

## Results
- C89 unit test (`tests/test_archive.c`): passed.
- FreeDOS + Unicorn with `LHA 2.55e`: create, protect existing archive, list, and extract passed. Note: `LHA 2.55e` reported `no file` with exit code `0` on malformed input, so exit code `0` does not guarantee integrity.
- Unverified: real DOS `RAR`, MS-DOS 6.20, interactive overwrite prompts, and partial-extract recovery.

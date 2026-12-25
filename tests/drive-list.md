# SPEC / TEST: DOS Drive Selection List (Issue #1)

## Specification
- `V` opens a popup listing logical DOS drives via IOCTL `4408h`. Invalid drives (`0x0F`) are excluded; uncertain candidates display `?`.
- `Up`/`Down` moves selection, `Enter` switches the active pane to that drive root, `ESC` cancels.
- DOS `INT 24h` critical errors are handled via `_harderr()` returning `_HARDERR_FAIL`, reporting concise messages (`harderr_text()`) while preserving the original pane state.

## Test Cases
- Normal: detects `A:`, excludes invalid `Z:`, switches pane roots independently, restores DOS cwd.
- Error/Boundary: empty/unready drive, write-protected media, unknown error code, `ESC` cancel.

## Results
- C89 unit test (`tests/test_drive_list.c`, including `harderr_text()`): passed.
- FreeDOS + Unicorn (`tests/run_freedos_drive_list.py`): passed.
- Unverified: MS-DOS 6.20 and physical empty-drive testing.

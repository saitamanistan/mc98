# SPEC / TEST: Per-Panel Sorting (Issue #6)

## Specification
- `S` (or `Options` → `Sort order`) opens a bordered popup with 6 modes (`Name`, `Size`, `Date` × `ascending`/`descending`). Current mode is marked with `*`; `Up`/`Down` wraps via `sort_menu_step()`, `Enter` applies, `ESC` cancels.
- `..` and directories always stay ahead of regular files.

## Results
- C89 unit test (`tests/test_sorting.c`, including `sort_menu_step()`): passed.
- Unverified: MS-DOS 6.20 and visual check of the popup on real hardware.

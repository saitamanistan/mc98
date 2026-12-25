# SPEC / TEST: Directory Listing Limit and Shift-JIS Names (Issue #7)

## Specification
- Per-pane listing limit is `300` entries (including `..`). Truncation displays a warning on row `23` and disables batch operations on that pane.
- Shift-JIS 8.3 filenames render in PC-98 double-width cells (`src/text_cells.inc`) while preserving raw DOS byte sequences for file operations.

## Test Cases
- Normal: ASCII and Shift-JIS 8.3 names render accurately; path separator detection respects Shift-JIS trail bytes.
- Boundary: 300 entries accepted; 301st sets `truncated` flag and disables batch operations.

## Results
- C89 unit test (`tests/test_text_cells.c`): passed.
- FreeDOS + Unicorn (`tests/run_freedos_directory_list.py`): passed.
- Unverified: Japanese filename input, long filenames (LFN), and MS-DOS 6.20.

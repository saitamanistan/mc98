# SPEC / TEST: Multi-Selection and Batch Operations (Issue #4)

## Specification
- `Space` toggles marking on the selected entry (excluding `..`) and advances the cursor down 1 row (staying put at the last row).
- `F5`/`C`, `F6`/`M`, and `F8`/`D` operate on all marked entries after confirmation.
- Batch operations are disabled if the active pane listing is truncated (`>300` entries).
- When all batch items succeed, MC98 returns straight to the pane with a status count. When any item fails, a bordered popup lists per-item results.

## Test Cases
- Normal: mark/unmark multiple entries, batch copy/move/delete, all-succeed status return.
- Error/Boundary: `..` cannot be marked, empty list, truncated listing disables batch, partial failure popup shown.

## Results
- C89 unit tests (`tests/test_batch.c`): passed.
- Unverified: MS-DOS 6.20, real hardware, and live >300-entry DOS tests for the popup summary update.

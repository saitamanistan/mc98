# SPEC / TEST: Text Viewer Scrolling and Search (Issue #9)

## Specification
- Read-only viewer with 78-cell wrapping and Shift-JIS rendering.
- Flicker-free rendering: no full-screen blanking; each row clears trailing columns to column `80`; Text GDC VSYNC wait (port `0x60` bit 5, bounded loop); 1-line `Up`/`Down` shifts body rows `1..21` in place and redraws only the newly revealed row.
- Fast back-scroll: 256-row ring history cache (`ViewerHist`) for O(1) instant backward scrolling; 512-byte buffered forward scan fallback in `viewer_previous()`.
- Paging: `Space`/`Enter`/`PageDown` (PC-98 `ROLL UP`, scan `0x36`) and `B`/`PageUp` (PC-98 `ROLL DOWN`, scan `0x37`).
- Search: `/` ASCII case-insensitive search, `N` next match, `P` previous match (`viewer_search_prev()`). Matched bytes are highlighted in yellow reverse (`0xC5`) via `viewer_row_hl()`.

## Results
- C89 unit test (`tests/test_viewer.c`, `-Wall -Wextra -Werror -pedantic`): passed (empty file, 78-cell wrap, Shift-JIS, trailing clear, row shift, `ViewerHist` wrap/miss, 512B buffered `viewer_previous()`, match highlight, and `viewer_search_prev()`).
- FreeDOS + Unicorn (`tests/run_freedos_viewer.py`): passed prior to differential scroll/highlight updates.
- Unverified: MS-DOS 6.20, physical PC-98 hardware, Japanese search, and GDC `SCROLL`/`SAD` hardware split-region scrolling.

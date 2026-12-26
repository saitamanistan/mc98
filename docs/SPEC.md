# MC98 Specification

## Overview
MC98 is a lightweight dual-pane file manager for NEC PC-98 running FreeDOS(98) or MS-DOS. It uses DOS file APIs, direct PC-98 text VRAM (`A000:0000` / `A200:0000`), PC-98 CRT/keyboard BIOS (`INT 18h`), and Open Watcom DOS small model (`-bt=dos -ms -k16384`).

## Display Modes & Layout
- **Dual-pane mode** (default): left and right 40-column panes with rounded ANK borders, active path header, `Name` / `Size` columns, and vertical column divider.
- **Single-pane mode**: 80-column pane showing `Name`, `Size`, `Date`, `Time`, and `Attributes` (`R`/`H`/`S`/`A`).
- Toggle via `F9` → `Options` → `Single / two panels`. Switch active pane with `Tab`.
- Row `0`: menu bar (`Left`, `File`, `Command`, `Options`, `Right`).
- Row `22`: status line. Row `23`: contextual key hints or listing truncation warning. Row `24`: Shift-aware function key bar.

## Color Palette (Cyan/Blue Base + Focused Yellow Accents)
- Large UI surfaces use cyan (`0xA1`/`0xA5`), blue (`0x21`/`0x25`), and white (`0xE1`/`0xE5`).
- Yellow (`0xC1`/`0xC5`) is reserved for purposeful highlights and attention points:
  - Selected panel row & function bar: default cyan reverse (`0xA5`), toggled to blue reverse (`0x25`) with `T`.
  - Active pane frame, path, and column headers: cyan (`0xA1`). Inactive pane frame, path, and dividers: blue (`0x21`).
  - Marked (`*`) entries: yellow (`0xC1`).
  - Active menu bar title and selected dropdown item: yellow reverse (`0xC5`).
  - Viewer search match highlight: yellow reverse (`0xC5`).
  - Status line (row 22): cyan (`0xA1`) normally; yellow (`0xC1`) for warnings, errors, and confirmation prompts.
  - Hint bar (row 23): white (`0xE1`) normally; yellow (`0xC1`) when listing limit is exceeded.

## Cursor Control
- Hardware text cursor is hidden via `INT 18h AH=12h` on startup and during normal panels, menus, and viewer reading.
- During text input prompts (destination, path, rename, mkdir, archive name, viewer search), the cursor moves to the exact input cell (`INT 18h AH=13h`, `DX = (y * 80 + x) * 2`) and is shown (`AH=11h`), then hidden again on return.
- The cursor is restored before invoking external programs and when exiting MC98.

## Key Bindings
- Navigation: `Up`/`Down` or `J`/`K`, `PageUp`/`PageDown` (PC-98 `ROLL DOWN` `0x37` / `ROLL UP` `0x36`), `Shift+F1`–`F4` (top/end/page), `Tab` (switch pane), `Enter` (open directory or view file).
- Function keys: `F1` Help, `F2` Refresh & rescan tools, `F3` View, `F4` Edit, `F5` Copy, `F6` Move, `F7` Make directory, `F8` Delete, `F9` Menu bar, `F10` / `Q` / `ESC` Exit confirmation.
- Direct keys: `G` Path prompt, `V` Drive list, `U` / `Backspace` Parent directory, `E` Rename, `S` Sort popup, `T` Toggle cyan/blue highlight, `Space` Mark entry and advance cursor down 1 row.
- `Shift+F5`: Viewer. `Shift+F6`–`F9`: External archive extract / pack / editor / archive list (shown when detected).

## Menu Bar (`F9`)
- Groups: `Left`, `File`, `Command`, `Options`, `Right`.
- Rendered with a cyan ANK border directly beneath row 0, left/right padding, yellow-reverse active title and selected item.
- `Left`/`Right` switches group, `Up`/`Down` selects item, `Enter` executes, `ESC` cancels.

## File & Directory Operations
- **Recursive copy / move / delete**: confirmed before execution, depth limit `16`, rejects overwriting existing destinations and self/descendant targets.
- **Rename (`E`)**: in-place ASCII 8.3 rename with validation and destination collision check.
- **Detailed errors**: reports staged copy failure (open/create/read/write/close/memory), DOS error reason, and whether partial target files were removed or may remain. Does not guarantee timestamp/attribute preservation.
- **Multi-selection & batch**: `Space` marks entries (excluding `..`) and advances 1 row. Disabled if the active pane listing is truncated. When all batch items succeed, returns immediately to the pane with a status count; when any item fails, displays a bordered popup summary.
- **Dialogs**: destination input, confirmation, and batch failure results render as bordered popups over the MC98 panes without clearing the full screen.

## Drive Selection & Critical Error Handling
- `V` lists logical DOS drive candidates via IOCTL `4408h`, omitting invalid drives (`0x0F`) and marking uncertain candidates with `?`.
- Registers a DOS `INT 24h` critical error handler (`_harderr`) at startup returning `_HARDERR_FAIL`, preventing DOS Abort/Retry/Fail prompts from terminating MC98. Failures report concise messages (e.g. `Drive B: Drive not ready`, `Drive A: Write protected`) and preserve the original pane state.

## Directory Listing & Sorting
- Maximum `300` entries per pane (including `..`). Exceeding the limit displays a warning and disables batch operations on that pane.
- DOS 8.3 Shift-JIS filenames are rendered in PC-98 double-width cells while keeping raw DOS byte sequences for file operations.
- `S` (or `Options` → `Sort order`) opens a bordered popup with `Name`, `Size`, and `Date` (ascending/descending). Current mode is marked with `*`. `..` and directories always precede regular files.

## Built-in Text Viewer
- Opens on `Enter` for regular files, `F3`, or `Shift+F5` (read-only).
- Wraps at `78` display cells and renders Shift-JIS double-byte characters.
- Flicker-free rendering: no full-screen blanking; each row clears trailing columns to column 80; waits for Text GDC VSYNC (port `0x60` bit 5, bounded loop); 1-line `Up`/`Down` shifts body rows `1..21` in place and redraws only the newly revealed row.
- Back-scroll cache: 256-row ring history (`ViewerHist`) for O(1) instant backward scrolling; falls back to a 512-byte buffered forward scan on cache miss.
- Keys: `Up`/`Down` (`J`/`K`) line scroll, `Space`/`Enter`/`PageDown` page forward, `B`/`PageUp` page back, `/` ASCII case-insensitive search, `N` next match, `P` previous match, `Q`/`ESC` close.
- Search matches are highlighted in yellow reverse (`0xC5`).

## External Tools & Configuration (`MC98.INI`)
- Archives: `.LZH`/`.LHA` via `LHA.EXE`/`LHA.COM` and `.RAR` via `RAR.EXE`/`RAR.COM`. External tools are not bundled. Note that `LHA 2.55e` may return exit code `0` with `no file` on malformed archives.
- Editor: `MC98_EDITOR` env var takes precedence; otherwise uses `EDITOR` from `MC98.INI` or detects `VZ.EXE`/`VZ.COM`.
- `MC98.INI` is loaded from the executable directory (`argv[0]`) on startup. If absent on startup, creation of the commented default template is deferred until MC98 exits (write failures on protected media are silently ignored).
  - Supported keys (case-insensitive, `;`/`#` comments, unknown keys ignored): `COLOR=CYAN|BLUE`, `MODE=DUAL|SINGLE`, `SORT=NAME|SIZE|DATE`, `ORDER=ASC|DESC`, `EDITOR=<path>`, `LHA=<path>`, `RAR=<path>`.
- Startup performance: `getcwd()` and initial directory `load()` execute once (copying panel 0 to panel 1). `tools_refresh()` checks configured paths containing `\`, `/`, or `:` directly without scanning `PATH`, and walks the current directory and unique `PATH` entries once for remaining unresolved tools.

## Bootable Test FDI Build
- `make-fdi.py <files> <output.fdi> <clean_bios> [--boot-image <img>] [--autoexec]` builds either a data-only 2HD FAT12 FDI (default) or a bootable FreeDOS(98) FDI reusing `pc98-clean-bios` `dos_test_harness.build_disk()`.
- With `--autoexec`, writes `@ECHO OFF\r\nMC98.EXE\r\n\x1a` to `AUTOEXEC.BAT`.
- `build-fdi.ps1` defaults to `<CleanBios>\tests\freedos-boot\freedos98-min.img` with auto-launch (`-NoAutoExec` disables it). Generated images are never committed.

## Exit & Help
- `F1` displays the help screen.
- `F10`, `Q`, or `ESC` on the main screen prompts `Exit MC98? Y/N`. Startup working directory, text VRAM/attributes, and text cursor visibility are restored on exit.

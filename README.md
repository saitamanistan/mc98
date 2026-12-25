# MC98

A lightweight dual-pane file manager for NEC PC-98 running FreeDOS(98) or MS-DOS.

## Features
- **Dual / single pane views** (`F9` → `Options` → `Single / two panels`, `Tab` to switch active pane)
- **Bordered MC-style menu bar** (`F9`: `Left`, `File`, `Command`, `Options`, `Right`)
- **File & directory operations**: recursive copy/move/delete with confirmation, overwrite protection, self/descendant rejection, 16-level depth limit, and in-place ASCII 8.3 rename (`E`)
- **Multi-selection & batch operations**: mark with `Space` (auto-advances cursor), batch `Copy` (`F5`/`C`), `Move` (`F6`/`M`), `Delete` (`F8`/`D`); returns straight to the pane when all succeed, or shows a bordered summary popup if any item fails
- **Drive & path navigation**: logical DOS drive picker (`V`, IOCTL `4408h`), full path / drive-letter prompt (`G`), parent directory (`..`, `U`, `Backspace`)
- **INT 24h critical error handling**: prevents DOS Abort/Retry/Fail prompts from terminating MC98 on empty drives or write-protected media
- **Sorting**: popup selector (`S`) for `Name`, `Size`, and `Date` (ascending/descending), per pane, keeping `..` and directories ahead of files
- **Listing**: up to 300 entries per pane with truncation warning (batch ops disabled when truncated); Shift-JIS 8.3 filenames rendered in PC-98 double-width cells
- **Built-in text viewer** (`Enter` on regular files, `F3`, `Shift+F5`): Shift-JIS rendering, 78-cell wrapping, flicker-free VSYNC-synced differential scroll, 256-row back-scroll history cache, `PageUp`/`PageDown` (PC-98 `ROLL DOWN`/`ROLL UP`), case-insensitive ASCII search (`/`) with yellow-reverse match highlight, `N` next match, `P` previous match
- **External tools**: optional `LHA.EXE`/`LHA.COM` (`.LZH`/`.LHA`) and `RAR.EXE`/`RAR.COM` (`.RAR`) integration, plus configurable editor via `MC98_EDITOR` env var or `MC98.INI` (`VZ.EXE`/`VZ.COM` fallback)
- **Configuration (`MC98.INI`)**: loaded from the same directory as `MC98.EXE`; auto-generates a commented template on first run if writable (`COLOR`, `MODE`, `SORT`, `ORDER`, `EDITOR`, `LHA`, `RAR`)
- **PC-98 UI polish**: cyan/blue palette with purposeful yellow accents (active menu header/item, marked entries, search hits, warnings/errors/prompts), hardware text cursor visibility control (`INT 18h`), screen save/restore on exit, and `F10` / `Q` / `ESC` exit confirmation

## Build
Build with Open Watcom (DOS small model, 16 KB stack):

```powershell
.\build.ps1 -Watcom C:\path\to\watcom
```

On Linux with Open Watcom v2:

```sh
export WATCOM=/path/to/watcom
export PATH="$WATCOM/binl64:$WATCOM/binl:$PATH"
export INCLUDE="$WATCOM/h"
wcl -q -bt=dos -ms -k16384 -fe=MC98.EXE src/mc98.c
```

## Build Test / Release FDI
- **Data-only FDI** (no FreeDOS kernel; safe for public releases):
  ```sh
  python3 make-fdi.py dist/files dist/MC98.fdi vendor/pc98-clean-bios
  ```
- **Bootable FreeDOS(98) test FDI** (local testing only; auto-launches `MC98.EXE`):
  ```powershell
  .\build-fdi.ps1 -Watcom C:\path\to\watcom -CleanBios C:\path\to\pc98-clean-bios
  ```

## Automated Releases
Pushing a `v*` tag triggers [`.github/workflows/release.yml`](.github/workflows/release.yml) to run unit tests, build `MC98.EXE`, create a data-only `MC98.fdi`, and publish a GitHub Release. See [`docs/RELEASE.md`](docs/RELEASE.md).

## Tests
Run host C89 and Python unit tests:

```sh
for t in tests/test_*.c; do
  name=$(basename "$t" .c)
  gcc -std=c89 -Wall -Wextra -Isrc "$t" -o "/tmp/$name" && "/tmp/$name"
done
python3 -m unittest discover -s tests -p 'test_*.py' -v
```

Run the headless FreeDOS(98) + Unicorn integration runner:

```sh
python3 tests/run_freedos.py --clean-bios /path/to/pc98-clean-bios --image /path/to/freedos98-min.img --exe MC98.EXE
```

## Known Limitations
- Japanese filename input, long filenames (LFN), and Japanese collation order are not supported.
- Real DOS `RAR` integration has only been checked against a mock executable.
- `LHA 2.55e` may display `no file` and exit with code `0` for malformed archives; external return codes do not guarantee archive integrity.
- Real PC-98 hardware and MS-DOS 6.20 verification remain incomplete for the latest changes.

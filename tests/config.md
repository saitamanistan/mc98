# SPEC / TEST: Configuration File (`MC98.INI`)

## Specification
- Loaded from the executable directory (`argv[0]`) on startup. If missing on startup, creation of the commented default template is deferred until MC98 exits (write failures on protected media are silently ignored). An existing `MC98.INI` is never overwritten on exit.
- Supported keys (case-insensitive, `;`/`#` comments, whitespace/CRLF trimmed, unknown keys ignored):
  - `COLOR=CYAN|BLUE`
  - `MODE=DUAL|SINGLE`
  - `SORT=NAME|SIZE|DATE`
  - `ORDER=ASC|DESC`
  - `EDITOR=<path>` (`MC98_EDITOR` env var takes precedence)
  - `LHA=<path>` / `RAR=<path>`

## Test Cases
| Category | Case | Expected Result |
| --- | --- | --- |
| Normal | All keys in standard format | All fields populated as expected |
| Normal | Mixed case, whitespace, CRLF | Properly trimmed and parsed |
| Normal | Comments, blank lines, unknown keys | Ignored without altering existing values |
| Normal | `SORT` and `ORDER` combinations | Maps to `sort_mode` 0..5 |
| Normal | Template creation & reload | Writes valid defaults that reload cleanly |
| Normal | Deferred exit write policy (`config_should_write_on_exit`) | Returns `1` only when path is valid and INI was not loaded on startup; `0` when loaded or path unavailable |
| Error | Missing file | Returns `0`, keeps defaults |
| Error | Malformed line or invalid enum | Keeps existing values |
| Boundary | Overlong value (200 bytes) | Safely truncated within 128-byte buffer |
| Boundary | `config_ini_path()` with/without separators or `NULL` | Produces expected `MC98.INI` path |

## Results
- C89 unit test (`tests/test_config.c`, Open Watcom `wcl386 -bt=nt`): passed (`config INI tests passed`, 2026-12-26).
- DOS build (`develop-build/build.ps1`, Open Watcom `wcl -bt=dos -ms -k16384`): succeeded (2026-12-26).
- Unverified: live FreeDOS/MS-DOS deferred exit write test (including write-protected media).

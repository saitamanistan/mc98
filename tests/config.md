# SPEC / TEST: Configuration File (`MC98.INI`)

## Specification
- Loaded from the executable directory (`argv[0]`). If missing, a commented default template is created automatically (write failures on protected media are silently ignored).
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
| Error | Missing file | Returns `0`, keeps defaults |
| Error | Malformed line or invalid enum | Keeps existing values |
| Boundary | Overlong value (200 bytes) | Safely truncated within 128-byte buffer |
| Boundary | `config_ini_path()` with/without separators or `NULL` | Produces expected `MC98.INI` path |

## Results
- C89 unit test (`tests/test_config.c`, `-Wall -Wextra -Werror -pedantic`): passed.
- Unverified: live FreeDOS/MS-DOS write-protected media template test.

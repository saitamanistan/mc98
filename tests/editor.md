# SPEC / TEST: External Editor Configuration (Issue #8)

## Specification
- `MC98_EDITOR` env var takes precedence over `MC98.INI` `EDITOR=` and default `VZ.EXE`/`VZ.COM` detection.
- Missing configured editor reports an explicit error without silently switching editors.
- Restores cursor visibility for the editor and reloads both panes upon return.

## Test Cases
- Normal: env var set, unset fallback to VZ, missing tool message.
- Error: empty or overlong configured path handled safely.

## Results
- C89 unit test (`tests/test_editor.c`): passed.
- FreeDOS + Unicorn (`tests/run_freedos_editor.py`): passed.
- Unverified: interactive edit/save/return cycle with real `VZ` on MS-DOS 6.20.

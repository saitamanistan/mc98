# SPEC / TEST: External Editor Configuration (Issue #8)

## Specification
- `MC98_EDITOR` env var takes precedence over `MC98.INI` `EDITOR=` and default `VZ.EXE`/`VZ.COM` detection.
- Missing configured editor reports an explicit error without silently switching editors.
- Restores cursor visibility for the editor and reloads both panes upon return.
- Tool lookup helper (`tool_has_separator`, `tool_path_join`, `tool_next_path_dir`): explicit paths containing `\`, `/`, or `:` are checked directly without scanning `PATH`; `PATH` entries are iterated cleanly skipping empty entries and handling trailing separators.

## Test Cases
- Normal: env var set, unset fallback to VZ, missing tool message.
- Normal: `tool_has_separator` detects `\`, `/`, `:`; `tool_path_join` joins with/without trailing separator; `tool_next_path_dir` iterates semicolon-separated `PATH`.
- Error: empty or overlong configured path handled safely.
- Boundary: empty `PATH`, consecutive `;`, trailing `;`, buffer too small in `tool_path_join` / `tool_next_path_dir`, `NULL` inputs.

## Results
- C89 unit test (`tests/test_editor.c`, Open Watcom `wcl386 -bt=nt`): passed (`editor configuration tests passed`, 2026-12-26).
- DOS build (`develop-build/build.ps1`, Open Watcom `wcl -bt=dos -ms -k16384`): succeeded (2026-12-26).
- FreeDOS + Unicorn (`tests/run_freedos_editor.py`): previously passed; not re-run in this session.
- Unverified: live FreeDOS/MS-DOS single-pass `PATH` scan timing and interactive edit/save/return cycle with real `VZ`.

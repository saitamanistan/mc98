# SPEC / TEST: Drive and Path Input (Issue #1)

## Specification
- `G` prompts for a full DOS path or a drive letter (`C` or `C:`), which normalizes to `C:\`.
- Invalid paths or inaccessible drives preserve the active pane state.

## Test Cases
- Normal: `c`, `C:`, `C:\DIR` normalize as expected.
- Error: empty input, invalid characters, overly long path rejected.

## Results
- C89 unit test (`tests/test_path_input.c`): passed.
- Unverified: MS-DOS 6.20 and physical hardware.

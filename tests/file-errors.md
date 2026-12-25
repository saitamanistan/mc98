# SPEC / TEST: File Operation Error Reporting (Issue #3)

## Specification
- Reports staged copy failure (`source open`, `target create`, `read`, `write`, `close`, `memory`), DOS runtime error reason, and whether a partial target file was removed or may remain.
- Existing targets are never overwritten; failed moves never delete the source.

## Test Cases
- Normal: successful copy preserves contents.
- Error: existing target rejected, read-only delete rejected, disk-full removes partial target and keeps source intact, allocation failure reported.

## Results
- C89 unit test (`tests/test_file_copy.c`): passed.
- FreeDOS + Unicorn (`tests/run_freedos_file_errors.py`): passed.
- Unverified: MS-DOS 6.20 and physical media critical errors.

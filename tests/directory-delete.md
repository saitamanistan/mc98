# SPEC / TEST: Recursive Directory Deletion (Issue #2)

## Specification
- Confirmed recursive deletion of empty and nested directories with `Y`/`N` (or `ESC` to cancel).
- Reports partial-deletion possibility on failure.

## Test Cases
- Normal: empty directory, nested directory with files, unrelated files preserved.
- Error/Boundary: user cancel leaves all files intact; depth limit enforced.

## Results
- C89 unit test (`tests/test_directory_delete.c`): passed.
- FreeDOS + Unicorn (`tests/run_freedos_delete.py`): passed.
- Unverified: MS-DOS 6.20 and real-hardware read-only attribute error cases.

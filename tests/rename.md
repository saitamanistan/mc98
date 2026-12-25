# SPEC / TEST: In-Place Rename (Issue #3)

## Specification
- `E` renames the selected file or directory within the same directory to a valid ASCII 8.3 name.
- Rejects `..`, invalid names, same name, and existing destinations (with `Y`/`N` confirmation).

## Results
- C89 unit test (`tests/test_rename.c`): passed.
- FreeDOS + Unicorn (`tests/run_freedos_rename.py`): passed.
- Unverified: MS-DOS 6.20 and Japanese filename rename.

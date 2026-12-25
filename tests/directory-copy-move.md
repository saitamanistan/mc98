# SPEC / TEST: Recursive Directory Copy and Move (Issue #2)

## Specification
- Confirmed recursive copy and move for empty, nested, and multi-file directories.
- Depth limit: `16` levels. Rejects overwriting existing destinations and self/descendant targets.
- Move deletes the source tree only after the copy succeeds.

## Test Cases
- Normal: empty directory, nested directories, multiple files.
- Error/Boundary: user cancel, existing destination, self/descendant destination, 16-level success vs 17-level refusal leaving source intact.

## Results
- C89 unit test (`tests/test_directory_copy.c`): passed.
- FreeDOS + Unicorn (`tests/run_freedos_copy_move.py`): passed.
- Unverified: MS-DOS 6.20 and live DOS disk-full/access-denied injection.

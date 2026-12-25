# SPEC / TEST: Headless FreeDOS Unicorn Runner

## Specification
- `tests/run_freedos.py` clones a user-supplied FreeDOS(98) 2HD boot image via `pc98-clean-bios` `dos_test_harness.py`, injects `MC98.EXE` and `SAMPLE.TXT`, launches MC98, creates a directory, and exits back to `A:\>`.
- Never modifies the caller-supplied base image.

## Results
- Python unit test (`tests/test_freedos_runner.py`): passed.
- Unverified: MS-DOS 6.20 and real PC-98 hardware.

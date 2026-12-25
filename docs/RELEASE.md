# MC98 Release Guide

## Automated Releases (GitHub Actions)
Pushing a `v*` tag (for example, `v0.1.0`) triggers `.github/workflows/release.yml` to:

1. Check out the repository including the `vendor/pc98-clean-bios` submodule.
2. Run all C89 unit tests (`tests/test_*.c`, `gcc -std=c89 -Wall -Wextra`) and Python unit tests.
3. Install Open Watcom v2 (Linux x64) and build `MC98.EXE`.
4. Run `make-fdi.py` to generate and verify a data-only 2HD FAT12 FDI (`dist/MC98.fdi`, without a FreeDOS kernel).
5. Publish a GitHub Release attaching `MC98.EXE`, `MC98.fdi`, and `README.md`.

## Licensing Notes
- The released `MC98.fdi` is a **data-only** disk image and does not include FreeDOS(98) kernel or FreeCOM binaries.
- Bootable FreeDOS(98) test images (`mc98-test.fdi`) should only be generated locally via `build-fdi.ps1` / `make-fdi.py --boot-image ...` and must not be committed to Git or attached to releases.

## Verification Checklist
| Category | Check | Expected Result |
| --- | --- | --- |
| Normal | Workflow YAML syntax and permissions | Valid YAML, `permissions: contents: write` |
| Normal | Local data-only `MC98.fdi` build | Size `0x1000 + 1261568` bytes, `MC98.EXE` verified byte-for-byte |
| Boundary | Non-`v*` tag or regular push | Release publish step does not run |

# Bootable Test FDI Build Spec and Test Cases

## Specification
- `make-fdi.py <files_dir> <output.fdi> <clean_bios_dir> [--boot-image <img_path>] [--autoexec]`
- Without `--boot-image`, creates a data-only 2HD FAT12 FDI (safe for public releases).
- With `--boot-image`, reuses `pc98-clean-bios/tests/freedos-boot/dos_test_harness.py` `build_disk()` to pack 8.3 files into a bootable FreeDOS(98) 2HD image with a `0x1000`-byte FDI header.
- With `--autoexec`, writes `@ECHO OFF\r\nMC98.EXE\r\n\x1a` to `AUTOEXEC.BAT`.
- `build-fdi.ps1` defaults to `<CleanBios>\tests\freedos-boot\freedos98-min.img` with auto-launch (`-NoAutoExec` disables it).
- Generated images are excluded from Git.

## Test Cases
| Category | Case | Expected Result |
| --- | --- | --- |
| Normal | Minimal 2HD FreeDOS image + `MC98.EXE` + `--autoexec` | Size `0x1000 + 1261568` bytes, valid FDI header, `KERNEL.SYS` first, `MC98.EXE` matches, `AUTOEXEC.BAT` launches `MC98.EXE` |
| Normal | `--boot-image` without `--autoexec` | `AUTOEXEC.BAT` does not contain `MC98.EXE` |
| Error | Missing `--boot-image` | Raises `FileNotFoundError` |
| Error | Invalid boot image geometry | Raises `ValueError` |
| Boundary | Files exceed floppy capacity | Raises `ValueError` |

## Results
- `tests/test_make_fdi.py` (with `PC98_CLEAN_BIOS` set): all 5 tests passed.
- Local bootable `mc98-test.fdi` (1,265,664 bytes) built and verified byte-for-byte.
- Unverified: cold boot on physical PC-98 hardware.

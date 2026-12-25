#!/usr/bin/env python3
"""Exercise MC98 on the pc98-clean-bios FreeDOS test harness."""
import argparse
import importlib.util
from pathlib import Path
import sys
import time


def run_scenario(session):
    session.wait('A:\\>')
    print('PASS FreeDOS prompt', flush=True)
    session.command('MC98')
    session.wait('PC-9800 FILE MANAGER')
    session.wait('SAMPLE.TXT')
    print('PASS MC98 launch and directory listing', flush=True)
    session.command('NTESTDIR')
    session.wait('Directory created')
    session.wait('TESTDIR')
    print('PASS create directory', flush=True)
    session.command('Q')
    session.wait(('A:\\>', 'Exit MC98? Y/N'))
    if 'Exit MC98? Y/N' in session.screen():
        session.command('Y')
        session.wait('A:\\>')
    print('PASS exit to DOS', flush=True)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--clean-bios', type=Path, default=Path('vendor/pc98-clean-bios'))
    ap.add_argument('--image', type=Path, required=True, help='FreeDOS(98) raw 2HD boot image')
    ap.add_argument('--exe', type=Path, default=Path('MC98.EXE'))
    ap.add_argument('--banks', type=Path, help='BIOS banks (default: dependency/dist/banks)')
    ap.add_argument('--slice', type=int, default=250000)
    args = ap.parse_args(argv)
    path = args.clean_bios / 'tests/freedos-boot/dos_test_harness.py'
    spec = importlib.util.spec_from_file_location('pc98_dos_test_harness', path)
    if spec is None or spec.loader is None:
        raise ImportError('cannot load pc98-clean-bios test harness: ' + str(path))
    harness = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(harness)
    started = time.monotonic()
    files = {'MC98.EXE': args.exe.read_bytes(), 'SAMPLE.TXT': b'MC98 TEST DATA\r\n'}
    with harness.DosSession(args.banks or args.clean_bios / 'dist/banks', args.image,
                            files, slice_instructions=args.slice) as session:
        run_scenario(session)
    print('Completed in {:.2f}s'.format(time.monotonic() - started))
    return 0


if __name__ == '__main__':
    try:
        sys.exit(main())
    except (OSError, ValueError, RuntimeError, ImportError) as exc:
        print('FAIL:', exc, file=sys.stderr)
        sys.exit(1)

#!/usr/bin/env python3
"""Exercise rename on a private FreeDOS test disk."""
import argparse
import importlib.util
from pathlib import Path
import sys
from run_freedos_copy_move import expect_marker, has_line, select_keys


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--clean-bios', required=True, type=Path)
    parser.add_argument('--image', required=True, type=Path)
    parser.add_argument('--banks', required=True, type=Path)
    parser.add_argument('--exe', default='MC98.EXE', type=Path)
    args = parser.parse_args()
    spec = importlib.util.spec_from_file_location('dos_test_harness', args.clean_bios / 'tests/freedos-boot/dos_test_harness.py')
    harness = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(harness)
    with harness.DosSession(args.banks, args.image, {'MC98.EXE': args.exe.read_bytes(), 'SAMPLE.TXT': b'hello\r\n'}) as dos:
        dos.wait('A:\\>')
        dos.command('MC98')
        dos.wait('PC-9800 FILE MANAGER')
        dos.command(select_keys(dos, 'SAMPLE.TXT') + 'eRENAMED.TXT')
        dos.command('yqy')
        dos.wait('A:\\>')
        expect_marker(dos, 'IF EXIST RENAMED.TXT ECHO RENAME_OK', 'RENAME_OK')
        expect_marker(dos, 'IF NOT EXIST SAMPLE.TXT ECHO OLD_GONE', 'OLD_GONE')
        dos.command('TYPE RENAMED.TXT')
        if not has_line(dos.screen(), 'hello'):
            raise AssertionError('renamed content changed')
        dos.command('ECHO other > OTHER.TXT')
        dos.command('MC98')
        dos.wait('PC-9800 FILE MANAGER')
        dos.command(select_keys(dos, 'RENAMED.TXT') + 'eOTHER.TXT')
        dos.command('yqy')
        dos.wait('A:\\>')
        dos.command('TYPE OTHER.TXT')
        if not has_line(dos.screen(), 'other'):
            raise AssertionError('collision overwrote existing file')
        expect_marker(dos, 'IF EXIST RENAMED.TXT ECHO SOURCE_SAFE', 'SOURCE_SAFE')
        dos.command('MD OLD')
        dos.command('MC98')
        dos.wait('PC-9800 FILE MANAGER')
        dos.command(select_keys(dos, 'OLD') + 'eNEW')
        dos.command('yqy')
        dos.wait('A:\\>')
        dos.command('CD NEW')
        if 'A:\\NEW>' not in dos.screen():
            raise AssertionError('directory rename failed')
        print('PASS file and directory rename, collision, and content preservation')


if __name__ == '__main__':
    try:
        main()
    except (AssertionError, OSError, ValueError, RuntimeError, ImportError) as exc:
        print('FAIL:', exc, file=sys.stderr)
        sys.exit(1)

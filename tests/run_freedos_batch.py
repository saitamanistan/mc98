#!/usr/bin/env python3
"""Exercise batch operations using an isolated FreeDOS disk."""
import argparse
import importlib.util
from pathlib import Path
import sys
from run_freedos_copy_move import expect_marker, has_line, select_keys


def mark_two(dos):
    a = len(select_keys(dos, 'A.TXT'))
    b = len(select_keys(dos, 'B.TXT'))
    if b <= a:
        raise AssertionError('unexpected fixture order')
    return 'j' * a + ' ' + 'j' * (b - a) + ' '


def results(dos, ok, failed):
    dos.wait('Batch results: {} succeeded, {} failed'.format(ok, failed))
    screen = dos.screen()
    for name, expected in (('A.TXT', 'OK'), ('B.TXT', 'FAILED' if failed else 'OK')):
        if not any(name in screen[i:i+80] and expected in screen[i:i+80] for i in range(0, len(screen), 80)):
            raise AssertionError('missing individual result for ' + name)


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
    files = {'MC98.EXE': args.exe.read_bytes(), 'A.TXT': b'alpha\r\n', 'B.TXT': b'beta\r\n', 'KEEP.TXT': b'keep\r\n'}
    with harness.DosSession(args.banks, args.image, files) as dos:
        dos.wait('A:\\>')
        dos.command('MD DEST')
        dos.command('ECHO existing > DEST\\B.TXT')
        dos.command('MC98')
        dos.wait('PC-9800 FILE MANAGER')
        dos.command(mark_two(dos) + 'cDEST')
        dos.command('nqy')
        dos.wait('A:\\>')
        expect_marker(dos, 'IF NOT EXIST DEST\\A.TXT ECHO CANCEL_OK', 'CANCEL_OK')
        dos.command('MC98')
        dos.wait('PC-9800 FILE MANAGER')
        dos.command(mark_two(dos) + 'cDEST')
        dos.command('y')
        results(dos, 1, 1)
        dos.command('qqy')
        dos.wait('A:\\>')
        dos.command('TYPE DEST\\A.TXT')
        if not has_line(dos.screen(), 'alpha'):
            raise AssertionError('marked file was not copied')
        dos.command('TYPE DEST\\B.TXT')
        if not has_line(dos.screen(), 'existing'):
            raise AssertionError('collision overwrote destination')
        expect_marker(dos, 'IF EXIST KEEP.TXT ECHO KEEP_OK', 'KEEP_OK')
        print('PASS batch cancel, copy, individual results, collision and unmarked file')
    with harness.DosSession(args.banks, args.image, files) as dos:
        dos.wait('A:\\>')
        dos.command('MC98')
        dos.wait('PC-9800 FILE MANAGER')
        dos.command(mark_two(dos) + 'sdy')
        results(dos, 2, 0)
        dos.command('qqy')
        dos.wait('A:\\>')
        expect_marker(dos, 'IF NOT EXIST A.TXT ECHO DELETED_A', 'DELETED_A')
        expect_marker(dos, 'IF NOT EXIST B.TXT ECHO DELETED_B', 'DELETED_B')
        expect_marker(dos, 'IF EXIST KEEP.TXT ECHO KEEP_SAFE', 'KEEP_SAFE')
        print('PASS marks survive sorting; batch delete preserves unmarked file')

    with harness.DosSession(args.banks, args.image, files) as dos:
        dos.wait('A:\\>')
        dos.command('MD DEST')
        dos.command('ECHO existing > DEST\\B.TXT')
        dos.command('MC98')
        dos.wait('PC-9800 FILE MANAGER')
        dos.command(mark_two(dos) + 'mDEST')
        dos.command('y')
        results(dos, 1, 1)
        dos.command('qqy')
        dos.wait('A:\\>')
        expect_marker(dos, 'IF NOT EXIST A.TXT ECHO MOVED_A', 'MOVED_A')
        expect_marker(dos, 'IF EXIST B.TXT ECHO SOURCE_B_SAFE', 'SOURCE_B_SAFE')
        dos.command('TYPE DEST\\A.TXT')
        if not has_line(dos.screen(), 'alpha'):
            raise AssertionError('moved file content changed')
        dos.command('TYPE DEST\\B.TXT')
        if not has_line(dos.screen(), 'existing'):
            raise AssertionError('move collision overwrote destination')
        print('PASS mixed batch move keeps the failed source and existing destination')
    with harness.DosSession(args.banks, args.image, files) as dos:
        dos.wait('A:\\>')
        dos.command('MC98')
        dos.wait('PC-9800 FILE MANAGER')
        a = len(select_keys(dos, 'A.TXT'))
        b = len(select_keys(dos, 'B.TXT'))
        dos.command('j' * a + ' ' + '\t' + 'j' * b + ' ' + '\t' + 'dy')
        dos.wait('Batch results: 1 succeeded, 0 failed')
        if 'A.TXT' not in dos.screen() or 'B.TXT' in dos.screen():
            raise AssertionError('other panel mark affected operation')
        dos.command('qqy')
        dos.wait('A:\\>')
        expect_marker(dos, 'IF NOT EXIST A.TXT ECHO LEFT_DELETED', 'LEFT_DELETED')
        expect_marker(dos, 'IF EXIST B.TXT ECHO RIGHT_SAFE', 'RIGHT_SAFE')
        print('PASS separate panel marks')

    with harness.DosSession(args.banks, args.image, files) as dos:
        dos.wait('A:\\>')
        for command in ('MD DIRA', 'MD DIRA\\SUB', 'COPY A.TXT DIRA\\SUB\\A.TXT', 'MD DIRB', 'MD DEST'):
            dos.command(command)
        dos.command('MC98')
        dos.wait('PC-9800 FILE MANAGER')
        a = len(select_keys(dos, 'DIRA'))
        b = len(select_keys(dos, 'DIRB'))
        dos.command('j' * a + ' ' + 'j' * (b - a) + ' cDEST')
        dos.command('y')
        dos.wait('Batch results: 2 succeeded, 0 failed')
        if 'DIRA' not in dos.screen() or 'DIRB' not in dos.screen():
            raise AssertionError('missing directory results')
        dos.command('qqy')
        dos.wait('A:\\>')
        expect_marker(dos, 'IF EXIST DEST\\DIRA\\SUB\\A.TXT ECHO DIR_COPY', 'DIR_COPY')
        dos.command('CD DEST\\DIRB')
        if 'A:\\DEST\\DIRB>' not in dos.screen():
            raise AssertionError('empty directory not copied')
        dos.command('CD \\')
        dos.command('MC98')
        dos.wait('PC-9800 FILE MANAGER')
        a = len(select_keys(dos, 'DIRA'))
        b = len(select_keys(dos, 'DIRB'))
        dos.command('j' * a + ' ' + 'j' * (b - a) + ' dy')
        dos.wait('Batch results: 2 succeeded, 0 failed')
        dos.command('qqy')
        dos.wait('A:\\>')
        expect_marker(dos, 'IF NOT EXIST DIRA\\SUB\\A.TXT ECHO DIR_DELETED', 'DIR_DELETED')
        expect_marker(dos, 'IF EXIST DEST\\DIRA\\SUB\\A.TXT ECHO COPY_SAFE', 'COPY_SAFE')
        print('PASS batch directory copy and recursive deletion')


if __name__ == '__main__':
    try:
        main()
    except (AssertionError, OSError, ValueError, RuntimeError, ImportError) as exc:
        print('FAIL:', exc, file=sys.stderr)
        sys.exit(1)

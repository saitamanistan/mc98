#!/usr/bin/env python3
"""Test recursive directory copy/move on a private FreeDOS floppy."""
import argparse
import importlib.util
from pathlib import Path
import sys


def has_line(screen, text):
    return any(screen[i:i + 80].strip() == text for i in range(0, len(screen), 80))


def expect_marker(dos, command, marker):
    dos.command(command)
    if not has_line(dos.screen(), marker):
        raise AssertionError('missing {} after {}\n{}'.format(marker, command, dos.screen()))


def open_app(dos):
    dos.command('MC98')
    dos.wait('PC-9800 FILE MANAGER')
    dos.wait('SRC')


def select_keys(dos, name):
    screen = dos.screen()
    for index in range(16):
        row = screen[(5 + index) * 80:(5 + index) * 80 + 40]
        fields = row[1:39].split()
        if fields and fields[0] == name:
            return 'j' * index
    raise AssertionError('entry not visible: ' + name)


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
    files = {'MC98.EXE': args.exe.read_bytes(), 'SAMPLE.TXT': b'hello\r\n'}
    with harness.DosSession(args.banks, args.image, files) as dos:
        dos.wait('A:\\>')
        for cmd in ('MD SRC', 'MD SRC\\SUB', 'MD SRC\\EMPTY', 'COPY SAMPLE.TXT SRC\\SUB\\CHILD.TXT', 'MD DEST', 'MD MOVE'):
            dos.command(cmd)
        deep = 'SRC'
        for _ in range(16):
            deep += '\\D'
            dos.command('MD ' + deep)
        dos.command('COPY SAMPLE.TXT ' + deep + '\\DEEP.TXT')
        expect_marker(dos, 'IF EXIST ' + deep + '\\DEEP.TXT ECHO DEEP_SOURCE', 'DEEP_SOURCE')
        expect_marker(dos, 'IF EXIST SRC\\SUB\\CHILD.TXT ECHO SOURCE_OK', 'SOURCE_OK')
        open_app(dos)
        dos.command(select_keys(dos, 'SRC') + 'cDEST')
        dos.command('nqy')
        dos.wait('A:\\>')
        expect_marker(dos, 'IF NOT EXIST DEST\\SRC\\SUB\\CHILD.TXT ECHO CANCEL_OK', 'CANCEL_OK')
        expect_marker(dos, 'IF EXIST SRC\\SUB\\CHILD.TXT ECHO CANCEL_SOURCE', 'CANCEL_SOURCE')
        open_app(dos)
        dos.command(select_keys(dos, 'SRC') + 'cDEST')
        dos.command('yqy')
        dos.wait('A:\\>')
        expect_marker(dos, 'IF EXIST DEST\\SRC\\SUB\\CHILD.TXT ECHO COPY_OK', 'COPY_OK')
        expect_marker(dos, 'IF EXIST DEST\\' + deep + '\\DEEP.TXT ECHO DEEP_COPY', 'DEEP_COPY')
        dos.command('TYPE DEST\\SRC\\SUB\\CHILD.TXT')
        if not has_line(dos.screen(), 'hello'):
            raise AssertionError('copied contents differ')
        expect_marker(dos, 'IF EXIST SRC\\SUB\\CHILD.TXT ECHO ORIGINAL_OK', 'ORIGINAL_OK')
        dos.command('CD DEST\\SRC\\EMPTY')
        if 'A:\\DEST\\SRC\\EMPTY>' not in dos.screen():
            raise AssertionError('empty directory not copied')
        dos.command('CD \\')
        # Change the source first, so checking the old target detects an overwrite.
        dos.command('ECHO changed > SRC\\SUB\\CHILD.TXT')
        open_app(dos)
        dos.command(select_keys(dos, 'SRC') + 'cDEST')
        dos.command('yqy')
        dos.wait('A:\\>')
        expect_marker(dos, 'IF EXIST DEST\\SRC\\SUB\\CHILD.TXT ECHO COLLISION_OK', 'COLLISION_OK')
        dos.command('TYPE DEST\\SRC\\SUB\\CHILD.TXT')
        if not has_line(dos.screen(), 'hello'):
            raise AssertionError('existing destination was overwritten')
        # The descendant path must be rejected before confirmation.
        open_app(dos)
        dos.command(select_keys(dos, 'SRC') + 'cSRC\\SUB')
        dos.wait('Cannot use source or its descendant as destination')
        dos.command('qy')
        dos.wait('A:\\>')
        # Move the original to a different destination; copy must complete first.
        open_app(dos)
        dos.command(select_keys(dos, 'SRC') + 'mMOVE')
        dos.command('yqy')
        dos.wait('A:\\>')
        expect_marker(dos, 'IF EXIST MOVE\\SRC\\SUB\\CHILD.TXT ECHO MOVE_OK', 'MOVE_OK')
        expect_marker(dos, 'IF EXIST MOVE\\' + deep + '\\DEEP.TXT ECHO DEEP_MOVE', 'DEEP_MOVE')
        expect_marker(dos, 'IF NOT EXIST SRC\\SUB\\CHILD.TXT ECHO SOURCE_GONE', 'SOURCE_GONE')
        dos.command('CD SRC')
        if 'A:\\SRC>' in dos.screen():
            raise AssertionError('source directory remains after move')
        dos.command('TYPE MOVE\\SRC\\SUB\\CHILD.TXT')
        if not has_line(dos.screen(), 'changed'):
            raise AssertionError('moved contents differ')
        dos.command('CD MOVE\\SRC\\EMPTY')
        if 'A:\\MOVE\\SRC\\EMPTY>' not in dos.screen():
            raise AssertionError('empty directory not moved')
        print('PASS nested copy, collision, descendant rejection, and move')
    # A depth beyond the supported limit must fail without deleting the source.
    with harness.DosSession(args.banks, args.image, files) as dos:
        dos.wait('A:\\>')
        dos.command('MD SRC')
        deep = 'SRC'
        for _ in range(17):
            deep += '\\D'
            dos.command('MD ' + deep)
        dos.command('COPY SAMPLE.TXT ' + deep + '\\DEEP.TXT')
        dos.command('MD MOVE')
        expect_marker(dos, 'IF EXIST ' + deep + '\\DEEP.TXT ECHO LIMIT_SOURCE', 'LIMIT_SOURCE')
        open_app(dos)
        dos.command(select_keys(dos, 'SRC') + 'mMOVE')
        dos.command('yqy')
        dos.wait('A:\\>')
        dos.command('CD MOVE\\SRC')
        if 'A:\\MOVE\\SRC>' not in dos.screen():
            raise AssertionError('depth-limit operation did not start copying')
        dos.command('CD \\')
        expect_marker(dos, 'IF EXIST ' + deep + '\\DEEP.TXT ECHO SOURCE_SAFE', 'SOURCE_SAFE')
        dos.command('TYPE ' + deep + '\\DEEP.TXT')
        if not has_line(dos.screen(), 'hello'):
            raise AssertionError('source changed after depth limit failure')
        print('PASS depth-limit failure preserves source')


if __name__ == '__main__':
    try:
        main()
    except (AssertionError, OSError, ValueError, RuntimeError, ImportError) as exc:
        print('FAIL:', exc, file=sys.stderr)
        sys.exit(1)

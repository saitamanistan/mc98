#!/usr/bin/env python3
"""Integration test for recursive directory deletion on a private FreeDOS disk."""
import argparse
import importlib.util
from pathlib import Path
import sys


def has_line(screen, text):
    return any(screen[i:i + 80].strip() == text for i in range(0, len(screen), 80))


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
        for cmd in ('MD TESTDIR', 'MD TESTDIR\\SUB', 'COPY SAMPLE.TXT TESTDIR\\SUB\\CHILD.TXT', 'TYPE TESTDIR\\SUB\\CHILD.TXT'):
            dos.command(cmd)
        assert has_line(dos.screen(), 'hello'), 'test fixture was not created'
        dos.command('MC98')
        dos.wait('PC-9800 FILE MANAGER')
        dos.wait('TESTDIR')
        dos.command(select_keys(dos, 'TESTDIR') + 'dnqy')
        dos.wait('A:\\>')
        dos.command('IF EXIST TESTDIR\\SUB\\CHILD.TXT ECHO STILL_THERE')
        assert has_line(dos.screen(), 'STILL_THERE'), 'cancel deleted TESTDIR: ' + repr(dos.screen())
        dos.command('TYPE TESTDIR\\SUB\\CHILD.TXT')
        assert has_line(dos.screen(), 'hello'), 'cancel changed nested content'
        dos.command('MC98')
        dos.wait('PC-9800 FILE MANAGER')
        dos.command(select_keys(dos, 'TESTDIR') + 'dyqy')
        dos.wait('A:\\>')
        dos.command('IF NOT EXIST TESTDIR\\SUB\\CHILD.TXT ECHO DELETE_OK')
        assert has_line(dos.screen(), 'DELETE_OK'), 'directory still exists'
        dos.command('CD TESTDIR')
        assert 'A:\\TESTDIR>' not in dos.screen(), 'top directory still exists'
        dos.command('TYPE SAMPLE.TXT')
        assert has_line(dos.screen(), 'hello'), 'unrelated source file changed'
        dos.command('MD EMPTY')
        dos.command('MC98')
        dos.wait('PC-9800 FILE MANAGER')
        dos.wait('EMPTY')
        dos.command(select_keys(dos, 'EMPTY') + 'dyqy')
        dos.wait('A:\\>')
        dos.command('CD EMPTY')
        assert 'A:\\EMPTY>' not in dos.screen(), 'empty directory still exists'
        print('PASS cancel, nested and empty deletion, and unrelated file preservation')


if __name__ == '__main__':
    try:
        main()
    except (AssertionError, OSError, ValueError, RuntimeError, ImportError) as exc:
        print('FAIL:', exc, file=sys.stderr)
        sys.exit(1)

#!/usr/bin/env python3
"""Verify F9 menu and function keys with the extended pc98-clean-bios API."""
import argparse
import importlib.util
from pathlib import Path
import sys
from run_freedos_copy_move import select_keys


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--clean-bios',required=True,type=Path)
    parser.add_argument('--banks',required=True,type=Path)
    parser.add_argument('--image',required=True,type=Path)
    parser.add_argument('--exe',default='MC98.EXE',type=Path)
    args=parser.parse_args()
    spec=importlib.util.spec_from_file_location('dos_test_harness',args.clean_bios/'tests/freedos-boot/dos_test_harness.py')
    harness=importlib.util.module_from_spec(spec);spec.loader.exec_module(harness)
    with harness.DosSession(args.banks,args.image,{'MC98.EXE':args.exe.read_bytes(),'SAMPLE.TXT':b'hello menu\r\n'}) as dos:
        dos.wait('A:\\>');dos.command('MC98');dos.wait('PC-9800 FILE MANAGER')
        dos.press('F9');dos.wait('LEFT/RIGHT: menu');dos.press('ESC');dos.wait('PC-9800 FILE MANAGER')
        dos.press('F9')
        for _ in range(3):dos.press('RIGHT')
        dos.wait('Single / two panels');dos.press('ENTER');dos.wait('Single panel mode')
        dos.press('F9')
        for _ in range(4):dos.press('RIGHT')
        dos.wait('Change path');dos.press('DOWN');dos.press('ENTER');dos.wait('Right panel refreshed')
        for _ in select_keys(dos,'SAMPLE.TXT'):dos.press('DOWN')
        dos.press('F3');dos.wait('hello menu');dos.press('Q');dos.wait('PC-9800 FILE MANAGER')
        dos.press('F4');dos.wait('Editor not found; set MC98_EDITOR')
        dos.press('G');dos.wait('Full DOS path, or drive letter');dos.press('ESC')
        dos.press('F10');dos.wait('Exit MC98? Y/N');dos.press('Y');dos.wait('A:\\>')
        print('PASS menu navigation, cancel, panels, F3/F4, path and exit')


if __name__=='__main__':
    try:main()
    except (AssertionError, OSError, ValueError, RuntimeError, ImportError) as exc:
        print('FAIL:',exc,file=sys.stderr);sys.exit(1)

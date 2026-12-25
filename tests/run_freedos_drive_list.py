#!/usr/bin/env python3
"""Verify drive list and per-panel changes on a private FreeDOS disk."""
import argparse
import importlib.util
from pathlib import Path
import sys


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--clean-bios',required=True,type=Path);p.add_argument('--banks',required=True,type=Path)
    p.add_argument('--image',required=True,type=Path);p.add_argument('--exe',default='MC98.EXE',type=Path)
    args=p.parse_args()
    spec=importlib.util.spec_from_file_location('dos_test_harness',args.clean_bios/'tests/freedos-boot/dos_test_harness.py')
    h=importlib.util.module_from_spec(spec);spec.loader.exec_module(h)
    with h.DosSession(args.banks,args.image,{'MC98.EXE':args.exe.read_bytes()}) as dos:
        dos.wait('A:\\>');dos.command('MD LEFT');dos.command('CD LEFT');dos.command('A:\\MC98');dos.wait('PC-9800 FILE MANAGER')
        dos.press('V');dos.wait('Select DOS drive')
        if 'A:  detected' not in dos.screen():raise AssertionError('A: missing from list')
        for _ in range(26):
            screen=dos.screen()
            if any('Z:' in screen[y*80+22:y*80+58] for y in range(3,19)):
                raise AssertionError('invalid Z: shown as candidate')
            dos.press('DOWN')
        dos.press('ESC')
        if dos.screen()[80:120].strip()!='A:\\LEFT':raise AssertionError('cancel changed left panel')
        dos.press('V');dos.wait('Select DOS drive');dos.press('ENTER');dos.wait('Path changed')
        row=dos.screen()[80:160]
        if not row[:40].strip()=='A:\\' or not row[40:].strip()=='A:\\LEFT':raise AssertionError('wrong panel changed')
        dos.press('TAB');dos.press('V');dos.wait('Select DOS drive');dos.press('ENTER');dos.wait('Path changed')
        row=dos.screen()[80:160]
        if row[:40].strip()!='A:\\' or row[40:].strip()!='A:\\':raise AssertionError('right drive change failed')
        dos.press('F10');dos.wait('Exit MC98? Y/N');dos.press('Y');dos.wait('A:\\LEFT>')
        print('PASS drive list, cancel, independent panels and DOS directory restoration')


if __name__=='__main__':
    try:main()
    except (AssertionError,OSError,ValueError,RuntimeError,ImportError) as exc:
        print('FAIL:',exc,file=sys.stderr);sys.exit(1)

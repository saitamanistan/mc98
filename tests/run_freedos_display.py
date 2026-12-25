#!/usr/bin/env python3
"""Verify display modes, colors and input on a private FreeDOS disk."""
import argparse
import importlib.util
from pathlib import Path
import sys
from display_helpers import screen_row,selected_row
from run_freedos_copy_move import expect_marker


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--clean-bios',required=True,type=Path);parser.add_argument('--banks',required=True,type=Path)
    parser.add_argument('--image',required=True,type=Path);parser.add_argument('--exe',default='MC98.EXE',type=Path)
    args=parser.parse_args()
    spec=importlib.util.spec_from_file_location('dos_test_harness',args.clean_bios/'tests/freedos-boot/dos_test_harness.py')
    h=importlib.util.module_from_spec(spec);spec.loader.exec_module(h)
    with h.DosSession(args.banks,args.image,{'MC98.EXE':args.exe.read_bytes(),'SAMPLE.TXT':b'hello\r\n'}) as dos:
        dos.wait('A:\\>')
        for command in ('MD LEFT','MD RIGHT','MD TARGET','COPY SAMPLE.TXT LEFT\\ONE.TXT','COPY SAMPLE.TXT LEFT\\TWO.TXT'):
            dos.command(command)
        dos.command('MC98');dos.wait('PC-9800 FILE MANAGER')
        dos.press('G');dos.wait('Full DOS path');dos.command('A:\\LEFT');dos.wait('Path changed')
        dos.press('TAB');dos.press('G');dos.wait('Full DOS path');dos.command('A:\\RIGHT');dos.wait('Path changed')
        dos.press('TAB')
        row=screen_row(dos.screen(),1)
        if 'A:\\LEFT' not in row[:40] or 'A:\\RIGHT' not in row[40:]:raise AssertionError('panel paths')
        dos.press('F9');dos.wait('Display mode');dos.press('ENTER');dos.wait('Single panel mode')
        if 'A:\\LEFT' not in screen_row(dos.screen(),1):raise AssertionError('single left panel')
        dos.press('TAB')
        if 'A:\\RIGHT' not in screen_row(dos.screen(),1):raise AssertionError('single right panel')
        dos.press('TAB');dos.press('F9');dos.wait('Display mode');dos.press('ENTER');dos.wait('Two panel mode')
        row=screen_row(dos.screen(),1)
        if 'A:\\LEFT' not in row[:40] or 'A:\\RIGHT' not in row[40:]:raise AssertionError('panel paths after toggle')
        before=bytes(dos.machine.uc.mem_read(0xa2000+2*160,2))
        dos.press('T');after=bytes(dos.machine.uc.mem_read(0xa2000+2*160,2))
        if before==after:raise AssertionError('color attribute unchanged')
        dos.press('SHIFT+F2')
        if selected_row(bytes(dos.machine.uc.mem_read(0xa2000,4000)))!=7:raise AssertionError('shift end')
        dos.press('SHIFT+F1')
        if selected_row(bytes(dos.machine.uc.mem_read(0xa2000,4000)))!=5:raise AssertionError('shift home')
        dos.press('DOWN');dos.press('F5');dos.wait('Destination directory')
        if 'A:\\RIGHT' not in screen_row(dos.screen(),21):raise AssertionError('initial destination')
        dos.press('ESC');dos.press('F5');dos.wait('Destination directory')
        for _ in range(5):dos.press('BS')
        dos.command('TARGET');dos.wait('Copy ONE.TXT? Y/N');dos.press('N')
        dos.press('F10');dos.wait('Exit MC98? Y/N');dos.press('Y');dos.wait('A:\\>')
        expect_marker(dos,'IF EXIST LEFT\\ONE.TXT ECHO SOURCE_SAFE','SOURCE_SAFE')
        expect_marker(dos,'IF NOT EXIST TARGET\\ONE.TXT ECHO CANCEL_SAFE','CANCEL_SAFE')
        expect_marker(dos,'IF NOT EXIST RIGHT\\ONE.TXT ECHO DEFAULT_SAFE','DEFAULT_SAFE')
        print('PASS panels, modes, colors, Shift keys and destination cancellation')


if __name__=='__main__':
    try:main()
    except (AssertionError,OSError,ValueError,RuntimeError,ImportError) as exc:
        print('FAIL:',exc,file=sys.stderr);sys.exit(1)

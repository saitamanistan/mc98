#!/usr/bin/env python3
"""Verify viewer scrolling and search using a private FreeDOS disk."""
import argparse
import importlib.util
from pathlib import Path
import struct
import sys
from run_freedos_copy_move import select_keys


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--clean-bios',required=True,type=Path);p.add_argument('--banks',required=True,type=Path)
    p.add_argument('--image',required=True,type=Path);p.add_argument('--exe',default='MC98.EXE',type=Path)
    args=p.parse_args()
    spec=importlib.util.spec_from_file_location('dos_test_harness',args.clean_bios/'tests/freedos-boot/dos_test_harness.py')
    h=importlib.util.module_from_spec(spec);spec.loader.exec_module(h)
    lines=[('LINE%04d'%i + (' needle' if i in (30,60) else '') + '\r\n').encode('ascii') for i in range(1500)]
    content=b''.join(lines)
    files={'MC98.EXE':args.exe.read_bytes(),'AEMPTY.TXT':b'','BLONG.TXT':b'X'*80+b'END\r\n',
           'CSEARCH.TXT':content,'DSJIS.TXT':b'\x82\xa0\r\n'}
    with h.DosSession(args.banks,args.image,files) as dos:
        dos.wait('A:\\>');dos.command('MC98');dos.wait('PC-9800 FILE MANAGER')
        snap=dos.snapshot()
        try:
            def open_name(name):
                dos.restore(snap)
                for _ in select_keys(dos,name):dos.press('DOWN')
                dos.press('ENTER');dos.wait(name)
            open_name('AEMPTY.TXT');dos.wait('End of file')
            open_name('BLONG.TXT')
            screen=dos.screen()
            if not screen[80:158]=='X'*78 or 'XXEND' not in screen[160:240]:
                raise AssertionError('long-line wrapping incorrect')
            open_name('DSJIS.TXT')
            raw=dos.machine.uc.mem_read(0xa0000,4000);cells=struct.unpack('<2000H',raw)
            if cells[80]!=0x2204 or cells[81]!=0xa204:raise AssertionError('Shift-JIS cells incorrect')
            open_name('CSEARCH.TXT')
            if not dos.screen()[80:160].startswith('LINE0000'):raise AssertionError('initial line')
            dos.press('DOWN')
            if not dos.screen()[80:160].startswith('LINE0001'):raise AssertionError('scroll down')
            dos.press('UP')
            if not dos.screen()[80:160].startswith('LINE0000'):raise AssertionError('scroll up')
            dos.press('/');dos.command('NeEdLe');dos.wait('Match found')
            if 'LINE0030' not in dos.screen()[80:160]:raise AssertionError('first match')
            dos.press('N');dos.wait('LINE0060')
            if 'LINE0060' not in dos.screen()[80:160]:raise AssertionError('next match')
            dos.press('N');dos.wait('No further match')
            open_name('CSEARCH.TXT')
            for _ in range(65):dos.press('SPACE')
            if 'LINE1365' not in dos.screen()[80:160]:raise AssertionError('page 65')
            dos.press('B');dos.wait('LINE1344')
            if 'LINE1344' not in dos.screen()[80:160]:raise AssertionError('previous page after page 65')
            dos.press('Q');dos.wait('PC-9800 FILE MANAGER')
            if dos.read_file('CSEARCH.TXT')!=content:raise AssertionError('viewer modified file')
            print('PASS empty, long line, Shift-JIS, scroll, search and 65+ pages',flush=True)
        finally:
            snap.close()


if __name__=='__main__':
    try:main()
    except (AssertionError,OSError,ValueError,RuntimeError,ImportError) as exc:
        print('FAIL:',exc,file=sys.stderr);sys.exit(1)

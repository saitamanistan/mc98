#!/usr/bin/env python3
"""Exercise an externally supplied DOS LHA or RAR on a private floppy."""
import argparse
import importlib.util
import re
from pathlib import Path
import sys
from run_freedos_copy_move import expect_marker,has_line,select_keys


def select(dos,name):
    for _ in select_keys(dos,name):dos.press('DOWN')


def finish_tool(dos):
    dos.wait('Return code:',budget=60000000)
    screen=dos.screen()
    if 'Return code: 0.' not in screen:raise AssertionError('external tool failed: '+screen)
    dos.press('SPACE');dos.wait('External program returned 0')
    return screen


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--clean-bios',required=True,type=Path);p.add_argument('--banks',required=True,type=Path)
    p.add_argument('--image',required=True,type=Path);p.add_argument('--exe',default='MC98.EXE',type=Path)
    p.add_argument('--tool',required=True,choices=('lha','rar'));p.add_argument('--binary',required=True,type=Path)
    args=p.parse_args()
    spec=importlib.util.spec_from_file_location('dos_test_harness',args.clean_bios/'tests/freedos-boot/dos_test_harness.py')
    h=importlib.util.module_from_spec(spec);spec.loader.exec_module(h)
    name='LHA.EXE' if args.tool=='lha' else 'RAR.EXE'
    archive='TEST.LZH' if args.tool=='lha' else 'TEST.RAR'
    files={'MC98.EXE':args.exe.read_bytes(),name:args.binary.read_bytes(),'SAMPLE.TXT':b'archive sample\r\n','BAD.'+('LZH' if args.tool=='lha' else 'RAR'):b'not an archive\r\n'}
    with h.DosSession(args.banks,args.image,files) as dos:
        dos.wait('A:\\>');dos.command('MD OUT');dos.command('MC98');dos.wait('PC-9800 FILE MANAGER')
        select(dos,'SAMPLE.TXT');dos.press('SHIFT+F7');dos.wait('Archive name');dos.command(archive)
        dos.wait('Create new archive');dos.press('Y');finish_tool(dos)
        original=dos.read_file(archive)
        if not original:raise AssertionError('archive is empty')
        select(dos,'SAMPLE.TXT');dos.press('SHIFT+F7');dos.wait('Archive name');dos.command(archive)
        dos.wait('Archive already exists')
        if dos.read_file(archive)!=original:raise AssertionError('existing archive changed')
        select(dos,archive);dos.press('SHIFT+F9');screen=finish_tool(dos)
        if 'SAMPLE.TXT' not in screen.upper():raise AssertionError('listing omits source name')
        dos.press('TAB');dos.press('G');dos.wait('Full DOS path');dos.command('A:\\OUT');dos.wait('Path changed');dos.press('TAB');select(dos,archive)
        dos.press('SHIFT+F6');dos.wait('Extract to other panel');dos.press('Y');finish_tool(dos)
        select(dos,'BAD.'+('LZH' if args.tool=='lha' else 'RAR'))
        dos.press('SHIFT+F9');dos.wait('Return code:',budget=60000000)
        match=re.search(r'Return code:\s*(-?\d+)',dos.screen())
        if not match:raise AssertionError('external tool return code missing')
        print('OBSERVE corrupt archive: return={}, no-file={}'.format(match.group(1),'no file' in dos.screen().lower()),flush=True)
        dos.press('SPACE')
        dos.press('F10');dos.wait('Exit MC98? Y/N');dos.press('Y');dos.wait('A:\\>')
        expect_marker(dos,'IF EXIST OUT\\SAMPLE.TXT ECHO EXTRACTED','EXTRACTED')
        dos.command('TYPE OUT\\SAMPLE.TXT')
        if not has_line(dos.screen(),'archive sample'):raise AssertionError('extracted content differs')
        if dos.read_file('SAMPLE.TXT')!=b'archive sample\r\n':raise AssertionError('source changed')
        print('PASS {} create, collision, list, extract and contents'.format(args.tool.upper()))


if __name__=='__main__':
    try:main()
    except (AssertionError,OSError,ValueError,RuntimeError,ImportError) as exc:
        print('FAIL:',exc,file=sys.stderr);sys.exit(1)

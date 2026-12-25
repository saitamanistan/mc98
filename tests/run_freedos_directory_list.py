#!/usr/bin/env python3
"""Verify DOS directory limit and Shift-JIS filename rendering."""
import argparse
import importlib.util
from pathlib import Path
import struct
import subprocess
import sys
import tempfile


def build_fixture(source, output):
    obj = output.with_suffix('.o')
    subprocess.run(['as','--32',str(source),'-o',str(obj)],check=True)
    subprocess.run(['ld','-m','elf_i386','--oformat','binary','-Ttext','0x100','-o',str(output),str(obj)],check=True)
    return output.read_bytes()


def vram_row(dos,left,right):
    cells=struct.unpack('<2000H',dos.machine.uc.mem_read(0xa0000,4000))
    for y in range(5,21):
        if any(cells[y*80+x]==left and cells[y*80+x+1]==right for x in range(1,38)):
            return y
    raise AssertionError('Shift-JIS name not rendered as PC-98 VRAM cells')


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--clean-bios',required=True,type=Path)
    parser.add_argument('--banks',required=True,type=Path)
    parser.add_argument('--image',required=True,type=Path)
    parser.add_argument('--exe',default='MC98.EXE',type=Path)
    args=parser.parse_args()
    spec=importlib.util.spec_from_file_location('dos_test_harness',args.clean_bios/'tests/freedos-boot/dos_test_harness.py')
    harness=importlib.util.module_from_spec(spec);spec.loader.exec_module(harness)
    here=Path(__file__).resolve().parent
    with tempfile.TemporaryDirectory(prefix='mc98-fixture-') as temp:
        files={'MC98.EXE':args.exe.read_bytes(),
               'MAKE.COM':build_fixture(here/'fixtures/list_count.s',Path(temp)/'make.com'),
               'SJIS.COM':build_fixture(here/'fixtures/sjis_file.s',Path(temp)/'sjis.com')}
        with harness.DosSession(args.banks,args.image,files) as dos:
            dos.wait('A:\\>');dos.command('MD BIG');dos.command('CD BIG');dos.command('A:\\MAKE');dos.wait('FIXTURE_READY')
            dos.command('A:\\MC98');dos.wait('PC-9800 FILE MANAGER');dos.wait('F000.TXT')
            if 'list limited to 300' in dos.screen():raise AssertionError('unexpected warning at 300 entries including parent')
            dos.press('F10');dos.wait('Exit MC98? Y/N');dos.press('Y');dos.wait('A:\\BIG>')
            dos.command('CLS');dos.command('A:\\MAKE 1');dos.wait('FIXTURE_READY')
            dos.command('A:\\MC98');dos.wait('list limited to 300 entries')
            dos.press('DOWN');dos.press('SPACE');dos.press('C');dos.wait('Batch disabled: directory list is incomplete')
            dos.press('F10');dos.wait('Exit MC98? Y/N');dos.press('Y');dos.wait('A:\\BIG>')
            print('PASS 300-entry limit and 301-entry warning',flush=True)
        with harness.DosSession(args.banks,args.image,files) as dos:
            dos.wait('A:\\>');dos.command('SJIS');dos.command('MC98');dos.wait('PC-9800 FILE MANAGER')
            row=vram_row(dos,0x3d01,0xbd01)  # Shift-JIS 81 5C: trailing byte resembles '\\'.
            for _ in range(row-5):dos.press('DOWN')
            dos.press('ENTER');dos.wait('CHILD.TXT')
            dos.press('DOWN');dos.press('ENTER');dos.wait('child!');dos.press('Q')
            dos.press('BS');dos.wait('PC-9800 FILE MANAGER')
            row=vram_row(dos,0x2204,0xa204)  # Shift-JIS 82 A0.
            for _ in range(row-5):dos.press('DOWN')
            dos.press('ENTER');dos.wait('sjis!');dos.press('Q');dos.wait('PC-9800 FILE MANAGER')
            dos.press('F10');dos.wait('Exit MC98? Y/N');dos.press('Y');dos.wait('A:\\>')
            print('PASS Shift-JIS VRAM, file and 0x5C-trailing directory navigation',flush=True)


if __name__=='__main__':
    try:main()
    except (AssertionError, OSError, ValueError, RuntimeError, ImportError, subprocess.CalledProcessError) as exc:
        print('FAIL:',exc,file=sys.stderr);sys.exit(1)

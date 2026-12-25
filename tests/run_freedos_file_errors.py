#!/usr/bin/env python3
"""Exercise file errors on private FreeDOS images."""
import argparse
import importlib.util
from pathlib import Path
import subprocess
import sys
import tempfile
from run_freedos_copy_move import expect_marker,has_line,select_keys


def build_fixture(source,output):
    obj=output.with_suffix('.o')
    subprocess.run(['as','--32',str(source),'-o',str(obj)],check=True)
    subprocess.run(['ld','-m','elf_i386','--oformat','binary','-Ttext','0x100','-o',str(output),str(obj)],check=True)
    return output.read_bytes()


def select(dos,name):
    for _ in select_keys(dos,name):dos.press('DOWN')


def quit_app(dos):
    dos.press('F10');dos.wait('Exit MC98? Y/N');dos.press('Y');dos.wait('A:\\>')


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--clean-bios',required=True,type=Path);p.add_argument('--banks',required=True,type=Path)
    p.add_argument('--image',required=True,type=Path);p.add_argument('--exe',default='MC98.EXE',type=Path)
    args=p.parse_args()
    spec=importlib.util.spec_from_file_location('dos_test_harness',args.clean_bios/'tests/freedos-boot/dos_test_harness.py')
    h=importlib.util.module_from_spec(spec);spec.loader.exec_module(h)
    with tempfile.TemporaryDirectory(prefix='mc98-errors-') as temp:
        readonly=build_fixture(Path(__file__).resolve().parent/'fixtures/readonly.s',Path(temp)/'attr.com')
        files={'MC98.EXE':args.exe.read_bytes(),'ATTR.COM':readonly,'SAMPLE.TXT':b'original\r\n'}
        with h.DosSession(args.banks,args.image,files) as dos:
            dos.wait('A:\\>');dos.command('MD OUT');dos.command('ECHO existing > OUT\\SAMPLE.TXT')
            dos.command('MC98');dos.wait('PC-9800 FILE MANAGER');select(dos,'SAMPLE.TXT')
            dos.press('F5');dos.wait('Destination directory');dos.command('OUT');dos.wait('Copy SAMPLE.TXT? Y/N');dos.press('Y')
            dos.wait('Copy target create: destination exists')
            quit_app(dos);dos.command('TYPE OUT\\SAMPLE.TXT')
            if not has_line(dos.screen(),'existing'):raise AssertionError('collision overwrote destination')
            if dos.read_file('SAMPLE.TXT')!=b'original\r\n':raise AssertionError('collision changed source')
            dos.command('ATTR');dos.command('MC98');dos.wait('PC-9800 FILE MANAGER');select(dos,'SAMPLE.TXT')
            dos.press('F8');dos.wait('Delete SAMPLE.TXT? Y/N');dos.press('Y');dos.wait('Delete: access denied/read-only')
            quit_app(dos)
            if dos.read_file('SAMPLE.TXT')!=b'original\r\n':raise AssertionError('readonly delete changed source')
            print('PASS existing destination and read-only deletion')
        source=b'B'*(300*1024)
        files={'MC98.EXE':args.exe.read_bytes(),'BIG.TXT':source,'FILLER.BIN':b'F'*(500*1024)}
        with h.DosSession(args.banks,args.image,files) as dos:
            dos.wait('A:\\>');dos.command('MD OUT');dos.command('MC98');dos.wait('PC-9800 FILE MANAGER');select(dos,'BIG.TXT')
            dos.press('F6');dos.wait('Destination directory');dos.command('OUT');dos.wait('Move BIG.TXT? Y/N');dos.press('Y')
            dos.wait('disk full',budget=100000000)
            if 'partial file removed' not in dos.screen():raise AssertionError('partial removal not reported')
            if dos.read_file('BIG.TXT')!=source:raise AssertionError('move failure changed source')
            quit_app(dos);expect_marker(dos,'IF NOT EXIST OUT\\BIG.TXT ECHO PARTIAL_REMOVED','PARTIAL_REMOVED')
            print('PASS disk-full move preserves source and removes partial file')


if __name__=='__main__':
    try:main()
    except (AssertionError,OSError,ValueError,RuntimeError,ImportError,subprocess.CalledProcessError) as exc:
        print('FAIL:',exc,file=sys.stderr);sys.exit(1)

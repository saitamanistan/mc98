#!/usr/bin/env python3
"""Verify configured DOS editor save/return on a private floppy."""
import argparse
import importlib.util
from pathlib import Path
import subprocess
import sys
import tempfile
from run_freedos_copy_move import select_keys


def build_fixture(source, output):
    obj=output.with_suffix('.o')
    subprocess.run(['as','--32',str(source),'-o',str(obj)],check=True)
    subprocess.run(['ld','-m','elf_i386','--oformat','binary','-Ttext','0x100','-o',str(output),str(obj)],check=True)
    return output.read_bytes()


def choose_sample(dos):
    for _ in select_keys(dos,'SAMPLE.TXT'):dos.press('DOWN')


def quit_app(dos):
    dos.press('F10');dos.wait('Exit MC98? Y/N');dos.press('Y');dos.wait('A:\\>')


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--clean-bios',required=True,type=Path)
    parser.add_argument('--banks',required=True,type=Path)
    parser.add_argument('--image',required=True,type=Path)
    parser.add_argument('--exe',default='MC98.EXE',type=Path)
    args=parser.parse_args()
    spec=importlib.util.spec_from_file_location('dos_test_harness',args.clean_bios/'tests/freedos-boot/dos_test_harness.py')
    harness=importlib.util.module_from_spec(spec);spec.loader.exec_module(harness)
    with tempfile.TemporaryDirectory(prefix='mc98-editor-test-') as temp:
        editor=build_fixture(Path(__file__).resolve().parent/'fixtures/fake_editor.s',Path(temp)/'fakeed.com')
        files={'MC98.EXE':args.exe.read_bytes(),'FAKEED.COM':editor,'SAMPLE.TXT':b'hello\r\n'}
        with harness.DosSession(args.banks,args.image,files) as dos:
            dos.wait('A:\\>');dos.command('SET MC98_EDITOR=MISSING.COM');dos.command('MC98');dos.wait('PC-9800 FILE MANAGER')
            choose_sample(dos);dos.press('SHIFT+F8');dos.wait('Configured editor not found');quit_app(dos)
            dos.command('SET MC98_EDITOR=FAKEED.COM');dos.command('MC98');dos.wait('PC-9800 FILE MANAGER')
            choose_sample(dos);dos.press('SHIFT+F8');dos.wait('External program returned 0')
            if dos.read_file('SAMPLE.TXT')!=b'hello\r\nedited\r\n':raise AssertionError('editor output differs')
            screen=dos.screen();rows=[screen[i:i+80] for i in range(0,len(screen),80)]
            if not any('SAMPLE.TXT' in row and '15' in row for row in rows):raise AssertionError('listing did not refresh')
            dos.press('F2');dos.wait('Refreshed');choose_sample(dos);dos.press('SHIFT+F8');dos.wait('External program returned 0')
            if dos.read_file('SAMPLE.TXT')!=b'hello\r\nedited\r\nedited\r\n':raise AssertionError('editor failed after F2')
            quit_app(dos);print('PASS missing editor, configured edit/save/return and F2 refresh')
        with harness.DosSession(args.banks,args.image,{'MC98.EXE':args.exe.read_bytes(),'VZ.COM':editor,'SAMPLE.TXT':b'hello\r\n'}) as dos:
            dos.wait('A:\\>');dos.command('MC98');dos.wait('PC-9800 FILE MANAGER')
            choose_sample(dos);dos.press('SHIFT+F8');dos.wait('External program returned 0')
            if dos.read_file('SAMPLE.TXT')!=b'hello\r\nedited\r\n':raise AssertionError('VZ fallback failed')
            quit_app(dos);print('PASS default VZ.COM detection')



if __name__=='__main__':
    try:main()
    except (AssertionError,OSError,ValueError,RuntimeError,ImportError,subprocess.CalledProcessError) as exc:
        print('FAIL:',exc,file=sys.stderr);sys.exit(1)

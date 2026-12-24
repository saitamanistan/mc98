#!/usr/bin/env python3
"""Run MC98 in a private FreeDOS(98) floppy using pc98-clean-bios."""
import argparse
import ctypes
import importlib.util
import os
from pathlib import Path
import sys
import tempfile
import time


def module_from_file(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    if spec is None or spec.loader is None:
        raise ValueError('cannot load ' + str(path))
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def wait_for(read_screen, run_slice, expected, limit, step):
    """Poll before each slice; fail closed when the instruction budget expires."""
    used = 0
    while True:
        screen = read_screen()
        if any(item in screen for item in ((expected,) if isinstance(expected, str) else expected)):
            return used
        if used >= limit:
            raise RuntimeError('timed out waiting for {!r}\n{}'.format(expected, screen))
        budget = min(step, limit - used)
        run_slice(budget)
        used += budget


def make_disk(builder, source, executable):
    """Rebuild an ephemeral fixture without altering the supplied boot image."""
    raw = source.read_bytes()
    if (builder.parse_bpb(raw) != (builder.BPS, builder.RSVD, builder.NFATS,
                                   builder.ROOTN, builder.SPF)
            or len(raw) != builder.TOTSEC * builder.BPS):
        raise ValueError('unsupported FreeDOS boot image geometry')
    names = ('KERNEL.SYS', 'COMMAND.COM', 'COPYING')
    files = [(name, builder.extract(raw, name)) for name in names]
    files.extend([('FDCONFIG.SYS', builder.FDCONFIG),
                  ('AUTOEXEC.BAT', builder.AUTOEXEC),
                  ('MC98.EXE', executable.read_bytes()),
                  ('SAMPLE.TXT', b'MC98 TEST DATA\r\n')])
    return builder.build(raw[:builder.BPS], files)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--clean-bios', type=Path, required=True)
    ap.add_argument('--image', type=Path, required=True, help='FreeDOS(98) raw 2HD boot image')
    ap.add_argument('--exe', type=Path, default=Path('MC98.EXE'))
    ap.add_argument('--banks', type=Path, help='BIOS banks (default: clean-bios/dist/banks)')
    ap.add_argument('--budget', type=int, default=200000000)
    ap.add_argument('--slice', type=int, default=250000)
    args = ap.parse_args(argv)
    if args.budget <= 0 or args.slice <= 0:
        ap.error('budget and slice must be positive')
    root = args.clean_bios.resolve()
    os.environ['PC98_BIOS_BACKEND'] = 'c'
    sys.path.insert(0, str(root / 'unicorn-harness' / 'bios'))
    builder = module_from_file('freedos_image', root / 'tests/freedos-boot/make_image.py')
    boot = module_from_file('freedos_boot', root / 'tests/freedos-boot/run_freedos_boot_unicorn.py')
    banks = boot.bios_harness.load_banks(str(args.banks or root / 'dist/banks'))
    if banks is None:
        raise ValueError('incomplete BIOS bank set')
    started = time.monotonic()
    image = make_disk(builder, args.image, args.exe)
    with tempfile.TemporaryDirectory(prefix='mc98-freedos-') as temp:
        disk = Path(temp) / 'test.img'
        disk.write_bytes(image)
        machine = boot.bios_harness.Machine(banks, media=None, gdc_vsync=True, gdc_vsync_period=200)
        machine.load_fd_file(str(disk))
        # The C core mounts images write-protected by default. Only this private copy is writable.
        machine._lib.pc98_fdc_set_write_protect.argtypes = [ctypes.c_void_p, ctypes.c_int]
        machine._lib.pc98_fdc_set_write_protect(machine._c, 0)
        machine.run(0xF800, 0x7FF0, budget=args.slice)
        screen = lambda: boot.screen_text(machine)
        step = lambda count: boot.run_slice(machine, count)
        wait_for(screen, step, 'A:\\>', args.budget, args.slice)
        print('PASS FreeDOS prompt', flush=True)
        boot.type_command(machine, 'MC98')
        wait_for(screen, step, 'PC-9800 FILE MANAGER', args.budget, args.slice)
        wait_for(screen, step, 'SAMPLE.TXT', args.budget, args.slice)
        print('PASS MC98 launch and directory listing', flush=True)
        boot.type_command(machine, 'NTESTDIR')
        wait_for(screen, step, 'Directory created', args.budget, args.slice)
        wait_for(screen, step, 'TESTDIR', args.budget, args.slice)
        print('PASS create directory', flush=True)
        boot.type_command(machine, 'Q')
        wait_for(screen, step, ('A:\\>', 'Exit MC98? Y/N'), args.budget, args.slice)
        if 'Exit MC98? Y/N' in screen():
            boot.type_command(machine, 'Y')
            wait_for(screen, step, 'A:\\>', args.budget, args.slice)
        print('PASS exit to DOS ({:.2f}s)'.format(time.monotonic()-started), flush=True)
    return 0


if __name__ == '__main__':
    try:
        sys.exit(main())
    except (OSError, ValueError, RuntimeError, ImportError) as exc:
        print('FAIL:', exc, file=sys.stderr)
        sys.exit(1)

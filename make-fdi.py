"""Create a 2HD FAT12 FDI using pc98-clean-bios's image tools.

Without --boot-image, creates a data-only FDI. With --boot-image, creates a
bootable FreeDOS(98) FDI and optionally auto-launches MC98.EXE via AUTOEXEC.BAT.
"""
import argparse
import importlib.util
from pathlib import Path
import struct
import tempfile

HEADER_SIZE = 0x1000
AUTOEXEC_MC98 = b'@ECHO OFF\r\nMC98.EXE\r\n\x1a'
RESERVED = {'KERNEL.SYS', 'COMMAND.COM', 'COPYING', 'FDCONFIG.SYS', 'AUTOEXEC.BAT'}


def _load(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    if spec is None or spec.loader is None:
        raise ImportError('cannot load ' + str(path))
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def wrap_fdi(raw):
    header = bytearray(HEADER_SIZE)
    struct.pack_into('<IIIIIIII', header, 0, 0, 0x90, HEADER_SIZE, len(raw), 1024, 8, 2, 77)
    return bytes(header) + raw


def build_fdi(files_dir, output, clean_bios, boot_image=None, autoexec=False):
    files_dir = Path(files_dir)
    output = Path(output)
    clean_bios = Path(clean_bios)
    gui = clean_bios / 'unicorn-harness' / 'gui'
    (files_dir / 'SAMPLE.TXT').write_bytes(b'MC98 test file\r\n')
    if boot_image is not None:
        boot_image = Path(boot_image)
        if not boot_image.is_file():
            raise FileNotFoundError('boot image not found: ' + str(boot_image))
        mk_img = _load('pc98_freedos_image', clean_bios / 'tests' / 'freedos-boot' / 'make_image.py')
        raw_src = boot_image.read_bytes()
        geometry = (mk_img.BPS, mk_img.RSVD, mk_img.NFATS, mk_img.ROOTN, mk_img.SPF)
        if len(raw_src) != mk_img.TOTSEC * mk_img.BPS or mk_img.parse_bpb(raw_src) != geometry:
            raise ValueError('unsupported FreeDOS boot image geometry')
        extra = []
        for entry in sorted(files_dir.iterdir()):
            if entry.is_file():
                name = entry.name.upper()
                if name not in RESERVED:
                    extra.append((name, entry.read_bytes()))
        auto = AUTOEXEC_MC98 if autoexec else mk_img.AUTOEXEC
        base = [(name, mk_img.extract(raw_src, name)) for name in ('KERNEL.SYS', 'COMMAND.COM', 'COPYING')]
        all_files = base + [('FDCONFIG.SYS', mk_img.FDCONFIG), ('AUTOEXEC.BAT', auto)] + extra
        max_data = mk_img.TOTSEC - (mk_img.RSVD + mk_img.NFATS * mk_img.SPF + mk_img.ROOTN * 32 // mk_img.BPS)
        clusters = sum(max(1, (len(data) + mk_img.BPS - 1) // mk_img.BPS) for _, data in all_files)
        if len(all_files) > mk_img.ROOTN or clusters > max_data:
            raise ValueError('files exceed floppy capacity')
        raw = mk_img.build(raw_src[:mk_img.BPS], all_files)
        output.parent.mkdir(parents=True, exist_ok=True)
        output.write_bytes(wrap_fdi(raw))
        extra_map = dict(extra)
        if 'MC98.EXE' in extra_map and mk_img.extract(raw, 'MC98.EXE') != extra_map['MC98.EXE']:
            raise RuntimeError('boot FDI verification failed: MC98.EXE mismatch')
        if autoexec and mk_img.extract(raw, 'AUTOEXEC.BAT') != AUTOEXEC_MC98:
            raise RuntimeError('boot FDI verification failed: AUTOEXEC.BAT mismatch')
    else:
        (files_dir / 'TESTDIR').mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory() as tmp:
            raw_path = Path(tmp) / 'disk.hdm'
            _load('fat_pack', gui / 'fat_pack.py').pack_dir_to_fdd(str(files_dir), str(raw_path))
            raw = raw_path.read_bytes()
        output.parent.mkdir(parents=True, exist_ok=True)
        output.write_bytes(wrap_fdi(raw))
        reader = _load('fat_reader', gui / 'fat_reader.py')
        info = reader.parse_fat12_root(str(output))
        entry = next(e for e in info['entries'] if e['name'] == 'MC98.EXE')
        if reader.read_fat12_file(info, entry) != (files_dir / 'MC98.EXE').read_bytes():
            raise RuntimeError('FDI verification failed')
    return output


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('files', type=Path)
    parser.add_argument('output', type=Path)
    parser.add_argument('clean_bios', type=Path)
    parser.add_argument('--boot-image', type=Path, default=None)
    parser.add_argument('--autoexec', action='store_true')
    args = parser.parse_args(argv)
    out = build_fdi(args.files, args.output, args.clean_bios,
                    boot_image=args.boot_image, autoexec=args.autoexec)
    print('Created and verified:', out)


if __name__ == '__main__':
    main()

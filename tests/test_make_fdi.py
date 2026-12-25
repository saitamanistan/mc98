import importlib.util
import os
from pathlib import Path
import struct
import tempfile
import unittest

ROOT = Path(__file__).resolve().parent.parent
CLEAN_BIOS = Path(os.environ.get('PC98_CLEAN_BIOS', ROOT / 'vendor' / 'pc98-clean-bios'))
if not (CLEAN_BIOS / 'tests' / 'freedos-boot' / 'make_image.py').is_file():
    raise unittest.SkipTest('Set PC98_CLEAN_BIOS to a pc98-clean-bios checkout to run test_make_fdi')


def load_module(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


make_fdi = load_module('make_fdi', ROOT / 'make-fdi.py')
mk_img = load_module('mk_img', CLEAN_BIOS / 'tests' / 'freedos-boot' / 'make_image.py')
harness = load_module('harness', CLEAN_BIOS / 'tests' / 'freedos-boot' / 'dos_test_harness.py')


def make_synthetic_boot_image():
    bpb = bytearray(mk_img.BPS)
    struct.pack_into('<H', bpb, 11, mk_img.BPS)
    struct.pack_into('<H', bpb, 14, mk_img.RSVD)
    bpb[16] = mk_img.NFATS
    struct.pack_into('<H', bpb, 17, mk_img.ROOTN)
    struct.pack_into('<H', bpb, 22, mk_img.SPF)
    files = [
        ('KERNEL.SYS', b'K' * 16),
        ('COMMAND.COM', b'C' * 16),
        ('COPYING', b'L' * 16),
        ('FDCONFIG.SYS', mk_img.FDCONFIG),
        ('AUTOEXEC.BAT', mk_img.AUTOEXEC),
    ]
    return mk_img.build(bytes(bpb), files)


class MakeFdiTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.base = Path(self.tmp.name)
        self.files = self.base / 'files'
        self.files.mkdir()
        (self.files / 'MC98.EXE').write_bytes(b'MZ' + b'X' * 100)
        self.boot_img = self.base / 'boot.img'
        self.boot_img.write_bytes(make_synthetic_boot_image())
        self.out = self.base / 'mc98-test.fdi'

    def tearDown(self):
        self.tmp.cleanup()

    def test_boot_fdi_with_autoexec(self):
        make_fdi.build_fdi(self.files, self.out, CLEAN_BIOS, boot_image=self.boot_img, autoexec=True)
        data = self.out.read_bytes()
        self.assertEqual(len(data), make_fdi.HEADER_SIZE + mk_img.TOTSEC * mk_img.BPS)
        hdr = struct.unpack_from('<IIIIIIII', data, 0)
        self.assertEqual(hdr, (0, 0x90, 0x1000, mk_img.TOTSEC * mk_img.BPS, 1024, 8, 2, 77))
        raw = data[make_fdi.HEADER_SIZE:]
        self.assertEqual(harness.extract_file(raw, 'MC98.EXE'), b'MZ' + b'X' * 100)
        self.assertEqual(harness.extract_file(raw, 'AUTOEXEC.BAT'), make_fdi.AUTOEXEC_MC98)
        root_off = (mk_img.RSVD + mk_img.NFATS * mk_img.SPF) * mk_img.BPS
        self.assertEqual(raw[root_off:root_off + 11], b'KERNEL  SYS')

    def test_boot_fdi_without_autoexec(self):
        make_fdi.build_fdi(self.files, self.out, CLEAN_BIOS, boot_image=self.boot_img, autoexec=False)
        raw = self.out.read_bytes()[make_fdi.HEADER_SIZE:]
        self.assertNotIn(b'MC98.EXE', harness.extract_file(raw, 'AUTOEXEC.BAT'))

    def test_missing_boot_image_raises(self):
        with self.assertRaises(FileNotFoundError):
            make_fdi.build_fdi(self.files, self.out, CLEAN_BIOS, boot_image=self.base / 'missing.img')

    def test_bad_boot_image_geometry_raises(self):
        bad = self.base / 'bad.img'
        bad.write_bytes(b'\x00' * 1024)
        with self.assertRaises(ValueError):
            make_fdi.build_fdi(self.files, self.out, CLEAN_BIOS, boot_image=bad)

    def test_capacity_exceeded_raises(self):
        (self.files / 'HUGE.BIN').write_bytes(b'0' * (mk_img.TOTSEC * mk_img.BPS))
        with self.assertRaises(ValueError):
            make_fdi.build_fdi(self.files, self.out, CLEAN_BIOS, boot_image=self.boot_img, autoexec=True)


if __name__ == '__main__':
    unittest.main()

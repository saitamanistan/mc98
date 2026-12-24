"""Create a 2HD FAT12 data FDI using pc98-clean-bios's image tools."""
from pathlib import Path
import importlib.util
import struct
import sys
import tempfile

files, output, clean_bios = map(Path, sys.argv[1:4])
gui = clean_bios / 'unicorn-harness' / 'gui'

def load(name):
    spec = importlib.util.spec_from_file_location(name, gui / (name + '.py'))
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module

(files / 'SAMPLE.TXT').write_bytes(b'MC98 test file\r\n')
(files / 'TESTDIR').mkdir(exist_ok=True)
with tempfile.TemporaryDirectory() as tmp:
    raw = Path(tmp) / 'disk.hdm'
    load('fat_pack').pack_dir_to_fdd(str(files), str(raw))
    data = raw.read_bytes()
header = bytearray(0x1000)
struct.pack_into('<IIIIIIII', header, 0, 0, 0x90, len(header), len(data), 1024, 8, 2, 77)
output.write_bytes(header + data)
reader = load('fat_reader')
info = reader.parse_fat12_root(str(output))
entry = next(e for e in info['entries'] if e['name'] == 'MC98.EXE')
if reader.read_fat12_file(info, entry) != (files / 'MC98.EXE').read_bytes():
    raise RuntimeError('FDI verification failed')
print('Created and verified:', output)

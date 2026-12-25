"""Helpers for inspecting the 80x25 PC-98 text and attribute planes."""
import struct


def screen_row(screen, row):
    if not 0 <= row < 25 or len(screen) < 2000:
        raise ValueError('invalid screen or row')
    return screen[row * 80:(row + 1) * 80]


def selected_row(attribute_bytes, first=5, count=16):
    if len(attribute_bytes) < 4000 or first < 0 or count < 0 or first + count > 25:
        raise ValueError('invalid attributes or row range')
    values=struct.unpack('<2000H',attribute_bytes[:4000])
    matches=[row for row in range(first,first+count) if values[row*80+1] in (0xc5,0xa5)]
    if len(matches)!=1:
        raise ValueError('expected exactly one selected row')
    return matches[0]

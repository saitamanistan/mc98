import struct
import unittest
from display_helpers import screen_row, selected_row


class DisplayHelpersTests(unittest.TestCase):
    def test_rows_and_bounds(self):
        screen=''.join(chr(65+i)*80 for i in range(25))
        self.assertEqual(screen_row(screen,0),'A'*80)
        self.assertEqual(screen_row(screen,24),chr(65+24)*80)
        for row in (-1,25):
            with self.assertRaises(ValueError):screen_row(screen,row)
        with self.assertRaises(ValueError):screen_row('',0)

    def test_selected_attribute(self):
        values=[0xe1]*2000
        values[8*80+1]=0xc5
        self.assertEqual(selected_row(struct.pack('<2000H',*values)),8)
        values[9*80+1]=0xa5
        with self.assertRaises(ValueError):selected_row(struct.pack('<2000H',*values))
        with self.assertRaises(ValueError):selected_row(b'')


if __name__=='__main__':unittest.main()

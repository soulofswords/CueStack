import unittest
from show import PATCH, RIG, CUE_STACK, read_mode
from tempfile import TemporaryDirectory
from pathlib import Path
from zipfile import ZipFile
from console import packet
class Demo(unittest.TestCase):
    def test_patch(self):
        self.assertEqual(len(RIG),24)
        self.assertEqual(sorted(PATCH.values()),list(range(1,12)))
        self.assertEqual(len(set(RIG)),24)
        self.assertEqual(len(CUE_STACK),6)
        self.assertEqual(len({bytes(q[-1]) for q in CUE_STACK}),6)
        for *_, frame in CUE_STACK:
            self.assertEqual(len(frame),512)
            self.assertFalse(any(frame[264:]))
            for i in range(24):
                self.assertGreater(frame[11*i],0)
                self.assertEqual(frame[11*i+1],255)
    def test_invalid_profiles(self):
        with TemporaryDirectory() as directory:
            path = Path(directory)/"bad.gdtf"
            for offsets in ("1","513","0","2,3"):
                channels = "".join(f'<DMXChannel Offset="{address}"><LogicalChannel Attribute="{attribute}"/></DMXChannel>'
                                   for address,attribute in [("1","Dimmer"),(offsets,"ColorAdd_R")])
                with ZipFile(path,"w") as z:
                    z.writestr("description.xml", f'<GDTF><DMXMode Name="Test"><DMXChannels>{channels}</DMXChannels></DMXMode></GDTF>')
                with self.assertRaises(ValueError):
                    read_mode(path,"Test")
    def test_packet(self):
        data = packet(CUE_STACK[0][-1],7)
        self.assertEqual(data[:18], bytes.fromhex('4172742d4e657400 0050 000e 07 00 0100 0200'))
        self.assertEqual(len(data),530)
if __name__=='__main__':
    unittest.main()

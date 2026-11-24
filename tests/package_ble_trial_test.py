"""UF2 conversion must preserve bytes and never write outside the application."""
import importlib.util
from pathlib import Path
import struct
import unittest

spec = importlib.util.spec_from_file_location(
    "package_ble_trial", Path(__file__).resolve().parents[1] / "tools/package_ble_trial.py")
trial = importlib.util.module_from_spec(spec)
spec.loader.exec_module(trial)


def application(length):
    return struct.pack("<II", 0x20030000, 0x4009) + bytes(index % 251 for index in range(length - 8))


class Uf2Test(unittest.TestCase):
    def test_partial_full_and_maximum_application(self):
        for size in (9, 255, 256, 257, 362688, 0x7C000):
            with self.subTest(size=size):
                binary = application(size)
                uf2 = trial.make_uf2(binary)
                blocks = [uf2[index:index + 512] for index in range(0, len(uf2), 512)]
                restored = b"".join(block[32:288] for block in blocks)
                self.assertEqual(restored[:size], binary)
                self.assertEqual(restored[size:], bytes(len(restored) - size))
                self.assertEqual(struct.unpack_from("<I", blocks[0], 12)[0], 0x4000)
                self.assertLessEqual(struct.unpack_from("<I", blocks[-1], 12)[0] + 256, 0x80000)

    def test_invalid_binary(self):
        for binary in (b"", bytes(8), application(0x7C001),
                       struct.pack("<II", 0x20030000, 0x1001),
                       struct.pack("<II", 0x20030000, 0x4008) + bytes(8)):
            with self.assertRaises(ValueError):
                trial.make_uf2(binary)

    def test_corrupt_uf2(self):
        binary = application(257)
        uf2 = trial.make_uf2(binary)
        for offset in (0, 8, 12, 16, 20, 24, 28, 32, 508, 512 + 33):
            damaged = bytearray(uf2)
            damaged[offset] ^= 1
            with self.subTest(offset=offset), self.assertRaises(ValueError):
                trial.verify_uf2(binary, damaged)
        with self.assertRaises(ValueError):
            trial.verify_uf2(binary, uf2[:-1])


if __name__ == "__main__":
    unittest.main()

"""Only one registered preferred body descriptor can supply a target anchor."""
import os
from pathlib import Path
import struct
import unittest

from tools.analyze.retail_target_hud import preferred_anchor, qualify_anchor
from tools.extract.battle_initial_target import SOURCE_SHA256
from tools.extract.source_image import DolImage


class TargetAnchorTest(unittest.TestCase):
    def test_sphere_clearance_is_explicit_and_independent_of_the_local_point(self):
        hit = bytearray(7840)
        hit[:2] = bytes((7, 255))
        joints = [dict(index=i) for i in range(4)]
        at = 32+80*7
        struct.pack_into(">BBHHhhH4f", hit, at, 0, 3, 0x606, 0, 0, -1, 0, 0, 3, 0, 30)
        self.assertEqual(preferred_anchor(hit, joints)[0], b"target-anchor=7|3|0|3|0\n")
        row, receipt = preferred_anchor(hit, joints, sphere_radius=True)
        self.assertEqual(row, b"target-anchor=7|3|0|3|0|30\n")
        self.assertEqual(receipt["sphere_radius"], 30)
        for kind, radius in ((1, 30), (2, 30), (0, 0), (0, 1001), (0, float("nan"))):
            hit[at] = kind
            struct.pack_into(">f", hit, at+0x18, radius)
            with self.assertRaises(ValueError):
                preferred_anchor(hit, joints, sphere_radius=True)

    def test_persistent_preferred_record(self):
        hit = bytearray(7840)
        hit[:5] = bytes((2, 1, 2, 7, 255))
        joints = [dict(index=i) for i in range(4)]
        def bind(shape=0, joint=3, flags=0x602, end=-1, y=1):
            struct.pack_into(">BBHHhhH3f", hit, 32+80*7, shape, joint, flags, 0, 0, end, 0, -5, y, 0)
            return preferred_anchor(hit, joints)
        for shape in range(3):
            row, receipt = bind(shape)
            self.assertEqual(row, b"target-anchor=7|3|-5|1|0\n")
            self.assertEqual(receipt["shape"], shape)
        for kwargs in (dict(flags=0x402), dict(flags=0x200), dict(flags=0x603), dict(joint=4),
                       dict(joint=128), dict(end=3), dict(shape=3)):
            self.assertIsNone(bind(**kwargs))
        with self.assertRaises(ValueError):
            bind(y=float("nan"))
        hit[0] = 7
        self.assertIsNone(bind())
        hit[0] = 32
        with self.assertRaises(ValueError):
            bind()
        with self.assertRaises(ValueError):
            preferred_anchor(hit[:-1], joints)

    @unittest.skipUnless(os.getenv("GF_RETAIL_ROOT"), "requires local GG4E08 image")
    def test_dispatch_and_registration(self):
        dol = DolImage((Path(os.environ["GF_RETAIL_ROOT"])/"sys/main.dol").read_bytes(), SOURCE_SHA256)
        qualify_anchor(dol)
        class Changed:
            def read(self, address, length, *args):
                return bytes(length) if address == site else dol.read(address, length, *args)
        for site in (0x8006B850, 0x8006BA60, 0x8008AB30, 0x8008A2BC, 0x802DA740, 0x802D39A0):
            with self.subTest(site=hex(site)), self.assertRaises(ValueError):
                qualify_anchor(Changed())

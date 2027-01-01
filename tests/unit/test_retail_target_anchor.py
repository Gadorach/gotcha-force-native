"""Only one registered preferred body descriptor can supply a target anchor."""
import os
from pathlib import Path
import struct
import unittest
from hashlib import sha256

from tools.analyze.retail_target_hud import incoming_profile, preferred_anchor, qualify_anchor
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
    def test_incoming_cockpit_projection_layouts_and_refusals(self):
        dol = DolImage((Path(os.environ["GF_RETAIL_ROOT"])/"sys/main.dol").read_bytes(), SOURCE_SHA256)
        data = incoming_profile(dol)
        self.assertEqual(len(data), 204)
        self.assertEqual(sha256(data).hexdigest(), "800608b8727bb4a833c273a25ac369e60dc6a8b23b65dbf4e7f0896150c8b099")
        self.assertEqual(struct.unpack_from(">4s6H", data), (b"GFIW", 2, 0, 30, 4096, 1, 0))
        self.assertEqual(data[28:44], struct.pack(">4f", 30, 4/3, 10, 40000))
        layers = list(struct.iter_unpack(">Hhhh3f", data[44:]))
        self.assertEqual([layer[0] for layer in layers], [32, 33, 34, 36, 35, 36, 34, 36])
        self.assertEqual(layers[5][2], 16384)
        self.assertEqual(layers[-1], (36, -32768, 0, -1, 219.5, 9.5, -650))
        legacy = data[:4]+b"\0\1"+data[6:28]+data[44:]
        self.assertEqual(sha256(legacy).hexdigest(), "2b76ee206e9c91e79aba633d715858aa955d5cebb0790e51acb5c0e75c2101ed")
        split = incoming_profile(dol, split=True)
        self.assertEqual(len(split), 364)
        self.assertEqual(sha256(split).hexdigest(), "208f1c8866dec29428418657e44366b212087ef0a7c6fb5d5483d04b97c37143")
        self.assertEqual(split[:44], data[:6]+b"\0\1"+data[8:44])
        halves = list(struct.iter_unpack(">Hhhh3f", split[44:]))
        self.assertEqual([layer[:4] for layer in halves], [layer[:4] for layer in layers]*2)
        self.assertTrue(all(0 < layer[5] < 160 for layer in halves[:8]))
        self.assertTrue(all(-160 < layer[5] < 0 for layer in halves[8:]))
        self.assertEqual(halves[10][4:], (-220, -84, -649.5))
        self.assertNotEqual(halves[0][5], -halves[12][5])

        class Changed:
            def read(self, address, length):
                raw = dol.read(address, length)
                if address <= site < address+length:
                    at = site-address
                    return raw[:at]+bytes([raw[at]^1])+raw[at+1:]
                return raw

        for site in (0x80015C30, 0x80015DCA, 0x80015EF0, 0x80010514, 0x802C3938, 0x802C43A8,
                     0x802C4428, 0x802C44B8, 0x802C44F8, 0x802B0438+13, 0x80436CD0):
            with self.subTest(site=hex(site)), self.assertRaises(ValueError):
                incoming_profile(Changed())
        for site in (0x800A9E44, 0x800AB6AC, 0x800ACCD0, 0x800A97C4, 0x802F9FB0, 0x802F95DC,
                     0x802F96BC, 0x802F971C, 0x802F977C, 0x802F97AC, 0x802B1748+13, 0x80438180):
            with self.subTest(site=hex(site)), self.assertRaises(ValueError):
                incoming_profile(Changed(), split=True)
        for site in (0x8008CEF0, 0x8008C9D4, 0x804335A0, 0x802C31B0, 0x802C3260, 0x802C32E0, 0x802B0C84):
            for layout in (False, True):
                with self.subTest(site=hex(site), split=layout), self.assertRaises(ValueError):
                    incoming_profile(Changed(), split=layout)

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

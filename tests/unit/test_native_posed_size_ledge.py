"""Validate the live native socket, its stale control and actual stage step."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import native_posed_size_ledge as posed


class NativePosedSizeLedgeTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.receipt = json.loads((posed.s.MAPS/"gg4e08-native-posed-size-ledge.json").read_bytes())

    def test_installed_assets_and_sphere_are_separately_pinned(self):
        self.assertEqual(self.receipt["prior_receipts"], posed.PRIOR)
        self.assertEqual(self.receipt["primary_grid_sha256"], posed.short.STAGES[446][2][0][1])
        self.assertFalse(self.receipt["secondary_grids_used"])
        for row in self.receipt["actors"]:
            model = row["borg"].removeprefix("gg4e08:")
            self.assertEqual(row["installed_role_sha256"], dict(zip(posed.ROLES, posed.ASSETS[model], strict=True)))
        self.assertEqual(self.receipt["native_receiver"], {"joint": 2, "local_centre": [0, -14, 0], "unit_core_radius": 22})
        native = self.receipt["native_cast"]
        self.assertEqual((native["local_clip"], native["release_frame"], native["joint"], native["sweep_radius"]),
                         ([4, 1], 18, 7, 50))

    def test_same_native_step_after_emit_or_refusal(self):
        control, accepted, stale = self.receipt["cases"]
        self.assertEqual([r["case"] for r in self.receipt["cases"]], ["no-x", "current-release", "stale-release"])
        self.assertEqual([(r["paid_release_visit"], r["contact_visit"], r["crossing_visit"], r["first_lower_ground_visit"])
                          for r in self.receipt["cases"]], [(None, None, 92, 105), (30, 34, 92, 92), (30, None, 92, 105)])
        self.assertEqual(accepted["accepted_xz"], control["accepted_xz"])
        self.assertEqual(stale["accepted_xz"], control["accepted_xz"])
        self.assertEqual(control["crossing_root_y"], stale["crossing_root_y"])
        self.assertEqual(accepted["crossing_root_y"], posed.d.bits(5))
        self.assertEqual([r["used_limit"] for r in self.receipt["cases"]], [posed.d.bits(n) for n in (40, 56, 40)])

    def test_no_overwrite_and_malformed_report(self):
        with TemporaryDirectory() as tmp:
            dest = Path(tmp)/"existing"
            dest.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                posed.export(None, None, None, None, dest)
            self.assertEqual(dest.read_bytes(), b"keep")
        with self.assertRaises(ValueError):
            posed.decode("installed-posed-ledge: 0\n")

"""Keep the verified opponent projection scoped to its prior view and branch."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_live_battle_camera_pivot as pivot


class RetailLiveBattleCameraPivotTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.report = json.loads((pivot.s.MAPS/"gg4e08-live-battle-camera-pivot.json").read_bytes())

    def test_joined_orbit_keeps_the_earlier_source_receipt(self):
        report = self.report
        previous = json.loads((pivot.s.MAPS/"gg4e08-live-battle-camera-orbit.json").read_bytes())
        self.assertEqual(report["prior_receipts"], pivot.PRIOR)
        self.assertEqual((report["view_mode"], report["projection_plane_bits"], report["observed_camera_updates"]),
                         (4, "BE4CCCCD", 1440))
        self.assertEqual([(p["borg"], p["orbit_report_sha256"]) for p in report["pilots"]],
                         [(p["borg"], p["source_report_sha256"]) for p in previous["pilots"]])
        for field, limit in zip(("camera_space_correction", "world_pivot", "joined_pre_angle_orbit"), pivot.LIMITS, strict=True):
            self.assertGreaterEqual(report["maximum_component_errors"][field], 0)
            self.assertLessEqual(report["maximum_component_errors"][field], limit)

    def test_neutral_band_and_both_fly_corrections(self):
        low, high = map(pivot.d.scalar, ("3CA3D70A", "3D3851EC"))
        for pilot, depth in zip(self.report["pilots"], (-1100, -1000), strict=True):
            idle, flying = pilot["cases"]
            self.assertEqual(idle["bands_by_seat"], [[[False, low, high]], [[False, low, high]]])
            self.assertEqual(flying["bands_by_seat"], [[[False, low, high]], [[True, low, high]]])
            self.assertEqual(idle["vertical_corrections_negative_zero_positive_by_seat"], [[0, 180, 0], [0, 180, 0]])
            self.assertTrue(all(flying["vertical_corrections_negative_zero_positive_by_seat"][1]))
            self.assertEqual({pivot.d.scalar(s["unprojection_depth"]) for s in flying["samples"] if s["seat"] == 1}, {depth})

    def test_bounded_input_and_existing_output(self):
        with self.assertRaisesRegex(ValueError, "live pivot report extent"):
            pivot.decode("a"*660_001, {}, [])
        with TemporaryDirectory() as tmp:
            target = Path(tmp)/"existing"
            target.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                pivot.export(None, None, None, None, None, target)
            self.assertEqual(target.read_bytes(), b"keep")

"""Keep the intermediate orbit proof separate from the final eye."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_live_battle_camera_orbit as orbit


class RetailLiveBattleCameraOrbitTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.report = json.loads((orbit.s.MAPS/"gg4e08-live-battle-camera-orbit.json").read_bytes())

    def test_report_preserves_the_live_height_proof(self):
        r = self.report
        previous = json.loads((orbit.s.MAPS/"gg4e08-live-battle-camera-height.json").read_bytes())
        self.assertEqual(r["prior_receipts"], orbit.PRIOR)
        self.assertEqual((r["view_mode"], r["observed_camera_updates"], r["compared_components"]), (4, 1440, 8640))
        self.assertLessEqual(r["maximum_component_error"], .003)
        self.assertEqual([(p["borg"], p["height_report_sha256"]) for p in r["pilots"]],
                         [(p["borg"], p["source_report_sha256"]) for p in previous["pilots"]])

    def test_sampled_ranges_do_not_include_later_pitch_or_radius_corrections(self):
        for p, right in zip(self.report["pilots"], (550, 500), strict=True):
            self.assertEqual([c["case"] for c in p["cases"]], ["idle", "fly-exhaustion"])
            for c in p["cases"]:
                self.assertEqual(c["entering_radius_ranges"], [[450, 450], [right, right]])
                self.assertTrue(all(c["later_eye_changed_visits_by_seat"]))
                self.assertTrue(any(s["pre_angle_eye"] != s["final_eye"] for s in c["samples"]))
                self.assertTrue(all(s["anchor"] != s["projected_opponent"] for s in c["samples"]))

    def test_bounded_input_and_existing_output(self):
        with self.assertRaisesRegex(ValueError, "live orbit report extent"):
            orbit.decode("a"*400_001, {}, [])
        with TemporaryDirectory() as tmp:
            path = Path(tmp)/"existing"
            path.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                orbit.export(None, None, None, None, None, path)
            self.assertEqual(path.read_bytes(), b"keep")

"""Guard camera ownership and the scope of the height-only live comparison."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_live_battle_camera as camera


class RetailLiveBattleCameraTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.report = json.loads((camera.s.MAPS/"gg4e08-live-battle-camera-height.json").read_bytes())

    def test_bound_auto_target_is_not_manual_lock_or_unbound_follow(self):
        r = self.report
        self.assertEqual(r["prior_receipts"], camera.PRIOR)
        self.assertEqual((r["world_visits"], r["matched_height_updates"], r["peer"]), (720, 1440, "gg4e08:000a"))
        self.assertEqual((r["view_mode"], r["actor_camera_state"], r["actor_camera_group"], r["lock_byte"], r["source_height_site"]),
                         (4, 1, 0, 0, "8000D138"))
        self.assertEqual([p["borg"] for p in r["pilots"]], ["gg4e08:0a00", "gg4e08:0b00"])

    def test_fly_changes_target_height_but_not_sampled_radius(self):
        for pilot, minima, fall in zip(self.report["pilots"], ([450, 550], [450, 500]), (157, 177), strict=True):
            self.assertEqual(pilot["ordinary_view_distances"], minima)
            idle, flying = pilot["cases"]
            self.assertEqual([idle["case"], flying["case"]], ["idle", "fly-exhaustion"])
            for case in (idle, flying):
                self.assertEqual({camera.d.scalar(r["radius"]) for r in case["samples"] if r["camera_seat"] == 1}, {minima[1]})
            pilot_samples = {s["visit"]: s for s in flying["samples"] if s["camera_seat"] == 1}
            self.assertEqual(camera.d.scalar(pilot_samples[1]["target"][1]), 210)
            self.assertGreater(camera.d.scalar(pilot_samples[126]["target"][1]), 1300)
            self.assertEqual((pilot_samples[126]["movement_selector"], pilot_samples[126]["meter"]), (34, 0))
            self.assertEqual((pilot_samples[fall]["movement_selector"], pilot_samples[fall+2]["meter"]), (6, 2000))

    def test_bounded_report_and_no_overwrite(self):
        with self.assertRaisesRegex(ValueError, "malformed camera-open"):
            camera.decode("", 0, {}, [])
        with TemporaryDirectory() as tmp:
            path = Path(tmp)/"existing"
            path.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                camera.export(None, None, None, None, None, path)
            self.assertEqual(path.read_bytes(), b"keep")

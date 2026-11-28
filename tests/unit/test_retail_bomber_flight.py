"""Keep paid travel, stop, bob and collision publication independently checked."""
from hashlib import sha256
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_bomber_flight as flight


class BomberFlightTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.report = json.loads((flight.s.MAPS / "gg4e08-bomber-flight.json").read_bytes())

    @staticmethod
    def sample(witness, n):
        return next(row for row in witness["samples"] if row["visit_from_b"] == n)

    def test_shared_stop_clock_separate_launch_routes(self):
        time, remote = self.report["witnesses"]
        self.assertEqual((time["key"], time["pose"], time["initial_countdown"]), (2, 10, 180))
        self.assertEqual((remote["key"], remote["pose"], remote["initial_countdown"]), (3, 12, 600))
        self.assertGreater(flight.f32(time["direction_bits"][0]), 0)
        self.assertLess(flight.f32(remote["direction_bits"][0]), 0)
        for witness in (time, remote):
            a, b, c, d = (self.sample(witness, n) for n in (50, 51, 52, 53))
            self.assertEqual(a["position_bits"], b["position_bits"])
            self.assertEqual((b["substate"], b["speed_bits"]), (0, "36290000"))
            self.assertEqual((c["substate"], c["speed_bits"], c["angle"]), (1, "00000000", "0000"))
            self.assertEqual(b["position_bits"], c["position_bits"])
            self.assertEqual(c["anchor_bits"], c["position_bits"])
            self.assertEqual(d["angle"], "0180")
            self.assertNotEqual(c["position_bits"][1], d["position_bits"][1])
            self.assertEqual(self.sample(witness, 160)["countdown"], witness["initial_countdown"]-159)

    def test_height_threshold_changes_anchor_after_the_current_publication(self):
        for witness in self.report["witnesses"]:
            original, lower, phase = witness["discarded_stop_controls"]
            first = original["samples"][0]
            low_first = lower["samples"][0]
            self.assertEqual((first["y_bits"], first["anchor_y_bits"]), (low_first["y_bits"], low_first["anchor_y_bits"]))
            self.assertEqual(flight.f32(low_first["minimum_anchor_y_bits"]), 50.)
            orig_live, low_live = original["samples"][1], lower["samples"][1]
            self.assertEqual(orig_live["y_bits"], low_live["y_bits"])
            self.assertEqual(flight.f32(orig_live["anchor_y_bits"]) - flight.f32(low_live["anchor_y_bits"]), .125)
            self.assertNotEqual(original["samples"][2]["y_bits"], lower["samples"][2]["y_bits"])
            nonzero = phase["samples"][0]
            self.assertEqual(nonzero["angle"], "1000")
            self.assertEqual(nonzero["y_bits"], first["y_bits"])
            self.assertNotEqual(nonzero["anchor_y_bits"], first["anchor_y_bits"])
            self.assertEqual(phase["samples"][1]["angle"], "1180")

    def test_effective_capsules_use_endpoints_without_moving_the_root(self):
        for witness in self.report["witnesses"]:
            a, b, c, d = (self.sample(witness, n) for n in (1, 2, 52, 53))
            self.assertEqual(a["published_parent_shape"]["kind"], 0)
            self.assertEqual(a["position_bits"], a["published_parent_shape"]["centre_bits"])
            self.assertEqual(b["published_parent_shape"]["kind"], 2)
            self.assertEqual(b["published_parent_shape"]["segment_endpoints_bits"], [a["position_bits"], b["position_bits"]])
            self.assertEqual(d["published_parent_shape"]["segment_endpoints_bits"], [c["position_bits"], d["position_bits"]])
            self.assertNotEqual(d["published_parent_shape"]["centre_bits"], d["position_bits"])
            self.assertEqual(self.sample(witness, 86)["published_parent_shape"]["kind"], 0)
            self.assertLess(flight.f32(self.sample(witness, 160)["position_bits"][1]), flight.f32(c["position_bits"][1]))

    def test_lineage_and_inconsistent_input_refusals(self):
        self.assertEqual(self.report["prior_receipts"], flight.PRIOR)
        for name, digest in flight.PRIOR.items():
            self.assertEqual(sha256((flight.s.MAPS / name).read_bytes()).hexdigest(), digest)
        with self.assertRaisesRegex(ValueError, "extent"):
            flight.Report("x"*48_001)
        with self.assertRaisesRegex(ValueError, "geometry"):
            flight.shape_publication(["00000000"]*3+["41A00000", "41A00000", "0"], (1., 0., 0.), (0., 0., 0.), 2)
        with TemporaryDirectory() as tmp:
            path = Path(tmp) / "keep.json"
            path.write_text("keep")
            with self.assertRaises(FileExistsError):
                flight.export(None, None, None, None, path)
            self.assertEqual(path.read_text(), "keep")

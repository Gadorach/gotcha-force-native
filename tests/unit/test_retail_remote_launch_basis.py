"""Keep Remote's sampled heading and phase evidence separate from a retail binding."""
from hashlib import sha256
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_remote_launch_basis as remote


class RemoteLaunchBasisTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.receipt = json.loads((remote.s.MAPS / "gg4e08-remote-launch-basis.json").read_bytes())

    def test_original_initializer_uses_matrices_not_late_actor_yaw(self):
        for case, cursor in zip(self.receipt["original_paid_initializer"], (127, 132), strict=True):
            self.assertEqual((case["previous_pose_cursor"], case["paid_pose_cursor"]), (cursor-1, cursor))
            self.assertEqual(case["actor_base_forward"], [0, 0, 1])
            self.assertEqual(case["actor_yaw_word"], "0000")
            current, turned, prior, late = case["arms"]
            for field in ("point_bits", "direction_bits"):
                self.assertEqual(current[field], late[field])
            self.assertEqual(current["direction_bits"], prior["direction_bits"])
            self.assertGreater(float(prior["origin_delta_from_original"]), .1)
            self.assertLess(float(prior["origin_delta_from_original"]), .2)
            self.assertEqual(remote.values(turned["direction_bits"]), remote.turn(remote.values(current["direction_bits"]), -1))

    def test_heading_changes_direction_while_one_sample_changes_the_point(self):
        for case in self.receipt["installed_paid_markers"]:
            self.assertEqual(case["body_heading"], [-1, 0])
            marker, heading, earlier = case["arms"][:3]
            self.assertGreater(float(marker["direction_distance_to_source"]), 1.4)
            self.assertLess(float(heading["direction_distance_to_source"]), .000001)
            self.assertLess(float(heading["origin_distance_to_source"]), 1.2)
            self.assertEqual(earlier["installed_frame"]+1, marker["installed_frame"])
            self.assertEqual(marker["direction_bits"], earlier["direction_bits"])
            self.assertNotEqual(marker["point_bits"], earlier["point_bits"])

    def test_end_excluding_control_is_close_but_not_pose_equality(self):
        for case, frame in zip(self.receipt["installed_paid_markers"], (11, 16), strict=True):
            self.assertEqual(case["idle_sample_count"], 117)
            inclusive, exclusive = case["arms"][5], case["arms"][7]
            self.assertEqual(inclusive["cursor_argument"], exclusive["cursor_argument"])
            self.assertEqual((inclusive["installed_frame"], exclusive["installed_frame"]), (frame-1, frame))
            self.assertGreater(float(inclusive["origin_distance_to_source"]), .1)
            self.assertGreater(float(exclusive["origin_distance_to_source"]), .005)
            self.assertLess(float(exclusive["origin_distance_to_source"]), .02)
            self.assertEqual(inclusive["direction_bits"], exclusive["direction_bits"])

    def test_lineage_report_bounds_and_existing_output(self):
        for name, digest in self.receipt["prior_receipts"].items():
            self.assertEqual(sha256((remote.s.MAPS / name).read_bytes()).hexdigest(), digest)
        with self.assertRaisesRegex(ValueError, "extent"):
            remote.split("x"*24_001, "native-launch-", 24_000)
        with TemporaryDirectory() as tmp:
            path = Path(tmp) / "keep.json"
            path.write_text("keep")
            with self.assertRaises(FileExistsError):
                remote.export(None, None, None, None, None, None, None, path)
            self.assertEqual(path.read_text(), "keep")

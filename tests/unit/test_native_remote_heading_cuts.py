"""Check the limits of the constant-rate warmed body-turn witness."""
import json
import unittest

from tools.analyze.retail_remote_body_heading import s


class NativeRemoteHeadingCutsTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.result = json.loads((s.MAPS / "gg4e08-native-remote-heading-cuts.json").read_bytes())

    def test_live_turn_does_not_claim_the_source_pose_clock(self):
        result = self.result
        cuts = {(r["visit_from_x"], r["seat"], r["late"]): r for r in result["cases"]}
        self.assertEqual((result["authored_pose_rate"], result["turn_durations"], len(cuts)), (1.5, [120, 116, 120], 15))
        self.assertEqual(cuts[2, 1, False]["yaw_error_words"], [0, 0])
        self.assertEqual(cuts[2, 1, True]["yaw_error_words"], [1, 70])
        self.assertEqual(cuts[19, 2, False]["yaw_error_words"], [2456, 0])
        later_remote = next(r for r in result["driven_receivers"] if (r["visit_from_x"], r["seat"]) == (19, 1))
        self.assertLess(0, float(later_remote["turned_error"]))
        self.assertLess(float(later_remote["turned_error"]), float(later_remote["unturned_error"]))

    def test_unchanged_visit_ledger_does_not_assert_unchanged_masks(self):
        self.assertEqual(self.result["equal_run_visits"], 56)
        rows = self.result["changed_area_masks"]
        self.assertEqual(len(rows), 6)
        self.assertEqual(sum(before[1] != after[1] for _, _, before, after in rows), 1)
        for name, digest in self.result["prior_receipts"].items():
            s.read_metadata(s.MAPS / name, digest)
